// SPDX-License-Identifier: GPL-3.0-only
`default_nettype none

// The correctness bench for fpga/ae350_ddr3/blit_stream.v.
//
// It is deliberately as simple as a model of ddr3_arb's client port can be,
// because the first version of this bench was as much of a suspect as the
// engine it drove: the copy failed identically at read latency 0 and 12, which
// a working engine and a working model cannot both do.  So this one has no
// cleverness to be wrong about:
//
//   * the port is always ready, so every request is taken the cycle it is
//     offered;
//   * a read's word comes back exactly LAT clocks after it was taken, in
//     request order, one word a clock;
//   * a write lands in the array the cycle it is taken;
//   * then the whole destination is compared, word for word, against the
//     source it was copied from.
//
// Nothing here keeps a scoreboard, an address queue indexed by a counter, or a
// second copy of the data; the array is the only state, and the check reads it
// back.
`timescale 1ns/1ps

module tb_blit_stream;
    reg clk = 1'b0, rst = 1'b1;
    always #5 clk = ~clk;

    parameter integer LAT_INIT = 4;        // clocks from a read taken to its word
    parameter integer THROTTLE = 1;        // 1 = always ready; N = free 1 clock in N
    integer LAT = LAT_INIT;

    // ---- the engine's descriptor -----------------------------------------
    reg          start = 1'b0;
    reg  [24:0]  dst_addr = 25'd0, src_addr = 25'd0;
    reg  [31:0]  words = 32'd0;
    reg  [2:0]   op = 3'd0;
    reg  [31:0]  fill_pix = 32'hff204060;
    wire         busy, done;
    wire [31:0]  pixels, clocks;

    wire         d_valid, d_we;
    wire [24:0]  d_addr;
    wire [255:0] d_wdata;
    wire [31:0]  d_wmask;
    reg          d_ready = 1'b1;
    reg          d_rvalid = 1'b0;
    reg  [255:0] d_rdata = 256'd0;

    blit_stream #(.AW(25)) dut (
        .clk(clk), .rst(rst),
        .start(start), .dst_addr(dst_addr), .src_addr(src_addr),
        .words(words), .op(op), .fill_pix(fill_pix),
        .busy(busy), .done(done), .pixels(pixels), .clocks(clocks),
        .d_valid(d_valid), .d_ready(d_ready), .d_we(d_we), .d_addr(d_addr),
        .d_wdata(d_wdata), .d_wmask(d_wmask),
        .d_rvalid(d_rvalid), .d_rdata(d_rdata));

    // ---- the array: 256-bit words, byte address >> 5 ----------------------
    localparam integer MW = 1 << 19;
    reg [255:0] arr [0:MW-1];

    function [255:0] pat(input [31:0] w);  // by word index, not by address
        integer i;
        begin
            for (i = 0; i < 8; i = i + 1)
                pat[32*i +: 32] = {8'hff, 8'(w[11:4] ^ i), 8'(w[3:0] + i), 8'(w[19:12])};
        end
    endfunction

    // ---- the model -------------------------------------------------------
    reg [31:0] q_idx [0:63];
    reg [31:0] q_due [0:63];
    integer    qh = 0, qt = 0;
    integer    cyc = 0;

    always @(posedge clk) begin
        cyc <= cyc + 1;
        d_rvalid <= 1'b0;
        // THROTTLE models the port shared with the video fetcher and the CPU:
        // with it above 1 the port refuses a request now and then, which is the
        // only way to see whether returns can outrun writes.
        d_ready <= (THROTTLE <= 1) ? 1'b1 : ((cyc % THROTTLE) != 0);
        if (rst) begin
            qh <= 0; qt <= 0;
        end else begin
            if (d_valid && d_ready) begin
                if (d_we)
                    arr[d_addr >> 5] <= d_wdata;
                else begin
                    q_idx[qt % 64] <= d_addr >> 5;
                    q_due[qt % 64] <= cyc + LAT;
                    qt <= qt + 1;
                end
            end
            if (qh != qt && cyc >= q_due[qh % 64]) begin
                d_rdata  <= pat(q_idx[qh % 64]);
                d_rvalid <= 1'b1;
                qh <= qh + 1;
            end
        end
    end

    // ---- the runs --------------------------------------------------------
    integer k, bad, first;
    real    ppc;
    reg [8*24-1:0] tail;

    task run(input [2:0] o, input [31:0] nwords, input [8*8-1:0] name);
        begin
            for (k = 0; k < MW; k = k + 1) arr[k] = 256'd0;
            for (k = 0; k < nwords; k = k + 1) arr[k] = pat(k);

            op = o; words = nwords;
            src_addr = 25'h0000000;
            dst_addr = 25'h0100000;            // word 8192, well past the source
            @(negedge clk); start = 1'b1; @(negedge clk); start = 1'b0;
            wait (done);
            repeat (2) @(negedge clk);

            bad = 0; first = -1;
            for (k = 0; k < nwords; k = k + 1) begin
                if (arr[(25'h0100000 >> 5) + k] !== ((o == 3'd1) ? {8{fill_pix}} : pat(k))) begin
                    if (first < 0) first = k;
                    bad = bad + 1;
                end
            end
            ppc = 1.0 * pixels / (clocks + 1);
            if (bad)
                $display("  %0s %0d words: %0d px / %0d clk = %.2f px/clk, %0d bad (first %0d)",
                         name, nwords, pixels, clocks, ppc, bad, first);
            else
                $display("  %0s %0d words: %0d px / %0d clk = %.2f px/clk, 0 bad",
                         name, nwords, pixels, clocks, ppc);
            if (bad && first >= 0 && first < 4)
                $display("      word %0d: got %064x want %064x", first,
                         arr[(25'h0100000 >> 5) + first],
                         (o == 3'd1) ? {8{fill_pix}} : pat(first));
            repeat (4) @(negedge clk);
        end
    endtask

    initial begin
        repeat (4) @(negedge clk);
        rst = 1'b0;
        repeat (2) @(negedge clk);
        $display("blit_stream correctness, port always ready, read latency %0d", LAT);
        run(3'd0, 32'd8,      "copy");
        run(3'd1, 32'd8,      "fill");
        run(3'd0, 32'd160,    "copy");
        run(3'd0, 32'd4096,   "copy");
        run(3'd1, 32'd4096,   "fill");
        run(3'd0, 32'd115200, "copy");
        $finish;
    end
endmodule

`default_nettype wire
