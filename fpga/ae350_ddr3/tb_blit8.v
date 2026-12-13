// SPDX-License-Identifier: GPL-3.0-only
//
// A fast, focused bench for blit_stream's 8-bit source ops (3 opaque, 4
// keyed), where the full bench tb_blit_stream.v takes minutes.  It runs a
// handful of small rectangles with a fixed read latency and a always-ready
// port, so a failure is a few seconds away, and it prints the source bytes,
// the expected word and the word the engine wrote so the first wrong pixel
// names its own cause.
//
//   iverilog -g2012 -o /tmp/tb8.vvp tb_blit8.v blit_stream.v && vvp /tmp/tb8.vvp
`timescale 1ns / 1ps

module tb_blit8;
    reg clk = 1'b0;
    always #5 clk = ~clk;
    reg bclk = 1'b0;
    always #6.667 bclk = ~bclk;

    localparam integer MW = 1 << 16;          // 256-bit words; large enough that
                                              // a high destination and a high
                                              // source alias to different words

    reg rst = 1'b1;
    reg          req_tog = 1'b0;
    reg  [29:0]  dst_px = 30'd0, src_px = 30'd0;
    reg  [13:0]  dst_stride = 14'd0, src_stride = 14'd0;
    reg  [15:0]  width = 16'd0, height = 16'd0;
    reg  [2:0]   op = 3'd0;
    reg  [31:0]  fill_pix = 32'd0, key_pix = 32'd0;
    reg  [24:0]  pal_px = 25'd12000;      // the table's first 256-bit word
    reg          pal_reload = 1'b0;
    wire         ack_tog, busy, done;
    wire [31:0]  words, clocks;
    wire         d_valid, d_we;
    wire [24:0]  d_addr;
    wire [255:0] d_wdata;
    wire [31:0]  d_wmask;
    reg          d_ready = 1'b0, d_rvalid = 1'b0;
    reg  [255:0] d_rdata = 256'd0;

    blit_stream #(.AW(25), .DEPTH(8)) dut (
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

    // ---- memory, and the port model --------------------------------------
    reg [255:0] mem [0:MW-1];
    reg [255:0] dst_old [0:1023];
    reg [31:0]  now_ [0:1023];
    integer t_off, t_j;
    reg [31:0]  pal [0:255];
    localparam integer PAL_W = 12000;     // where the table lives in the DDR3
    integer lat = 3;
    integer rd_left = 0;
    reg [24:0] rd_addr = 25'd0;

    always @(posedge clk) begin
        d_rvalid <= 1'b0;
        if (rst) begin
            d_ready <= 1'b0;
            rd_left <= 0;
        end else begin
            // a taken request retires at once, or starts the read latency
            if (d_valid && d_ready) begin
                if (d_we) begin
                    // apply the write: mask bit 1 keeps the stored byte
                    for (int i = 0; i < 32; i = i + 1)
                        if (!d_wmask[i])
                            mem[d_addr % MW][8*i +: 8] <= d_wdata[8*i +: 8];
                    d_ready <= 1'b1;
                end else begin
                    rd_addr <= d_addr;
                    rd_left <= lat;
                    d_ready <= 1'b0;
                end
            end else if (rd_left > 0) begin
                rd_left <= rd_left - 1;
                if (rd_left == 1) begin
                    d_rdata  <= mem[rd_addr % MW];
                    d_rvalid <= 1'b1;
                    d_ready  <= 1'b1;
                end
            end else
                d_ready <= 1'b1;
        end
    end

    // ---- helpers ----------------------------------------------------------
    function [7:0] bget(input integer p);
        bget = mem[(p >> 5) % MW][8*(p & 31) +: 8];
    endfunction
    task bput(input integer p, input [7:0] v);
        mem[(p >> 5) % MW][8*(p & 31) +: 8] = v;
    endtask
    function [31:0] pget(input integer p);
        pget = mem[(p >> 3) % MW][32*(p & 7) +: 32];
    endfunction

    // Read addresses the engine issued, so the source address's width can be
    // checked directly.  The aliased memory cannot show it: truncating a byte
    // address to 28 bits and then taking it modulo the bench's small memory
    // drops the same bits either way, so the two look identical.
    reg         cap_on = 1'b0;
    integer     nreads = 0;
    integer     rds [0:4095];
    integer     max_rd = 0;

    integer fails = 0, tests = 0;
    integer want_words = 0;

    // One 8-bit blit: snapshot the destination, run it, then build the
    // expected word lane by lane -- a lane inside the rectangle is that
    // source byte's palette colour unless it is the key, and a lane outside
    // keeps the byte the destination already held.
    task run8(input [2:0] o, input integer dp, input integer sp,
              input integer ds, input integer ss, input integer w, input integer h,
              input [8*24-1:0] name);
        integer r, c, k, b, first, bad, dw, dwn, nw, base, lane, rel, j, waited, last_word;
        reg [255:0] want;
        begin : run8_body
            settle;
            // destination words this blit touches, and their prior contents
            want_words = 0;
            nw = 0;
            for (r = 0; r < h; r = r + 1) begin
                dw  = (dp + r*ds) >> 3;
                dwn = (((dp + r*ds) % 8) + w - 1) / 8 + 1;
                want_words = want_words + dwn;
                for (c = 0; c < dwn; c = c + 1) begin
                    now_[nw] = dw + c;
                    dst_old[nw] = mem[(dw + c) % MW];
                    nw = nw + 1;
                end
            end
            // run it
            @(posedge bclk);
            op <= o; dst_px <= dp; src_px <= sp;
            dst_stride <= ds; src_stride <= ss; width <= w; height <= h;
            @(posedge bclk);
            req_tog <= ~req_tog;
            @(posedge bclk);
            cap_on = 1'b1; nreads = 0; max_rd = 0;
            waited = 0;
            while (ack_tog != req_tog && waited < 200000) begin
                @(posedge bclk); waited = waited + 1;
            end
            repeat (3) @(posedge clk);

            // check each touched word lane by lane
            first = -1; bad = 0;
            for (k = 0; k < nw; k = k + 1) begin
                want = dst_old[k];
                for (lane = 0; lane < 8; lane = lane + 1) begin
                    base = now_[k] * 8 + lane;   // the destination pixel
                    // which rectangle pixel is this, if any
                    rel = -1;
                    for (r = 0; r < h && rel < 0; r = r + 1) begin
                        t_off = base - (dp + r*ds);
                        if (t_off >= 0 && t_off < w) rel = r * 100000 + t_off;
                    end
                    if (rel >= 0) begin
                        r = rel / 100000;
                        c = rel % 100000;
                        b = bget(sp + r*ss + c);
                        if (o == 3'd4 && pal[b][31:24] == 8'd0)
                            ; // transparent entry: keeps the old bytes
                        else
                            want[32*lane +: 32] = pal[b];
                    end
                end
                if (mem[now_[k] % MW] !== want) begin
                    if (first < 0) first = now_[k];
                    bad = bad + 1;
                end
            end
            cap_on = 1'b0;
            // The last source byte the row needs is sp + (h-1)*ss + w - 1, and
            // its 256-bit word must be one the engine actually read.  A 28-bit
            // source port would wrap it to a different word, so this is what
            // proves the 30-bit address reached the DDR3.
            if (w > 0 && h > 0) begin
                last_word = (sp + (h - 1) * ss + w - 1) >> 5;
                if (max_rd != last_word) begin
                    $display("FAIL %0s: last source word read %0d, expected %0d",
                             name, max_rd, last_word);
                    fails = fails + 1;
                    tests = tests + 1;
                    disable run8_body;
                end
            end
            // The FIFO must be empty when the blit reports done: every word
            // the read side took has to have been popped by the write side.
            // A row that pops one word too few or too many still looks right
            // on this blit and corrupts the next, so it is checked here.
            if (dut.q_cnt !== 0 || dut.pipe_q !== 0) begin
                $display("FAIL %0s: FIFO not drained, q_cnt %0d pipe_q %0d",
                         name, dut.q_cnt, dut.pipe_q);
                fails = fails + 1;
                tests = tests + 1;
                disable run8_body;
            end
            tests = tests + 1;
            if (waited >= 200000) begin
                $display("FAIL %0s: never finished", name);
                fails = fails + 1;
            end else if (bad) begin
                fails = fails + 1;
                $display("FAIL %0s: dst %0d src %0d ds %0d ss %0d %0dx%0d: %0d bad, first word %0d",
                         name, dp, sp, ds, ss, w, h, bad, first);
                $display("     words %0d want %0d (spans %0d touched words)",
                         words, want_words, nw);
                $display("     got  %064x", mem[first % MW]);
            end else
                $display("ok   %0s: dst %0d src %0d %0dx%0d", name, dp, sp, w, h);
        end
    endtask

    task settle;
        begin
            rst = 1'b1;
            repeat (6) @(negedge clk);
            rst = 1'b0;
            repeat (6) @(negedge clk);
        end
    endtask

    // The palette's own load reads PAL_W..PAL_W+31 and is not the blit's
    // source, so its addresses are left out.
    always @(posedge clk) if (cap_on && d_valid && d_ready && !d_we) begin
        if (!(d_addr >= PAL_W && d_addr < PAL_W + 32)) begin
            if (nreads < 4096) rds[nreads] = d_addr;
            if (d_addr > max_rd) max_rd = d_addr;
            nreads = nreads + 1;
        end
    end

    integer i;
    initial begin
        for (i = 0; i < MW; i = i + 1) begin
            for (t_j = 0; t_j < 32; t_j = t_j + 1)
                mem[i][8*t_j +: 8] = 8'((i * 31 + t_j * 17) & 255);
        end
        // The table: opaque entries, a transparent one, and a pair that
        // shares its colour and differs only in alpha -- a run that keyed on
        // the colour would drop both of that pair and fail here.
        for (i = 0; i < 256; i = i + 1) begin
            pal[i] = {8'hff, 8'(i * 7), 8'(i ^ 8'h5a), 8'(i * 13)};
            if (i == 3)
                pal[i] = {8'h00, 8'h11, 8'h22, 8'h33};       // transparent
            // 7 is the key: the driver marks it transparent.  9 is an ordinary
            // opaque entry that happens to share its colour, which Heroes 3
            // palettes do constantly.  Keying on the colour would drop both.
            if (i == 7)
                pal[i] = {8'h00, 8'h12, 8'h34, 8'h56};
            if (i == 9)
                pal[i] = {8'hff, 8'h12, 8'h34, 8'h56};
            mem[PAL_W + (i >> 3)][32*(i & 7) +: 32] = pal[i];
        end
        key_pix <= pal[7];
        repeat (4) @(negedge clk);
        rst = 1'b0;
        repeat (4) @(negedge clk);

        // one row: the case that already works, as a control
        run8(3'd3, 8192, 64, 16, 16, 8, 1, "1 row");
        // two rows, no padding: the row transition
        run8(3'd3, 8192, 64, 16, 16, 8, 2, "2 rows");
        // two rows, destination offset differing from the source lane
        run8(3'd3, 8193, 64, 16, 16, 8, 2, "2 rows, dst+1");
        run8(3'd3, 8192, 68, 16, 16, 8, 2, "2 rows, src+4");
        // wider than a word, and a stride with padding
        run8(3'd3, 8192, 64, 20, 24, 16, 3, "3 rows padded");
        run8(3'd4, 8192, 64, 20, 24, 16, 3, "3 rows keyed");
        // rows that share source words: the stride is smaller than the row is
        // long, so consecutive rows overlap in the source
        run8(3'd3, 8192, 64, 72, 37, 32, 4, "overlap, dst+0");
        run8(3'd3, 8195, 79, 72, 37, 32, 4, "overlap, dst+3 src 79");
        run8(3'd4, 8195, 79, 72, 37, 32, 4, "overlap keyed");
        // The key and the entry that shares its colour, side by side.  Alpha
        // keying drops the first and writes the second; keying on the colour
        // drops both, so this case fails on a colour compare.
        for (i = 0; i < 16; i = i + 1)
            bput(200 + i, (i == 7) ? 8'd9 : 8'((i == 3) ? 7 : 9));
        run8(3'd4, 8192, 200, 8, 8, 16, 1, "key and its twin");
        run8(3'd3, 8195, 79, 72, 37, 32, 1, "1 row of it");
        run8(3'd3, 8195, 79, 72, 37, 32, 2, "2 rows of it");
        run8(3'd3, 8195, 79, 72, 37, 32, 3, "3 rows of it");
        run8(3'd3, 65543, 131, 320, 301, 300, 1, "wide 300x1");
        run8(3'd3, 65543, 131, 320, 301, 300, 2, "wide 300x2");
        run8(3'd4, 65543, 131, 320, 301, 300, 2, "wide 300x2 keyed");
        run8(3'd3, 65536, 64, 8, 8, 1, 1, "one pixel");
        run8(3'd3, 65537, 65, 8, 8, 7, 1, "one row odd");
        run8(3'd3, 65538, 66, 9, 9, 15, 2, "two rows odd");
        // widths around the word boundary, many rows
        run8(3'd3, 65543, 131, 320, 301, 293, 3, "293 wide");
        run8(3'd3, 65543, 131, 320, 301, 297, 3, "297 wide");
        run8(3'd3, 65543, 131, 320, 301, 301, 3, "301 wide");
        run8(3'd3, 65543, 131, 320, 301, 304, 3, "304 wide");
        // An 8-bit source above 256 MiB.  The address is a 30-bit byte
        // address, so bits 29 and 28 must reach the word address; a 28-bit
        // port truncates them and reads a different (aliased) word, which
        // the comparison shows.  0x10000000 is 2^28, the first byte the old
        // width could not carry.
        // Only the source is a byte address here: a destination is a pixel
        // address, so 0x0fc00000 pixels already reaches the top of the DDR3.
        run8(3'd3, 32'sh00020000, 32'sh10000040, 320, 301, 64, 2, "src above 256 MiB");
        run8(3'd3, 32'sh00020000, 32'sh20000040, 320, 301, 64, 2, "src above 512 MiB");
        // and the top: a source near 0x3fffffff, the last byte in the DDR3
        run8(3'd3, 32'sh00020000, 32'sh3ffffd00, 320, 301, 64, 2, "src near 1 GiB");

        if (fails == 0)
            $display("RESULT: PASS (%0d rectangles)", tests);
        else
            $display("RESULT: FAIL (%0d of %0d rectangles)", fails, tests);
        $finish;
    end
endmodule
