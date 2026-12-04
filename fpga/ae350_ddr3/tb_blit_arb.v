// SPDX-License-Identifier: GPL-3.0-only
`default_nettype none

// The blitter and the screen on one DDR3 port: fpga/ae350_ddr3/blit_stream.v
// and the real fpga/ae350_ddr3/ddr3_arb.v, with video scanout traffic and CPU
// traffic beside them.
//
// This is the measurement the earlier benches could not make.  tb_blit_stream.v
// drives the engine against a model of the port and gets 400 Mpx/s with it free
// and 200-300 Mpx/s with it refusing one request in two or three; but the real
// arbiter decides that for itself, from three clients with the priority the
// hardware has, and the question the operator's frame rate rests on is what the
// blitter gets when the screen is being scanned out of the same array.
//
// The traffic:
//   * video asks for a line's 160 words at the rate the raster needs them --
//     one line every 22.2 us, 160 words back to back, which is vid_fetch's
//     shape and about 2 per cent of the port, as `ddr3_arb`'s own comments
//     note for the video's share;
//   * the CPU posts a write every 69 ns, one word at a time, which is the
//     posted-write rate entry 35 measured, and reads back one word in four.
//     Its addresses sit above the blitter's destination, so the two never
//     touch the same word -- a bench whose clients share memory measures the
//     sharing, not the arbitration;
//   * the blitter copies a 1280x720 frame as fast as it can.
//
// What is reported is the blitter's own frame time and pixel rate, whether the
// picture it wrote is correct, and the arbiter's error flags.
`timescale 1ns/1ps

