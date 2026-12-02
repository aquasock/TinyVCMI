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
//     request order, one word a clock, and it is the array's contents -- not a
//     regenerated pattern, which would hide a source the test set up specially;
//   * a write lands in the array the cycle it is taken, byte by byte under the
//     write mask, as ddr3_ctl applies it;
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
    reg  [31:0]  key_pix  = 32'h00123456;
    wire         busy, done;
    wire [31:0]  pixels, clocks;

    wire         d_valid, d_we;
    wire [24:0]  d_addr;
    wire [255:0] d_wdata;
    wire [31:0]  d_wmask;
    reg          d_ready = 1'b0;
    reg          d_rvalid = 1'b0;
    reg  [255:0] d_rdata = 256'd0;

    blit_stream #(.AW(25)) dut (
        .clk(clk), .rst(rst),
        .start(start), .dst_addr(dst_addr), .src_addr(src_addr),
        .words(words), .op(op), .fill_pix(fill_pix), .key_pix(key_pix),
        .busy(busy), .done(done), .pixels(pixels), .clocks(clocks),
        .d_valid(d_valid), .d_ready(d_ready), .d_we(d_we), .d_addr(d_addr),
        .d_wdata(d_wdata), .d_wmask(d_wmask),
        .d_rvalid(d_rvalid), .d_rdata(d_rdata));

    // ---- the array: 256-bit words, indexed by the port's own address ------
    // The port's address is a 256-bit word address (video_ddr3.v reads a
    // 1280-pixel line as 160 words at +1).  This bench used to model a byte
    // address shifted by 5, which made the engine's own wrong scaling agree
    // with the model and hid the fault; both are word addresses now.
    localparam integer MW = 1 << 19;
    reg [255:0] arr [0:MW-1];

    // What the destination holds before a keyed blit: never equal to a source
    // pixel, so any pixel left as this was suppressed.
    function [31:0] pref(input [31:0] w);
        pref = 32'hfe0000ff ^ {w[7:0], 8'h00, w[15:8], 8'h00};
    endfunction

    // The keyed source: pat() with every third pixel replaced by the key
    // itself, on a different 32-bit X lane each time so a match on the whole
    // word would be wrong and only an RGB match is right.
    function [255:0] patk(input [31:0] w, input [31:0] key);
        integer i;
        begin
            patk = pat(w);
            for (i = 0; i < 8; i = i + 3)
                patk[32*i +: 32] = {8'(8'h10 + w[7:0] + i), key[23:0]};
        end
    endfunction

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
    integer    qh = 0, qt = 0, b;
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
                if (d_we) begin
                    // ddr3_ctl takes a mask bit of 1 as "do not write this
                    // byte", byte k being bit k, so the model must merge rather
                    // than overwrite.  Ignoring the mask here is what made a
                    // broken colour-key look like a working one.
                    for (b = 0; b < 32; b = b + 1)
                        if (!d_wmask[b])
                            arr[d_addr][8*b +: 8] <= d_wdata[8*b +: 8];
                end
                else begin
                    q_idx[qt % 64] <= d_addr;
                    q_due[qt % 64] <= cyc + LAT;
                    qt <= qt + 1;
                end
            end
            if (qh != qt && cyc >= q_due[qh % 64]) begin
                d_rdata  <= arr[q_idx[qh % 64]];   // the array, not a regenerated pattern
                d_rvalid <= 1'b1;
                qh <= qh + 1;
            end
        end
    end

    // ---- the runs --------------------------------------------------------
    integer k, m, bad, first, nkey;
    real    ppc;
    reg [255:0] want, vsrc;
    reg [8*24-1:0] tail;

    task run(input [2:0] o, input [31:0] nwords, input [8*8-1:0] name);
        begin
            for (k = 0; k < MW; k = k + 1) arr[k] = 256'd0;
            for (k = 0; k < nwords; k = k + 1)
                arr[k] = (o == 3'd2) ? patk(k, key_pix) : pat(k);
            // COLORKEY needs a destination already holding something, so that
            // a kept pixel is distinguishable from one that was overwritten.
            for (k = 0; k < nwords; k = k + 1)
                arr[25'h20000 + k] = {8{pref(k)}};

            op = o; words = nwords;
            src_addr = 25'h0000000;
            // The destination must not overlap the source, or the copy overwrites
            // words it has not read yet: a 115,200-word source starting at 0 needs
            // more than word 115,200, so dst starts at word 131,072.
            dst_addr = 25'h20000;
            @(negedge clk); start = 1'b1; @(negedge clk); start = 1'b0;
            wait (done);
            repeat (2) @(negedge clk);

            bad = 0; first = -1; nkey = 0;
            for (k = 0; k < nwords; k = k + 1) begin
                vsrc = (o == 3'd2) ? patk(k, key_pix) : pat(k);
                want = (o == 3'd1) ? {8{fill_pix}} : vsrc;
                if (o == 3'd2)
                    // every pixel equal to the key keeps what the destination
                    // held; every other pixel takes the source
                    for (m = 0; m < 8; m = m + 1) begin
                        if (vsrc[32*m +: 24] == key_pix[23:0]) begin
                            want[32*m +: 32] = pref(k);
                            nkey = nkey + 1;
                        end
                    end
                if (arr[25'h20000 + k] !== want) begin
                    if (first < 0) first = k;
                    bad = bad + 1;
                end
            end
            ppc = 1.0 * pixels / (clocks + 1);
            // A keyed blit that never meets its key proves nothing: insist that
            // the pattern really does produce pixels equal to it.
            if (o == 3'd2 && nkey == 0) begin
                $display("  %0s %0d words: the test produced NO keyed pixels -- vacuous", name, nwords);
                bad = bad + 1;
            end
            if (bad)
                $display("  %0s %0d words: %0d px / %0d clk = %.2f px/clk, %0d bad (first %0d, keyed %0d)",
                         name, nwords, pixels, clocks, ppc, bad, first, nkey);
            else
                $display("  %0s %0d words: %0d px / %0d clk = %.2f px/clk, 0 bad (keyed %0d)",
                         name, nwords, pixels, clocks, ppc, nkey);
            if (bad && first >= 0 && first < 2)
                $display("      word %0d: got %064x want %064x", first,
                         arr[25'h20000 + first], want);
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
        run(3'd2, 32'd160,    "key ");
        run(3'd2, 32'd4096,   "key ");
        $finish;
    end
endmodule

`default_nettype wire
