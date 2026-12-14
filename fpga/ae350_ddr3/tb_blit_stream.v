// SPDX-License-Identifier: GPL-3.0-only
`default_nettype none

// The correctness bench for fpga/ae350_ddr3/blit_stream.v, the rectangle
// engine (core-log entry 90).
//
// The port model stays as simple as entry 87 left it, because a clever model
// is a second suspect:
//
//   * a read's word comes back exactly LAT clocks after it was taken, in
//     request order, one a clock, and it is the array's contents;
//   * a write lands in the array the clock it is taken, byte by byte under the
//     mask, a mask bit of 1 keeping the byte, as ddr3_ctl applies it;
//   * the port refuses requests as THR says: 1 never, N one clock in N, 0 at
//     random -- the port is shared, and only refusals show whether returns
//     can outrun writes.
//
// What is new is the reference.  Each run fills a region with data that
// differs word to word and pixel to pixel, works out what the region must
// hold afterwards pixel by pixel from the descriptor alone, and compares every
// word of the region, so a write outside the rectangle -- a missing edge mask,
// a row too long, a stride wrong -- fails as surely as a wrong pixel inside
// it.  A write or read outside the run's window fails the moment the port
// takes it.  The start comes from a 75 MHz clock unrelated to the engine's,
// as exts_video's does on the board.
//
// MUT_NOKEY (the key never masks) and MUT_NOEDGE (the edge masks left off)
// must fail: tools/sim_ae350_ddr3.sh runs them.  So must MUT_NOALIGN, which
// sends misaligned 32-bit blits down the direct path: the R32 runs below put
// the source and the destination at independent lanes with strides whose
// lanes differ (core-log entry 48).
`timescale 1ns/1ps

