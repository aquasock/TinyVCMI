// SPDX-License-Identifier: GPL-3.0-only
`default_nettype none

// A screen-to-screen copy and fill engine on the DDR3's 256-bit port: the first
// engine of the MiSTer-Noodles class ported to TinyVCMI.  Both repositories are
// this project's own work under GPL-3.0, so this is our own logic moving to a
// wider port rather than a re-derivation.
//
// Noodles is a 2D GPU driven by a command ring whose SDL2 renderer backend
// (MiSTer-GemRB's sdl-renderer/noodles) makes it a drop-in for VCMI in place of
// the software renderer.  Its copy engine, rtl/blit_copy64.sv, was written for
// a 64-bit Avalon port and measured 80.1 to 81.2 Mpx/s on hardware; the record
// behind that number is Noodles' DDR-003, and its lessons are built in here:
//
//   * One request outstanding at a time is latency-bound, and no port width
//     fixes that.  A walking engine on this 256-bit port measured 28.6 Mpx/s --
//     slower than Noodles' 80 on a quarter of the width -- so this keeps
//     several reads in flight.
//   * A request is held until the port takes it.  Asserting it for one cycle
//     and dropping it when the port is busy loses it, which is a deadlock.
//   * Reads must not starve writes: a word that has come back is written ahead
//     of asking for the next one.
//   * Completion counts words the port wrote, not requests it accepted.
//
// What this port does not simplify, and the bench proved it must not, is the
// buffering of returned words.  ddr3_arb gives read data back in request order,
// which made a one-entry skid look sufficient, but the port is shared with the
// video fetcher and the CPU: a word can return while the write port is busy and
// the skid is still occupied, and it is then lost.  With the port refused one
// clock in two the copy hung, because a lost word never reaches the count it is
// waiting for.  So the returns land in a small FIFO, as Noodles' engine has.
//
// The FIFO's head is written at dst + written: the k-th word written goes to
// the k-th destination word, which is what an in-order copy wants and is why no
// destination addresses need storing.
//
// One word is eight 32-bit pixels, so a 1280-pixel row is 160 words and a whole
// 1280x720 frame is 115,200.  The copy preserves all 32 bits, as Noodles'
// BLIT_COPY does.  Colour-key, blend and the descriptor batches come next.
module blit_stream #(
    parameter integer AW = 25,
    // Reads allowed in flight, and the returned-word FIFO's depth with it: the
    // two are the same number because `room` is tested when a read is offered
    // but its word arrives later, so the FIFO must hold every read that can be
    // outstanding.
    //
    // 4, not 16.  The engine is latency-bound, not port-bound: at 44 clocks of
    // read latency 4 in flight reaches 50.3 Mpx/s, 8 reaches 98.1 and 16
    // saturates the port at 174.6, and the board's 45.4 Mpx/s at 4 deep is the
    // model's 50.3 (entries 86 and 87).  So more depth is what the throughput
    // wants -- but this FIFO cannot supply it.  `fq_d` is a flat register array
    // read as `fq_d[fq_r % FQ]`, so the read is a FQ:1 multiplexer in front of
    // d_wdata; at FQ 16 that is four LUT levels and a long carry chain, and the
    // 16-seed sweep of build/ae350/bl20 measured pclk at a mean of 49.86 MHz
    // against entry 83's 94.49, with the critical path running through
    // `blit.fq_d.0.63` itself.  Depth 16 costs 44.6 MHz and closes nothing.
    //
    // The fix is a circular buffer with a registered output stage, so a returning
    // word is written into a RAM by the write pointer and read out of a flop,
    // not selected by a wide mux into the write-data path.  That is a structural
    // change and needs its own cycle and its own sweep; until then the depth
    // stays where it is cheap and the engine runs at about 45 Mpx/s.
    parameter integer DEPTH = 4
) (
    input  wire          clk,
    input  wire          rst,

    input  wire          start,
    // The port's address is a 256-bit word address, not a byte address: a
    // 1280-pixel line is 160 words read at +1 each (video_ddr3.v), and the
    // framebuffer's 0x7f000000 in the A25's view is word 0x1f80000.  The
    // engine first scaled a word index by 32 as if the port took byte
    // addresses; its benches modelled the same convention, so both agreed and
    // both were wrong.  Against the real port that walks 32 times too fast and
    // leaves the page.
    input  wire [AW-1:0] dst_addr,
    input  wire [AW-1:0] src_addr,
    input  wire [31:0]   words,
    input  wire [2:0]    op,              // 0 COPY, 1 FILL, 2 COLORKEY
    input  wire [31:0]   fill_pix,
    input  wire [31:0]   key_pix,         // COLORKEY: pixels equal in RGB are left alone

    output reg           busy = 1'b0,
    output reg           done = 1'b0,
    output reg  [31:0]   pixels = 32'd0,  // pixels the port wrote
    output reg  [31:0]   clocks = 32'd0,

    // ddr3_arb's b_ port, in the pclk cone.  The engine held its own 125 MHz
    // clock for two cycles of work (core-log entries 75 and 76): the crossing
    // was built and correct, but it did not buy pclk back -- eight seeds gave
    // 63 to 72 MHz against the 92.32 MHz this shape reached in entry 73 -- and
    // blit_pll sits at PLL_R[2], whose CLKOUT0 does not reach the global clock
    // network (TOOL-075), so its own domain ran on general routing at 1.85 ns
    // of skew and could not be accepted on a timing report (TOOL-083).  Entry
    // 77 reverted the domain and kept this file's two real fixes: the port is
    // addressed in 256-bit words, and the read offered in a cycle counts
    // against the in-flight bound.
    output reg           d_valid = 1'b0,
    input  wire          d_ready,
    output reg           d_we = 1'b0,
    output reg  [AW-1:0] d_addr = 25'd0,
    output reg  [255:0]  d_wdata = 256'd0,
    output reg  [31:0]   d_wmask = 32'd0,
    input  wire          d_rvalid,
    input  wire [255:0]  d_rdata
);
    // The FIFO must be able to hold every read that may be outstanding, not
    // just a few: `room` is tested when a read is offered but the word arrives
    // later, and by then the port may have been refused long enough for the
    // FIFO to fill.  Sized smaller than DEPTH, the engine stalled with the port
    // refused one clock in three -- a returned word overdue and nowhere to
    // land.  With FQ == DEPTH the `room` test alone guarantees a slot.
    // COLORKEY costs no destination read.  ddr3_ctl's write mask suppresses a
    // byte per bit, byte k being mask bit k, so a pixel's four bytes are four
    // (compared on RGB only, as Noodles does: the X lane carries alpha)
    // mask bits: setting them for a pixel that matches the key leaves that
    // pixel's DDR3 contents untouched.  Noodles' engine retires keyed pixels as
    // ordered half-word writes against a 64-bit port; this port's byte mask
    // makes the same thing a mask computation.
    function [31:0] keymask(input [255:0] w, input [31:0] key);
        integer i;
        begin
`ifdef MUT_NOKEY
            keymask = 32'd0;              // the mutant: never key anything out