module tb_blit_arb;
    reg pclk = 1'b0, rst = 1'b1;
    always #5 pclk = ~pclk;                 // 100 MHz

    localparam integer FRAME_WORDS = 160 * 720;

    // ---- the arbiter ------------------------------------------------------
    wire         v_valid, v_ready, v_rvalid;
    reg  [24:0]  v_addr = 25'd0;
    wire         c_valid, c_ready, c_rvalid;
    reg          c_valid_r = 1'b0, c_we_r = 1'b0;
    wire         c_we = c_we_r;
    reg  [24:0]  c_addr_r = 25'd0;
    reg  [255:0] c_wdata_r = 256'd0;
    reg  [31:0]  c_wmask_r = 32'd0;
    wire         b_valid, b_ready, b_we, b_rvalid;
    wire [24:0]  b_addr;
    wire [255:0] b_wdata;
    wire [31:0]  b_wmask;
    wire [255:0] a_rdata;
    wire         x_valid, x_we;
    reg          x_ready = 1'b1;      // the bench is the controller: it drives ready
    reg          x_rvalid = 1'b0;
    wire [24:0]  x_addr;
    wire [255:0] x_wdata;
    reg  [255:0] x_rdata = 256'd0;
    wire [31:0]  x_wmask;
    wire [29:0]  arb_dbg;

    ddr3_arb arb (
        .pclk(pclk), .rst(rst),
        .v_valid(v_valid), .v_ready(v_ready), .v_addr(v_addr), .v_rvalid(v_rvalid),
        .b_valid(b_valid), .b_ready(b_ready), .b_we(b_we), .b_addr(b_addr),
        .b_wdata(b_wdata), .b_wmask(b_wmask), .b_rvalid(b_rvalid),
        .c_valid(c_valid), .c_ready(c_ready), .c_we(c_we), .c_addr(c_addr_r),
        .c_wdata(c_wdata_r), .c_wmask(c_wmask_r), .c_rvalid(c_rvalid), .rdata(a_rdata),
        .x_valid(x_valid), .x_ready(x_ready), .x_we(x_we), .x_addr(x_addr),
        .x_wdata(x_wdata), .x_wmask(x_wmask), .x_rvalid(x_rvalid), .x_rdata(x_rdata),
        .dbg(arb_dbg));

    // ---- the array, declared before anything reads it ---------------------
    localparam integer MW = 1 << 19;
    reg [255:0] arr [0:MW-1];

    // ---- the controller's side: a word every other clock, reads back late --
    reg [5:0] xq = 6'd0;                    // reads accepted, not yet returned
    // 32 bits, because this holds an absolute cycle count: `cyc` runs for the
    // whole frame, and `cyc + 44` truncated to 6 bits wraps modulo 64, which
    // made the return test below fire almost at once.  The model then had a
    // read latency of one or two clocks rather than the 44 it prints, so the
    // engine looked port-bound at DEPTH 4 -- 174.6 Mpx/s -- when it is
    // latency-bound, and the bench agreed with nothing on the board.  At the
    // corrected 44 clocks DEPTH 4 gives 50.3 Mpx/s, against the 45.4 the
    // board measures, and DEPTH 16 saturates the port at 174.6 (entry 87).
    reg [31:0] xlat [0:63];
    reg [24:0] xa  [0:63];
    integer   xh = 0, xt = 0;
    integer   cyc = 0, wb;
    reg [255:0] wtmp;


    always @(posedge pclk) begin
        cyc <= cyc + 1;
        x_rvalid <= 1'b0;
        if (rst) begin
            xh <= 0; xt <= 0; xq <= 6'd0;
        end else begin
            if (x_valid && x_ready) begin
                if (x_we) begin
                    // a write lands under its byte mask, as ddr3_ctl applies it
                    wtmp = arr[x_addr];
                    for (wb = 0; wb < 32; wb = wb + 1)
                        if (!x_wmask[wb]) wtmp[8*wb +: 8] = x_wdata[8*wb +: 8];
                    arr[x_addr] <= wtmp;
                end else begin
                    xa[xt % 64]  <= x_addr;
                    xlat[xt % 64] <= cyc + 44;   // the array's read latency
                    xt <= xt + 1;
                end
            end
            if (xh != xt && cyc >= xlat[xh % 64]) begin
                x_rdata  <= pat(xa[xh % 64]);
                x_rvalid <= 1'b1;
                xh <= xh + 1;
            end
        end
    end
    // the controller takes a request every second clock
    always @(negedge pclk) x_ready <= ~x_ready;

    function [255:0] pat(input [24:0] a);
        integer i;
        begin
            for (i = 0; i < 8; i = i + 1)
                pat[32*i +: 32] = {8'hff, 8'(a[12:5] ^ i), 8'(a[4:0] + i), 8'(a[20:13])};
        end
    endfunction

    // ---- video: one line of 160 words every 2222 clocks -------------------
    reg [15:0] vleft = 16'd0;
    reg [24:0] vcur  = 25'd0;
    integer    vgap  = 0;
    assign v_valid = (vleft != 16'd0);
    always @(posedge pclk) begin
        if (rst) begin
            vleft <= 16'd0; vgap <= 0;
        end else if (vleft == 16'd0) begin
            if (vgap >= 2222) begin
                vleft <= 16'd160;
                vcur  <= 25'd0;                 // the frame buffer's first line
                vgap  <= 0;
            end else
                vgap <= vgap + 1;
        end else if (v_ready) begin
            vleft <= vleft - 1'b1;
            vcur  <= vcur + 1'b1;
        end
        v_addr <= vcur;
    end

    // ---- the CPU: a posted write every 7 clocks, a read in four ----------
    assign c_valid = c_valid_r;
    integer cdiv = 0, cphase = 0, n_cw = 0, n_cr = 0;
    always @(posedge pclk) begin
        c_valid_r <= 1'b0;
        if (!rst) begin
            if (cdiv >= 7) begin
                cdiv  <= 0;
                cphase <= (cphase + 1) % 4;
                c_valid_r <= 1'b1;
                if (cphase == 0) begin
                    c_we_r    <= 1'b0;          // a read, once in four
                    c_addr_r  <= 25'h0a00000 + {20'd0, n_cr[9:0], 5'd0};
                    n_cr      <= n_cr + 1;
                end else begin
                    c_we_r    <= 1'b1;          // a posted write
                    c_addr_r  <= 25'h0800000 + {20'd0, n_cw[9:0], 5'd0};
                    c_wdata_r <= {32'hdead0000, n_cw};
                    c_wmask_r <= 32'd0;
                    n_cw      <= n_cw + 1;
                end
            end else
                cdiv <= cdiv + 1;
        end
    end

    // ---- the blitter: a 1280x720 page as one rectangle ---------------------
    reg          req_tog = 1'b0;
    reg  [27:0]  dst_px = 28'h20000 * 8, src_px = 28'd0;
    reg  [13:0]  stride = 14'd1280;
    reg  [15:0]  width = 16'd1280, height = 16'd720;
    reg  [2:0]   op = 3'd0;
    reg  [31:0]  fill_pix = 32'hff204060, key_pix = 32'd0;
    wire         ack_tog, busy, done;
    wire [31:0]  words, clocks;

    // DEPTH is named here rather than left to the module's default so that the
    // bench measures the engine that ships; top.v names 8 too.  Entry 87 held
    // the first form at 4 because its flat FIFO's read multiplexer cost pclk
    // at 16; the rectangle engine's FIFO is a RAM behind a head register
    // (entry 90).
    localparam integer DEPTH = 8;

    blit_stream #(.AW(25), .DEPTH(DEPTH)) blit (
        .clk(pclk), .rst(rst),
        .req_tog(req_tog), .ack_tog(ack_tog),
        .dst_px(dst_px), .src_px(src_px), .dst_stride(stride), .src_stride(stride),
        .width(width), .height(height),
        .op(op), .fill_pix(fill_pix), .key_pix(key_pix),
        .busy(busy), .done(done), .words(words), .clocks(clocks),
        .d_valid(b_valid), .d_ready(b_ready), .d_we(b_we), .d_addr(b_addr),
        .d_wdata(b_wdata), .d_wmask(b_wmask),
        .d_rvalid(b_rvalid), .d_rdata(a_rdata));

    // ---- run --------------------------------------------------------------
    integer k, bad;
    real    ms, mpx;

    initial begin
        for (k = 0; k < MW; k = k + 1) arr[k] = 256'd0;
        repeat (6) @(negedge pclk);
        rst = 1'b0;
        repeat (20) @(negedge pclk);
        $display("blitter copying a 1280x720 frame with scanout and CPU traffic on the same port");
        @(negedge pclk); req_tog = ~req_tog;
        wait (ack_tog == req_tog);
        repeat (8) @(negedge pclk);   // let the last write reach the model

        ms  = clocks / 100.0e6 * 1000.0;
        mpx = 8.0 * words / (clocks / 100.0e6) / 1e6;
        bad = 0;
        for (k = 0; k < FRAME_WORDS; k = k + 1)
            if (arr[25'h20000 + k] !== pat(k)) bad = bad + 1;

        $display("  blitter: %0d words, %0d clocks = %.2f ms, %.1f Mpx/s, %0d bad",
                 FRAME_WORDS, clocks, ms, mpx, bad);
        $display("  1280x720 at that rate: %.1f fps", 1000.0 / ms);
        $display("  CPU meanwhile: %0d writes and %0d reads accepted", n_cw, n_cr);
        $display("  arbiter: b_err=%0d c_err=%0d v_err=%0d",
                 arb_dbg[29], arb_dbg[28], arb_dbg[27]);
        if (bad == 0 && arb_dbg[29] === 1'b0 && arb_dbg[28] === 1'b0)
            $display("PASS  blitter: whole frame correct beside scanout and CPU traffic");
        else
            $display("FAIL  blitter: %0d bad words, b_err=%0d c_err=%0d",
                     bad, arb_dbg[27], arb_dbg[26]);
        $finish;
    end

    initial begin
        #20000000;
        $display("FAIL  blitter: did not finish in 20 ms");
        $finish;
    end
endmodule

`default_nettype wire