module tb_blit_stream;
    reg clk = 1'b0, rst = 1'b1;
    always #5 clk = ~clk;                 // pclk, 100 MHz
    reg bclk = 1'b0;
    always #6.667 bclk = ~bclk;           // bus_clk, 75 MHz

    parameter integer DEPTH = 8;
    integer LAT = 4;                      // clocks from a read taken to its word
    integer THR = 1;                      // 1 always ready, N free N-1 in N, 0 random

    // ---- the descriptor, on the bus clock ---------------------------------
    reg          req_tog = 1'b0;
    reg  [29:0]  dst_px = 30'd0, src_px = 30'd0;
    reg  [13:0]  dst_stride = 14'd0, src_stride = 14'd0;
    reg  [15:0]  width = 16'd0, height = 16'd0;
    reg  [2:0]   op = 3'd0;
    reg  [31:0]  fill_pix = 32'hff204060;
    reg  [31:0]  key_pix  = 32'h00123456;
    // the 8-bit source's palette, and its write port
    localparam integer PAL_W = 200000;    // where the table lives in the array
    reg  [24:0]  pal_px = PAL_W;
    reg          pal_reload = 1'b0;
    reg  [31:0]  pal [0:255];
    wire         ack_tog, busy, done;
    wire [31:0]  words, clocks;

    wire         d_valid, d_we;
    wire [24:0]  d_addr;
    wire [255:0] d_wdata;
    wire [31:0]  d_wmask;
    reg          d_ready = 1'b0;
    reg          d_rvalid = 1'b0;
    reg  [255:0] d_rdata = 256'd0;

    blit_stream #(.AW(25), .DEPTH(DEPTH)) dut (
        .clk(clk), .rst(rst),
        .req_tog(req_tog), .ack_tog(ack_tog),
        .dst_px(dst_px), .src_px(src_px),
        .dst_stride(dst_stride), .src_stride(src_stride),
        .width(width), .height(height),
        .op(op), .fill_pix(fill_pix), .key_pix(key_pix),
        .pal_px(pal_px), .pal_reload(pal_reload),
        .busy(busy), .done(done), .words(words), .clocks(clocks),
        .d_valid(d_valid), .d_ready(d_ready), .d_we(d_we), .d_addr(d_addr),
        .d_wdata(d_wdata), .d_wmask(d_wmask),
        .d_rvalid(d_rvalid), .d_rdata(d_rdata));

    // ---- the array and its reference, 256-bit words -----------------------
    localparam integer MW = 1 << 18;
    reg [255:0] arr   [0:MW-1];
    reg [255:0] exp_m [0:MW-1];

    // the windows the port may touch in this run, in words
    integer wlo = 0, whi = 0, rlo = 0, rhi = 0;

    // ---- the port model ---------------------------------------------------
    reg [24:0] q_idx [0:63];
    integer    q_due [0:63];
    integer    qh = 0, qt = 0, b, cyc = 0, seed = 1;
    reg [255:0] wtmp;

    always @(posedge clk) begin
        cyc <= cyc + 1;
        d_rvalid <= 1'b0;
        d_ready <= (THR == 1) ? 1'b1 : (THR == 0) ? $random(seed) % 3 != 0
                                     : ((cyc % THR) != 0);
        if (rst) begin
            qh <= 0; qt <= 0;
        end else begin
            if (d_valid && d_ready) begin
                if (d_we) begin
                    if (d_addr < wlo || d_addr >= whi) begin
                        $display("FAIL  a write to word %0d, outside %0d..%0d", d_addr, wlo, whi - 1);
                        $finish;
                    end
                    wtmp = arr[d_addr];
                    for (b = 0; b < 32; b = b + 1)
                        if (!d_wmask[b]) wtmp[8*b +: 8] = d_wdata[8*b +: 8];
                    arr[d_addr] <= wtmp;
                end else begin
                    // The palette load reads its 32 words where the table
                    // sits; every other read must be inside the run's window.
                    if ((d_addr < rlo || d_addr >= rhi) &&
                        !(d_addr >= PAL_W && d_addr < PAL_W + 32)) begin
                        $display("FAIL  a read of word %0d, outside %0d..%0d", d_addr, rlo, rhi - 1);
                        $finish;
                    end
                    q_idx[qt % 64] <= d_addr;
                    q_due[qt % 64] <= cyc + LAT;
                    qt <= qt + 1;
                end
            end
            if (qh != qt && cyc >= q_due[qh % 64]) begin
                d_rdata  <= arr[q_idx[qh % 64]];
                d_rvalid <= 1'b1;
                qh <= qh + 1;
            end
        end
    end

    // ---- helpers ----------------------------------------------------------
    function integer rnd(input integer n);
        rnd = $unsigned($random(seed)) % n;
    endfunction

    // a pixel of a word, read and written in the reference
    function [31:0] getp(input integer p);
        reg [255:0] t;
        begin
            t = exp_m[p >> 3];
            getp = t[32*(p & 7) +: 32];
        end
    endfunction
    task putp(input integer p, input [31:0] v);
        reg [255:0] t;
        begin
            t = exp_m[p >> 3];
            t[32*(p & 7) +: 32] = v;
            exp_m[p >> 3] = t;
        end
    endtask

    // ---- one blit ---------------------------------------------------------
    integer k, m, r, c, bad, first, nkey, tkey, tests, fails, want_words, guard;
    integer i;
    integer lim;
    reg [31:0] sp, pv;
    real    ppc;

    // Fill words 0..lim-1 with data unlike its neighbours; for a keyed run,
    // about one source pixel in three is the key, with a varying X byte so
    // only an RGB match is right.
    task setup(input integer l, input [2:0] o);
        reg [255:0] t;
        integer i;
        begin
            lim = l;
            for (k = 0; k < l; k = k + 1) begin
                for (i = 0; i < 8; i = i + 1) begin
                    pv = {8'(k * 7 + i), 8'(k[7:0] ^ (i * 37)), 8'(k[15:8] + i), 8'(k[23:16] ^ 8'h5a)};
                    if (o == 3'd2 && ((k * 8 + i) % 3 == 0))
                        pv = {8'(k + i + 8'h10), key_pix[23:0]};
                    t[32*i +: 32] = pv;
                end
                arr[k] = t;
                exp_m[k] = t;
            end
        end
    endtask

    task blit(input [2:0] o, input [27:0] dp, input [27:0] spx,
              input [13:0] ds, input [13:0] ss, input [15:0] w, input [15:0] h,
              input [8*12-1:0] name);
        begin
            // the reference, from the descriptor alone; the source and the
            // destination windows never overlap, so the source read here is
            // the source the engine reads
            nkey = 0; want_words = 0;
            for (r = 0; r < h; r = r + 1) begin
                if (w != 0)
                    want_words = want_words + (((dp + r * ds) % 8 + w - 1) / 8) + 1;
                for (c = 0; c < w; c = c + 1) begin
                    sp = getp(spx + r * ss + c);
                    if (o == 3'd1)
                        putp(dp + r * ds + c, fill_pix);
                    else if (o == 3'd2 && sp[23:0] == key_pix[23:0])
                        nkey = nkey + 1;
                    else
                        putp(dp + r * ds + c, sp);
                end
            end
            if (w == 0) want_words = 0;
            tkey = tkey + nkey;

            // the descriptor, then the toggle a bus clock later
            @(posedge bclk);
            op <= o; dst_px <= dp; src_px <= spx;
            dst_stride <= ds; src_stride <= ss; width <= w; height <= h;
            @(posedge bclk);
            req_tog <= ~req_tog;
            @(posedge bclk);
            guard = 0;
            while (ack_tog != req_tog && guard < 4000000) begin
                @(posedge bclk); guard = guard + 1;
            end
            repeat (2) @(posedge clk);

            bad = 0; first = -1;
            for (k = 0; k < lim; k = k + 1)
                if (arr[k] !== exp_m[k]) begin
                    if (first < 0) first = k;
                    bad = bad + 1;
                end
            if (guard >= 4000000) bad = bad + 1;
            if (words != want_words) bad = bad + 1;
            // Every word the read side took must have been popped: a row that
            // leaves one behind still draws correctly and corrupts the next.
            if (dut.q_cnt !== 0 || dut.pipe_q !== 0) begin
                bad = bad + 1;
                $display("  %0s: FIFO not drained, q_cnt %0d pipe_q %0d",
                         name, dut.q_cnt, dut.pipe_q);
            end
            ppc = 8.0 * words / (clocks + 1);
            tests = tests + 1;
            if (bad) begin
                fails = fails + 1;
                if (fails <= 6) begin
                    $display("  %0s lat %0d thr %0d: dst %0d src %0d stride %0d/%0d %0dx%0d: %0d bad words (first %0d), %0d writes want %0d%0s",
                             name, LAT, THR, dp, spx, ds, ss, w, h, bad, first, words, want_words,
                             guard >= 4000000 ? ", NEVER FINISHED" : "");
                    if (first >= 0)
                        $display("      word %0d: got  %064x\n               want %064x", first, arr[first], exp_m[first]);
                end
                if (fails >= 6) begin
                    $display("FAIL  blit_stream: stopped at %0d wrong rectangles", fails);
                    $finish;
                end
            end
        end
    endtask

    // a byte of the reference, for an 8-bit source
    function [7:0] getb(input integer p);
        reg [255:0] t;
        begin
            t = exp_m[p >> 5];
            getb = t[8*(p & 31) +: 8];
        end
    endfunction

    // The table goes into the DDR3 once and the descriptor names it; the
    // engine reads it itself.  7 is the key, transparent; 9 is opaque and
    // shares its colour, so a colour-keyed run would drop it too.
    task load_pal;
        integer i;
        begin
            for (i = 0; i < 256; i = i + 1) begin
                pal[i] = {8'hff, 8'(i * 7), 8'(i ^ 8'h5a), 8'(i * 13)};
                if (i == 7)
                    pal[i] = {8'h00, 8'h12, 8'h34, 8'h56};
                if (i == 9)
                    pal[i] = {8'hff, 8'h12, 8'h34, 8'h56};
                arr[PAL_W + (i >> 3)][32*(i & 7) +: 32] = pal[i];
            end
        end
    endtask

    // Set every third source byte to a chosen index, so a keyed run really
    // meets pixels to leave alone.
    task plant_key(input integer words_used, input [7:0] idx);
        integer p;
        reg [255:0] t;
        begin
            for (p = 0; p < words_used * 32; p = p + 3) begin
                t = exp_m[p >> 5];
                t[8*(p & 31) +: 8] = idx;
                exp_m[p >> 5] = t;
                arr[p >> 5] = t;
            end
        end
    endtask

    // An 8-bit source's reference: the destination pixel a source byte expands
    // to, or, for a keyed run, that it is left alone because the palette colour
    // it maps to is the key.  The source and destination windows never overlap,
    // so the source read here is the source the engine reads.
    reg [7:0] sb;
    task blit8(input [2:0] o, input [27:0] dp, input [27:0] spx,
               input [13:0] ds, input [13:0] ss, input [15:0] w, input [15:0] h,
               input [8*12-1:0] name);
        begin
            nkey = 0; want_words = 0;
            for (r = 0; r < h; r = r + 1) begin
                if (w != 0)
                    want_words = want_words + (((dp + r * ds) % 8 + w - 1) / 8) + 1;
                for (c = 0; c < w; c = c + 1) begin
                    sb = getb(spx + r * ss + c);
                    if (o == 3'd4 && pal[sb][31:24] == 8'd0)
                        nkey = nkey + 1;
                    else
                        putp(dp + r * ds + c, pal[sb]);
                end
            end
            if (w == 0) want_words = 0;
            tkey = tkey + nkey;

            @(posedge bclk);
            op <= o; dst_px <= dp; src_px <= spx;
            dst_stride <= ds; src_stride <= ss; width <= w; height <= h;
            @(posedge bclk);
            req_tog <= ~req_tog;
            @(posedge bclk);
            guard = 0;
            while (ack_tog != req_tog && guard < 4000000) begin
                @(posedge bclk); guard = guard + 1;
            end
            repeat (2) @(posedge clk);

            bad = 0; first = -1;
            for (k = wlo; k < whi; k = k + 1)
                if (arr[k] !== exp_m[k]) begin
                    if (first < 0) first = k;
                    bad = bad + 1;
                end
            if (guard >= 4000000) bad = bad + 1;
            if (words != want_words) bad = bad + 1;
            if (dut.q_cnt !== 0 || dut.pipe_q !== 0) begin
                bad = bad + 1;
                $display("  %0s: FIFO not drained, q_cnt %0d pipe_q %0d",
                         name, dut.q_cnt, dut.pipe_q);
            end
            tests = tests + 1;
            if (bad) begin
                fails = fails + 1;
                if (fails <= 6) begin
                    $display("  %0s: dst %0d src %0d stride %0d/%0d %0dx%0d: %0d bad words (first %0d), %0d writes want %0d%0s",
                             name, dp, spx, ds, ss, w, h, bad, first, words, want_words,
                             guard >= 4000000 ? ", NEVER FINISHED" : "");
                    if (first >= 0)
                        $display("      word %0d: got  %064x\n               want %064x", first, arr[first], exp_m[first]);
                end
            end
        end
    endtask

    // a random rectangle: the source in words 0..8191, the destination in
    // 8192..16383, both at the same pixel of their words, strides that agree
    // in their low three bits unless the op is FILL
    integer off, w, h, ds, ss, o;
    task random_run;
        begin
            o = rnd(3);
            off = rnd(8);
            case (rnd(4))
                0: w = 1 + rnd(8);
                1: w = 1 + rnd(40);
                2: w = 1 + rnd(300);
                default: w = 1 + rnd(1280);
            endcase
            h = (rnd(4) == 0) ? 1 : 1 + rnd(20);
            if (w * h > 12000) h = 1 + 12000 / w;
            ds = w + rnd(64);
            ss = (o == 1 && rnd(2)) ? ds + rnd(8) : ds + 8 * rnd(8);
            setup(16384, o[2:0]);
            wlo = 8192; whi = 16384;
            rlo = 0; rhi = (o == 1) ? 0 : 8192;
            blit(o[2:0], 28'd65536 + 8 * rnd(64) + off,
                 (o == 1) ? 28'd8 * rnd(64) + rnd(8) : 28'd8 * rnd(64) + off,
                 ds[13:0], ss[13:0], w[15:0], h[15:0],
                 o == 0 ? "copy" : o == 1 ? "fill" : "key");
        end
    endtask

    // An R32 rectangle: COPY or COLORKEY with the source's and the
    // destination's lanes drawn independently and strides with independent
    // lanes, so rows drift against each other.  The source starts at least a
    // word in, because the engine reads from up to seven pixels before it.
    integer sl, dl;
    task random_al;
        begin
            o = rnd(2) ? 2 : 0;
            case (rnd(4))
                0: w = 1 + rnd(8);
                1: w = 1 + rnd(40);
                2: w = 1 + rnd(300);
                default: w = 1 + rnd(1280);
            endcase
            h = (rnd(4) == 0) ? 1 : 1 + rnd(20);
            if (w * h > 12000) h = 1 + 12000 / w;
            ds = w + rnd(64);
            ss = w + rnd(64);
            setup(16384, o[2:0]);
            wlo = 8192; whi = 16384;
            rlo = 0; rhi = 8192;
            blit(o[2:0], 28'd65536 + 8 * rnd(64) + rnd(8),
                 28'd8 + 8 * rnd(64) + rnd(8),
                 ds[13:0], ss[13:0], w[15:0], h[15:0],
                 o == 0 ? "r32 copy" : "r32 key");
        end
    endtask

    integer cfg, n;
    integer lats [0:1];
    integer thrs [0:3];

    initial begin
        lats[0] = 4; lats[1] = 44;
        thrs[0] = 1; thrs[1] = 2; thrs[2] = 3; thrs[3] = 0;
        tests = 0; fails = 0; tkey = 0;
        repeat (4) @(negedge clk);
        rst = 1'b0;
        repeat (4) @(negedge clk);
        $display("blit_stream: random rectangles, DEPTH %0d", DEPTH);

        // an empty rectangle finishes at once and touches nothing
        setup(16384, 3'd0); wlo = 0; whi = 0; rlo = 0; rhi = 0;
        blit(3'd0, 28'd65536, 28'd0, 14'd8, 14'd8, 16'd0, 16'd5, "empty");

        for (cfg = 0; cfg < 8; cfg = cfg + 1) begin
            LAT = lats[cfg / 4]; THR = thrs[cfg % 4];
            for (n = 0; n < 40; n = n + 1)
                random_run;
            for (n = 0; n < 30; n = n + 1)
                random_al;
        end

        // Every pair of lanes, over rows whose strides' lanes differ, so each
        // row starts at another shift: copy, then keyed.
        LAT = 44; THR = 0;
        for (dl = 0; dl < 8; dl = dl + 1)
            for (sl = 0; sl < 8; sl = sl + 1) begin
                setup(16384, 3'd0);
                wlo = 8192; whi = 16384; rlo = 0; rhi = 8192;
                blit(3'd0, 28'd65536 + 28'(dl), 28'd64 + 28'(sl), 14'd45, 14'd38,
                     16'd19, 16'd9, "r32 lanes");
                setup(16384, 3'd2);
                wlo = 8192; whi = 16384; rlo = 0; rhi = 8192;
                blit(3'd2, 28'd65536 + 28'(dl), 28'd64 + 28'(sl), 14'd45, 14'd38,
                     16'd19, 16'd9, "r32 lanes key");
            end

        // a misaligned 800x600 copy, for the rate R32 gives
        LAT = 44; THR = 2;
        setup(MW, 3'd0); wlo = 131072; whi = MW; rlo = 0; rhi = 115200;
        blit(3'd0, 28'd131072 * 8 + 3, 28'd8 + 5, 14'd1280, 14'd1280, 16'd800, 16'd600, "r32 window");
        $display("  r32 copy 800x600, lanes 3 and 5, lat 44, port free 1 in 2: %0d words in %0d clocks, %.2f px/clk",
                 words, clocks, 800.0 * 600.0 / (clocks + 1));

        // a page copy and a page fill, 1280x720 with no padding, for the rate
        LAT = 44; THR = 2;
        setup(MW, 3'd0); wlo = 131072; whi = MW; rlo = 0; rhi = 115200;
        blit(3'd0, 28'd131072 * 8, 28'd0, 14'd1280, 14'd1280, 16'd1280, 16'd720, "page copy");
        $display("  page copy 1280x720, lat 44, port free 1 in 2: %0d words in %0d clocks, %.2f px/clk",
                 words, clocks, ppc);
        setup(MW, 3'd1); wlo = 131072; whi = MW; rlo = 0; rhi = 0;
        blit(3'd1, 28'd131072 * 8, 28'd0, 14'd1280, 14'd1280, 16'd1280, 16'd720, "page fill");
        $display("  page fill 1280x720, port free 1 in 2: %0d words in %0d clocks, %.2f px/clk",
                 words, clocks, ppc);

        // ---- the 8-bit source ops ------------------------------------
        // An 8-bit source's bytes live in words 0..8191, the destination in
        // 8192 up.  The offset of the destination pixel within its word and
        // the source byte's own offset are varied independently, which is the
        // case that needs the two-word window.
        load_pal;
        key_pix <= pal[7];
        for (i = 0; i < 8; i = i + 1) begin
            setup(16384, 3'd0);
            plant_key(2048, 8'd0);
            wlo = 8192; whi = 16384; rlo = 0; rhi = 8192;
            blit8(3'd3, 28'd65536 + i, 28'd64 + i * 5, 14'd72, 14'd37,
                  16'd32, 16'd4, "b8 opaque");
            blit8(3'd4, 28'd65536 + i, 28'd64 + i * 5, 14'd72, 14'd37,
                  16'd32, 16'd4, "b8 keyed");
        end
        // wider and taller, and a single row
        setup(16384, 3'd0);
        plant_key(2048, 8'd0);
        wlo = 8192; whi = 16384; rlo = 0; rhi = 8192;
        blit8(3'd3, 28'd65539, 28'd131, 14'd320, 14'd301, 16'd300, 16'd6, "b8 wide");
        blit8(3'd4, 28'd65543, 28'd131, 14'd320, 14'd301, 16'd300, 16'd6, "b8 wide keyed");
        blit8(3'd3, 28'd65536, 28'd64, 14'd8, 14'd8, 16'd1, 16'd1, "b8 one pixel");
        blit8(3'd3, 28'd65537, 28'd65, 14'd8, 14'd8, 16'd7, 16'd1, "b8 one row, odd");

        if (tkey == 0) begin
            $display("  the keyed runs met NO key pixels -- vacuous");
            fails = fails + 1;
        end
        if (fails == 0)
            $display("PASS  blit_stream: %0d rectangles exact, %0d key pixels kept", tests, tkey);
        else
            $display("FAIL  blit_stream: %0d of %0d rectangles wrong", fails, tests);
        $finish;
    end
endmodule

`default_nettype wire