`else
            for (i = 0; i < 8; i = i + 1)
                keymask[4*i +: 4] =
                    (w[32*i +: 24] == key[23:0]) ? 4'hf : 4'h0;  // RGB only
`endif
        end
    endfunction

    localparam integer FQ = DEPTH;

    localparam integer FW = $clog2(FQ + 1);   // occupancy needs one more bit
    reg [255:0] fq_d [0:FQ-1];
    reg [FW-1:0] fq_w = {FW{1'b0}}, fq_r = {FW{1'b0}};
    wire [FW-1:0] fq_occ   = fq_w - fq_r;
    wire          fq_empty = (fq_occ == {FW{1'b0}});
    wire          fq_full  = (fq_occ == FQ[FW-1:0]);

    reg [31:0] issued  = 32'd0;           // reads the port took
    reg [31:0] written = 32'd0;           // words the port wrote
    // Reads outstanding, as a small counter rather than a 32-bit difference:
    // its comparison gates every data register's clock enable, and through a
    // 32-bit subtract that path was the pclk critical path at 82.9 MHz on seed
    // 7 of the eight-seed sweep, with 3.5 ns of its 12.07 ns in one route.
    reg [4:0]  inflight = 5'd0;

    // The request is held until the arbiter takes it.  free_now says the offer
    // registers may be loaded again: either nothing is pending, or the one
    // pending was taken this clock.
    wire taken    = d_valid && d_ready;
    wire free_now = !d_valid || d_ready;

    // A read may go only if its word would have a free FIFO slot, so the reads
    // outstanding plus the words waiting must stay under DEPTH.  The total is a
    // register, not a sum computed each cycle: `inflight + fq_occ` is one adder
    // over two counters and `+ this cycle's read` is a second, and with the
    // compare after them the chain reached every offer register's clock enable.
    // Entry 82's census named it after the cross-module loop was broken -- the
    // pclk path ran `v_slot` through `blit.d_we` into
    // `fq_r_DFFRE_Q_CE_LUT3_F_I1_LUT2_I0_F_ALU_COUT_2` and on to
    // `blit.d_valid`, about 4 ns of it in that carry chain.  `pipe_q` holds
    // `inflight + fq_occ` and moves by the increments that already move those
    // counters, which is the shape entry 76 used for `inflight` itself and
    // entry 29 for `lfsr_nx`.
    //
    // The two movers cannot both act in one cycle: a cycle's request is either a
    // read (so nothing is popped) or a write (so nothing is taken as a read), and
    // `pop` also requires the write to be taken.  So the update is a step of one
    // either way, never a net of two.
    reg [5:0]  pipe_q = 6'd0;

    // Every pointer below is the value after this cycle's acceptance, so a
    // request offered and taken in one cycle cannot be offered twice.  Reading
    // the registered value is the mistake the first rewrite made: during the
    // cycle a read is accepted it offered that same read again, so word 0 was
    // fetched twice and every write after it slid by one.
    wire [31:0] wr_n = written + ((taken && d_we) ? 32'd1 : 32'd0);
    wire [31:0] rd_n = issued + ((taken && !d_we) ? 32'd1 : 32'd0);
    // The FIFO's head is being written this cycle; it must not be offered a
    // second time, which is the other fault the bench caught (word 0 written
    // twice, then everything shifted).
    wire        pop  = taken && d_we && (op != 3'd1) && !fq_empty;
    wire        have = !(fq_empty || pop);

    // The read offered this cycle still counts.  Without that, the fourth read
    // was offered in the same clock the third was taken, from a total that did
    // not yet include it: five reads went out against a bound of four, and the
    // return queue -- which the bound is what sizes -- overflowed.
    wire        read_taken = taken && !d_we;
    // Written as two branches rather than with a negative literal: `-6'd1` is
    // 6'd63 and the add only works modulo 64, which is correct here and reads as
    // an error.
    wire [5:0]  pipe_next = read_taken ? (pipe_q + 6'd1)
                          : pop        ? (pipe_q - 6'd1)
                          :              pipe_q;
    wire        room = (pipe_q + {5'd0, read_taken}) < DEPTH[5:0];

`ifndef SYNTHESIS
    // The register must equal the sum it replaced, every cycle.  A miscounted
    // in-flight bound is what overflowed the return queue before (the comment at
    // `room`), and a bench that only checks pixels would see it as a rare wrong
    // word rather than as a broken invariant.
    always @(posedge clk) begin
        if (!rst && busy && pipe_q !== ({1'b0, inflight} + {2'b00, fq_occ})) begin
            $display("FAIL  blit_stream: pipe_q %0d != inflight %0d + fq_occ %0d at %0t",
                     pipe_q, inflight, fq_occ, $time);
            $finish;
        end
    end
`endif

    always @(posedge clk) begin
        done <= 1'b0;
        if (busy) clocks <= clocks + 1'b1;

        if (start && !busy) begin
            busy    <= 1'b1;
            clocks  <= 32'd0;
            pixels  <= 32'd0;
            issued   <= 32'd0;
            inflight <= 5'd0;
            written  <= 32'd0;
            pipe_q   <= 6'd0;
            fq_w    <= {FW{1'b0}};
            fq_r    <= {FW{1'b0}};
            d_valid <= 1'b0;
            d_we    <= 1'b0;
        end else if (busy) begin
            // Offer at most one request, only when the port can take it.  Once
            // d_valid is up and not taken it is left alone, with its address,
            // data and mask still; that is what stops a request being lost.
            if (free_now) begin
                // The address is selected and loaded whether or not a read is
                // permitted this cycle.  It is only consumed when d_valid and
                // d_ready meet, and d_valid is registered in this same clock,
                // so a payload loaded now belongs to a request offered now.
                // Keeping `room` out of this enable is the point: `room` is an
                // adder and a comparator over the in-flight counts (entry 76's
                // bound), and gating b_addr's clock enable with it put the whole
                // chain on the measured pclk path -- 6.20 ns of logic against
                // 4.97 ns of routing over ten LUT levels, arb.v_slot to
                // b_addr[9].CE on seed 12 of build/ae350/bl12.
                if (op == 3'd1 || have)
                    d_addr <= dst_addr + wr_n[AW-1:0];
                else
                    d_addr <= src_addr + rd_n[AW-1:0];
                // d_we is loaded the same way and for the same reason.  It says
                // "this offer is a write", which does not depend on whether a
                // read is permitted this clock: when `room` withholds the read,
                // d_valid stays low and the arbiter never samples d_we, so the
                // stale value is don't-care.  Leaving it inside the branches
                // put the same adder and comparator on its clock enable and the
                // path simply moved there -- arb.v_slot to blit.d_we.CE at
                // 6.34 ns of logic on seed 1 of this same sweep.
                d_we <= (op == 3'd1) || have;
                if (op == 3'd1 && written < words) begin
                    d_valid <= 1'b1;                     // a fill needs no source
                    d_wdata <= {8{fill_pix}};
                    d_wmask <= 32'd0;
                end else if (op != 3'd1 && have) begin    // write the FIFO's head
                    d_valid <= 1'b1;
                    d_wdata <= fq_d[fq_r % FQ];
                    // ddr3_ctl takes a mask bit of 1 as "suppress this byte" and
                    // 0 as "write it", so a plain write is an all-zero mask and
                    // a keyed pixel is suppressed by setting its four bits.
                    d_wmask <= (op == 3'd2) ? keymask(fq_d[fq_r % FQ], key_pix)
                                            : 32'd0;   // a mask bit of 0 writes
                end else if (op != 3'd1 && issued < words && room) begin
                    d_valid <= 1'b1;                     // the next read
                end else
                    d_valid <= 1'b0;
            end

            // A returned word always lands: `room` guarantees a free slot.
            if (d_rvalid) begin
                fq_d[fq_w % FQ] <= d_rdata;
                fq_w <= fq_w + 1'b1;
            end
            if (pop)
                fq_r <= fq_r + 1'b1;

            pipe_q <= pipe_next;

            if (taken && !d_we)                           // a read the port took
                issued <= issued + 1'b1;
            // outstanding reads: up on a read taken, down on a word back
            if (taken && !d_we && !d_rvalid)
                inflight <= inflight + 1'b1;
            else if (!(taken && !d_we) && d_rvalid)
                inflight <= inflight - 1'b1;
            if (taken && d_we) begin
                written <= written + 1'b1;
                pixels  <= pixels + 32'd8;
                if (!done && (written + 32'd1) >= words) begin
                    busy <= 1'b0;
                    done <= 1'b1;
                end
            end
        end

        if (rst) begin
            busy <= 1'b0; done <= 1'b0; d_valid <= 1'b0; d_we <= 1'b0;
            issued <= 32'd0; inflight <= 5'd0; written <= 32'd0;
            pipe_q <= 6'd0;
            fq_w <= {FW{1'b0}}; fq_r <= {FW{1'b0}};
            pixels <= 32'd0; clocks <= 32'd0;
        end
    end
endmodule

`default_nettype wire
