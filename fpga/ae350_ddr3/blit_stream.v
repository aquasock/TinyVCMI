// SPDX-License-Identifier: GPL-3.0-only
`default_nettype none

// The rectangle engine on the DDR3's 256-bit port: copy, fill and colour-key
// over a 2-D rectangle of 32-bit pixels, the MiSTer-Noodles class of engine
// ported to TinyVCMI.  Both repositories are this project's own work under
// GPL-3.0.
//
// What is kept from Noodles' rtl/blit_copy64.sv and its DDR-003 record, and
// from this engine's first form (core-log entries 74 to 87):
//
//   * Several reads stay in flight.  The engine is latency-bound, not
//     port-bound: at about 44 PCLK of read latency, 4 in flight gave
//     45.4 Mpx/s on the board, and the corrected model gives 98.1 at 8 and
//     174.6 at 16 (entries 86, 87).
//   * A request is held, address, data and mask, until the port takes it.
//   * Returned words land in a FIFO, never a one-entry skid: the port is
//     shared, and a word can return while the write it feeds is refused.
//   * The port takes 256-bit word addresses, not byte addresses.
//   * Completion is the last write the port took, not the last request made.
//
// What is new (entry 90):
//
//   * A descriptor is a rectangle, not a run of words: a pixel address and a
//     stride for each side, a width and a height.  A row whose first or last
//     word is shared with pixels outside it is written under the controller's
//     byte mask, so a rectangle may start and end on any pixel.  The source
//     and the destination must sit at the same pixel within their 256-bit
//     words on every row, which exts_video checks before it starts a blit;
//     a page-to-page copy always does, and a sprite blit at an arbitrary
//     alignment needs a lane shifter this engine does not have.
//   * The return FIFO is a RAM and its head is a register.  The first form's
//     head was a flat array read as `fq_d[fq_r % FQ]` straight into d_wdata,
//     a FQ:1 multiplexer in the write-data path; at FQ 16 it cost 44.6 MHz of
//     pclk (entry 87's bl20 sweep).  Here d_wdata loads from `hd`, and the
//     multiplexer only feeds `hd`.
//   * d_ready reaches as little as it can.  It is ddr3_arb's grant, and its
//     first form's fan-out -- the 32-bit pointers' adders on `taken`, `room`
//     on the payload enables -- was where entries 76 to 84 found the pclk
//     critical path again and again.  Now d_ready only drops d_valid and
//     picks the next offer.  The cursors, the FIFO head and the room count
//     move a clock later on a registered take (wtake_q, rtake_q), and a side
//     is not offered again until its cursor has moved: one request of a kind
//     in three clocks.  A copy alternates kinds, so the port still sees one
//     request every two clocks, which is all ddr3_arb accepts.  A fill is
//     writes only and gives up a third of its peak; it was never the cost.
//   * The start comes from the bus clock as a toggle and the finish goes back
//     as one.  The first form took a one-bus-clock pulse into pclk unsynced
//     and gave busy back the same way, two unrelated PLLs.
//
// The k-th word read is the k-th word written: both sides walk the same rows
// with the same number of words in each, which is what the equal alignment
// guarantees, so no address needs storing beside a returned word.
module blit_stream #(
    parameter integer AW = 25,
    // Reads allowed in flight, and the FIFO's depth with them, a power of two.
    // `room` counts every read taken and every word not yet written, so the
    // FIFO always has a slot for a returning word.
    parameter integer DEPTH = 8,
    parameter integer SW = 14             // stride bits, in pixels
) (
    input  wire          clk,
    input  wire          rst,

    // Bus clock, quasi-static: exts_video changes these only while no blit is
    // running and moves req_tog a bus clock after the last of them.
    input  wire          req_tog,
    input  wire [AW+2:0] dst_px,          // pixel address: byte address >> 2
    input  wire [AW+2:0] src_px,
    input  wire [SW-1:0] dst_stride,      // pixels from a row to the next
    input  wire [SW-1:0] src_stride,
    input  wire [15:0]   width,           // pixels a row
    input  wire [15:0]   height,          // rows
    input  wire [2:0]    op,              // 0 COPY, 1 FILL, 2 COLORKEY
    input  wire [31:0]   fill_pix,
    input  wire [31:0]   key_pix,         // COLORKEY: pixels equal in RGB are left alone

    output reg           ack_tog = 1'b0,  // follows req_tog when that blit is done
    output reg           busy = 1'b0,
    output reg           done = 1'b0,     // one clock
    output reg  [31:0]   words = 32'd0,   // 256-bit writes the port took
    output reg  [31:0]   clocks = 32'd0,

    // ddr3_arb's b_ port
    output reg           d_valid = 1'b0,
    input  wire          d_ready,
    output reg           d_we = 1'b0,
    output reg  [AW-1:0] d_addr = {AW{1'b0}},
    output reg  [255:0]  d_wdata = 256'd0,
    output reg  [31:0]   d_wmask = 32'd0,
    input  wire          d_rvalid,
    input  wire [255:0]  d_rdata
);
    // ddr3_ctl's mask bit k suppresses byte k, so a pixel is four bits.  The
    // key compares RGB only, as Noodles does: the X lane carries alpha.
    function [31:0] keymask(input [255:0] w, input [31:0] key);
        integer i;
        begin
`ifdef MUT_NOKEY
            keymask = 32'd0;              // the mutant: never key anything out
`else
            for (i = 0; i < 8; i = i + 1)
                keymask[4*i +: 4] = (w[32*i +: 24] == key[23:0]) ? 4'hf : 4'h0;
`endif
        end
    endfunction

    // The pixels of a row's first word before the rectangle, and of its last
    // word after it.
    function [31:0] lanes_below(input [2:0] off);
        integer i;
        begin
            for (i = 0; i < 8; i = i + 1)
                lanes_below[4*i +: 4] = (i < off) ? 4'hf : 4'h0;
        end
    endfunction
    function [31:0] lanes_above(input [2:0] last);
        integer i;
        begin
            for (i = 0; i < 8; i = i + 1)
                lanes_above[4*i +: 4] = (i > last) ? 4'hf : 4'h0;
        end
    endfunction

    // ---- the request toggle, into pclk -----------------------------------
    (* async_reg = "true" *) reg [1:0] req_s = 2'b00;
    always @(posedge clk) req_s <= {req_s[0], req_tog};
    wire go = !busy && (req_s[1] != ack_tog);

    // ---- the descriptor, latched at the start ----------------------------
    reg          fill_q = 1'b0, key_q = 1'b0;
    reg [15:0]   wm1 = 16'd0;             // width - 1
    reg [SW-1:0] sstr = {SW{1'b0}}, dstr = {SW{1'b0}};
    reg [31:0]   fpix = 32'd0, kpix = 32'd0;

    // ---- the read side: the next word to read ----------------------------
    reg          r_setup = 1'b0, r_run = 1'b0, r_lastrow = 1'b0, r_at_last = 1'b0;
    reg [AW+2:0] r_px = {(AW+3){1'b0}};   // the current row's first pixel
    reg [15:0]   r_rows = 16'd0;
    reg [AW-1:0] r_addr = {AW{1'b0}};
    reg [13:0]   r_left = 14'd0;          // words after this one in the row
    wire [16:0]  r_end = {14'd0, r_px[2:0]} + {1'b0, wm1};

    // ---- the write side: the next word to write --------------------------
    reg          w_setup = 1'b0, w_run = 1'b0, w_lastrow = 1'b0, w_at_last = 1'b0;
    reg          w_first = 1'b0;
    reg [AW+2:0] w_px = {(AW+3){1'b0}};
    reg [15:0]   w_rows = 16'd0;
    reg [AW-1:0] w_addr = {AW{1'b0}};
    reg [13:0]   w_left = 14'd0;
    reg [31:0]   m_first = 32'd0, m_last = 32'd0;
    wire [16:0]  w_end = {14'd0, w_px[2:0]} + {1'b0, wm1};

    // ---- the return FIFO: a RAM behind a head register --------------------
    localparam integer QA = $clog2(DEPTH);
    reg [255:0]  q_mem [0:DEPTH-1];
    reg [QA:0]   q_wp = {(QA+1){1'b0}}, q_rp = {(QA+1){1'b0}};
    wire         q_empty = (q_wp == q_rp);
    wire [QA:0]  q_cnt = q_wp - q_rp;
    reg [255:0]  hd = 256'd0;
    reg          hd_v = 1'b0;

    // ---- the handshake ---------------------------------------------------
    wire taken    = d_valid && d_ready;
    wire wtake    = taken && d_we;
    wire rtake    = taken && !d_we;
    wire free_now = !d_valid || d_ready;
    reg  wtake_q = 1'b0, rtake_q = 1'b0;
    // a write taken empties the head: the copy's word is in the request now
    wire pop_q    = wtake_q && !fill_q;

    // Words promised a FIFO slot: reads taken, in flight, queued or at the
    // head.  It moves on the registered takes, a clock late, which only
    // makes it larger than the truth for that clock; and a read is never
    // offered in the clock it is taken or the next, so the late count is the
    // one the next offer sees.
    reg [QA+1:0] pipe_q = {(QA+2){1'b0}};
    localparam [QA+1:0] DEPTH_W = DEPTH[QA+1:0];
    wire         room = (pipe_q < DEPTH_W);

    wire w_ok = w_run && !wtake && !wtake_q && (fill_q || hd_v);
    wire r_ok = !fill_q && r_run && !rtake && !rtake_q && room;

    wire hd_load = (!hd_v || pop_q) && !q_empty;

    // A returned word always has a slot (`room`), and this array is written
    // in its own block so it can be inferred as a RAM.
    always @(posedge clk)
        if (d_rvalid)
            q_mem[q_wp[QA-1:0]] <= d_rdata;

    always @(posedge clk) begin
        done <= 1'b0;
        if (busy) clocks <= clocks + 1'b1;
        wtake_q <= wtake;
        rtake_q <= rtake;

        if (d_rvalid)
            q_wp <= q_wp + 1'b1;
        if (hd_load) begin
            hd   <= q_mem[q_rp[QA-1:0]];
            hd_v <= 1'b1;
            q_rp <= q_rp + 1'b1;
        end else if (pop_q)
            hd_v <= 1'b0;

        pipe_q <= pipe_q + {{(QA+1){1'b0}}, rtake_q} - {{(QA+1){1'b0}}, pop_q};

        if (go) begin
            ack_tog <= (width == 16'd0 || height == 16'd0) ? ~ack_tog : ack_tog;
            busy    <= !(width == 16'd0 || height == 16'd0);
            clocks  <= 32'd0;
            words   <= 32'd0;
            fill_q  <= (op == 3'd1);
            key_q   <= (op == 3'd2);
            wm1     <= width - 16'd1;
            sstr    <= src_stride;
            dstr    <= dst_stride;
            fpix    <= fill_pix;
            kpix    <= key_pix;
            r_px    <= src_px;
            r_rows  <= height;
            r_lastrow <= (height == 16'd1);
            r_setup <= (op != 3'd1);
            r_run   <= 1'b0;
            w_px    <= dst_px;
            w_rows  <= height;
            w_lastrow <= (height == 16'd1);
            w_setup <= 1'b1;
            w_run   <= 1'b0;
            pipe_q  <= {(QA+2){1'b0}};
            hd_v    <= 1'b0;
            q_wp    <= {(QA+1){1'b0}};
            q_rp    <= {(QA+1){1'b0}};
            d_valid <= 1'b0;
        end else if (busy) begin
            // ---- the offer: writes first, then reads --------------------
            if (free_now) begin
                d_valid <= w_ok || r_ok;
                d_we    <= w_ok;
                d_addr  <= w_ok ? w_addr : r_addr;
                d_wdata <= fill_q ? {8{fpix}} : hd;
                // a mask bit of 1 keeps the byte the DDR3 holds
`ifdef MUT_NOEDGE
                d_wmask <= (key_q ? keymask(hd, kpix) : 32'd0);
`else
                d_wmask <= (w_first ? m_first : 32'd0) | (w_at_last ? m_last : 32'd0)
                         | (key_q ? keymask(hd, kpix) : 32'd0);
`endif
            end

            // ---- the read cursor ----------------------------------------
            if (r_setup) begin
                r_setup   <= 1'b0;
                r_run     <= 1'b1;
                r_addr    <= r_px[AW+2:3];
                r_left    <= r_end[16:3];
                r_at_last <= (r_end[16:3] == 14'd0);
            end else if (rtake_q) begin
                if (!r_at_last) begin
                    r_addr    <= r_addr + 1'b1;
                    r_left    <= r_left - 1'b1;
                    r_at_last <= (r_left == 14'd1);
                end else begin
                    r_run <= 1'b0;
                    if (!r_lastrow) begin
                        r_setup   <= 1'b1;
                        r_px      <= r_px + {{(AW+3-SW){1'b0}}, sstr};
                        r_rows    <= r_rows - 1'b1;
                        r_lastrow <= (r_rows == 16'd2);
                    end
                end
            end

            // ---- the write cursor ---------------------------------------
            if (w_setup) begin
                w_setup   <= 1'b0;
                w_run     <= 1'b1;
                w_first   <= 1'b1;
                w_addr    <= w_px[AW+2:3];
                w_left    <= w_end[16:3];
                w_at_last <= (w_end[16:3] == 14'd0);
                m_first   <= lanes_below(w_px[2:0]);
                m_last    <= lanes_above(w_end[2:0]);
            end else if (wtake_q) begin
                words   <= words + 1'b1;
                w_first <= 1'b0;
                if (!w_at_last) begin
                    w_addr    <= w_addr + 1'b1;
                    w_left    <= w_left - 1'b1;
                    w_at_last <= (w_left == 14'd1);
                end else begin
                    w_run <= 1'b0;
                    if (!w_lastrow) begin
                        w_setup   <= 1'b1;
                        w_px      <= w_px + {{(AW+3-SW){1'b0}}, dstr};
                        w_rows    <= w_rows - 1'b1;
                        w_lastrow <= (w_rows == 16'd2);
                    end else begin
                        // the last write has been taken: the blit is done
                        busy    <= 1'b0;
                        done    <= 1'b1;
                        ack_tog <= ~ack_tog;
                    end
                end
            end
        end else
            d_valid <= 1'b0;

        if (rst) begin
            busy <= 1'b0; done <= 1'b0; d_valid <= 1'b0; d_we <= 1'b0;
            ack_tog <= req_s[1];
            wtake_q <= 1'b0; rtake_q <= 1'b0;
            r_setup <= 1'b0; r_run <= 1'b0; w_setup <= 1'b0; w_run <= 1'b0;
            pipe_q <= {(QA+2){1'b0}};
            hd_v <= 1'b0;
            q_wp <= {(QA+1){1'b0}}; q_rp <= {(QA+1){1'b0}};
            words <= 32'd0; clocks <= 32'd0;
        end
    end

`ifndef SYNTHESIS
    // The bound `room` keeps: reads taken but not returned, plus words queued
    // or at the head, never above DEPTH; and no word ever arrives without one.
    integer inflight = 0;
    always @(posedge clk) begin
        if (rst || go) inflight = 0;
        else begin
            if (rtake) inflight = inflight + 1;
            if (d_rvalid) inflight = inflight - 1;
        end
        if (!rst && busy) begin
            if (inflight < 0) begin
                $display("FAIL  blit_stream: a word returned with no read open at %0t", $time);
                $finish;
            end
            if (inflight + q_cnt + hd_v > DEPTH) begin
                $display("FAIL  blit_stream: %0d in flight + %0d queued + %0d at the head > DEPTH %0d at %0t",
                         inflight, q_cnt, hd_v, DEPTH, $time);
                $finish;
            end
            if (wtake && !fill_q && !hd_v) begin
                $display("FAIL  blit_stream: a copy's write taken with no word at the head at %0t", $time);
                $finish;
            end
        end
    end
`endif
endmodule

`default_nettype wire
