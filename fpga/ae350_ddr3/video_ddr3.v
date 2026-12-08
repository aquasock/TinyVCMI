// SPDX-License-Identifier: GPL-3.0-only
`default_nettype none

// 1280x720 at 60 Hz from a 32-bit frame buffer in the DDR3, in two halves
// that the top level places apart, as ahb_ddr3's are: vid_fetch on PCLK,
// beside ddr3_ctl, and vid_pix on the pixel clock, beside the HDMI pins.
//
// Each line is 160 DDR3 words of eight pixels, 0x00RRGGBB, pixel i of a word
// in its bits 32i+23 to 32i.  At the start of every line the pixel side asks
// for the next visible one -- line y + 1 during line y, line 0 during the
// last blank line -- by moving req_tog with the line's first word address in
// req_addr, and the fetcher reads those 160 words through ddr3_arb into an
// eight-word FIFO of flip-flops, written on PCLK and read on the pixel clock
// with Gray-coded pointers.  It reads no further ahead than the FIFO has room
// for, counting the reads in flight, so the FIFO never overflows and the CPU
// is never held off for more than eight words.  The pixel side moves each
// word into the line buffer two pixels a clock, so a line's fill takes about
// 640 pixel clocks after its first word arrives, of the 1650 it has.
//
// The line buffers are block RAM with both ports on the pixel clock, because
// block RAM written on one clock and read on another reads back wrong in
// this open flow on this chip (TinyNES core-log entry 14): two banks, even
// and odd pixels, each holding both lines, 24 bits wide.  A request is made
// only once the last one's 160 words have all arrived, so each request's
// words are exactly the next 160 the FIFO gives; a line whose pixels are not
// all in when it begins is counted in late and shown with what is there.
//
// The raster is CEA-861's 1280x720p60, 1650 by 750 clocks of 74.25 MHz,
// syncs positive.  BASE is taken at the first blank line, so a frame never
// mixes two buffers.  With enable low nothing is fetched and the picture is
// black.
//
// Simulation-only: MUT_PAIR writes each pixel pair swapped, MUT_ROW8 asks
// for source line y / 8 in the 8-bit mode and MUT_ROW2 for line y / 4 in its
// 2x scale; the video bench (tb_video.v) must fail all three.
//
// The 8-bit indexed mode (mode8, with BASE taken at the first blank line)
// shows a 320x180 frame of bytes, line y at BASE + 320 y, each byte an index
// into a 256-entry palette of 0xRRGGBB, scaled four times in each direction:
// visible line y asks for source line y / 4, ten words, and each byte is
// written into the line buffer as two pixel pairs of its palette colour.
// With scale2 as well the frame is 640x360 bytes, line y at BASE + 640 y,
// scaled twice: twenty words, each byte one pixel pair.  Horizontal scaling
// is the writer's, so the line buffers still hold a whole 1280-pixel line
// and the display reads them exactly as the 32-bit mode does; the fetching
// side reads a quarter of the bytes at 4x and half at 2x, and a line is
// fetched once per group of four (or two) visible lines, so the video's
// share of the DDR3 falls with it.  The palette is block RAM on the pixel
// clock, written through pal_tog and pal_data ({index, 0xRRGGBB}) as BASE
// is, and read two clocks behind the line-buffer writer.

// ---- PCLK: the fetcher and the FIFO's write side ----------------------------
module vid_fetch #(
    parameter integer WORDS = 160
) (
    input  wire           pclk,
    input  wire           rst,              // ctrl_glue's x_rst
    input  wire           req_tog,          // pix_clk
    input  wire [24:0]    req_addr,         // still from req_tog's move
    input  wire [7:0]     req_len,          // its words: 160, or 20 or 10 in the 8-bit mode
    output reg            v_valid = 1'b0,
    input  wire           v_ready,
    output reg  [24:0]    v_addr = 25'd0,
    input  wire           v_rvalid,
    input  wire [255:0]   v_rdata,
    output reg  [2047:0]  f_mem = 2048'd0,  // the FIFO's eight words
    output reg  [3:0]     f_wg = 4'd0,      // its write pointer, Gray
    input  wire [3:0]     f_rg              // its read pointer, Gray, pix_clk
);
    function [3:0] g2b(input [3:0] g);
        g2b = {g[3], g[3] ^ g[2], g[3] ^ g[2] ^ g[1], g[3] ^ g[2] ^ g[1] ^ g[0]};
    endfunction
    function [3:0] b2g(input [3:0] b);
        b2g = b ^ {1'b0, b[3:1]};
    endfunction

    reg [2:0] r_s = 3'd0;                   // req_tog through two flops, and the last
    reg [3:0] rg_s1 = 4'd0, rg_s2 = 4'd0;   // the read pointer, synchronised
    // The binary form of the same pointer, registered.  Converting Gray and
    // subtracting in one clock put three XORs and a carry chain between the
    // synchroniser and `v_valid`, which was the worst pclk path on six of ten
    // seeds; a pointer a clock staler only makes the FIFO look fuller, so it
    // asks for no more reads than before.
    reg [3:0] rg_b = 4'd0;
    wire [3:0] rg_bin = g2b(rg_s2);         // simulation's fresh conversion
    reg [3:0] f_w = 4'd0;                   // the write pointer, binary
    reg [7:0] left = 8'd0;                  // words of this request not yet asked for
    reg [3:0] flight = 4'd0;                // asked for, not yet in the FIFO
    wire [3:0] occ = f_w - rg_b;            // in the FIFO, as far as PCLK can tell
    wire       take = v_valid && v_ready;
    wire [7:0] left_n = left - take;
    // In flight plus in the FIFO after this edge: a read taken adds one, a
    // word arriving moves one from flight to the FIFO.  `take` is a register's
    // value, so it selects between two precomputed results instead of entering
    // two carry chains -- the same function, one LUT next to v_valid.
    wire [4:0] used0 = flight + occ;
    wire       room_ok = take ? (used0 < 5'd7) : (used0 < 5'd8);
    wire       left_nz = take ? (left != 8'd1) : (left != 8'd0);

    always @(posedge pclk) begin
        r_s <= {r_s[1:0], req_tog};
        rg_s1 <= f_rg;
        rg_s2 <= rg_s1;
        rg_b  <= rg_bin;
        if (take)
            v_addr <= v_addr + 1'b1;
        left <= left_n;
        flight <= flight + take - v_rvalid;
        if (r_s[2] ^ r_s[1]) begin          // a new line: nothing of the last is left
            v_addr <= req_addr;
            left <= req_len;
        end
        v_valid <= (r_s[2] ^ r_s[1]) || (left_nz && room_ok);
        if (v_rvalid) begin
            f_mem[256*f_w[2:0] +: 256] <= v_rdata;
            f_w <= f_w + 1'b1;
            f_wg <= b2g(f_w + 1'b1);
        end
        if (rst) begin
            r_s <= {3{req_tog}};
            v_valid <= 1'b0;
            left <= 8'd0;
            flight <= 4'd0;
            rg_b <= 4'd0;
        end
    end

`ifndef SYNTHESIS
    always @(posedge pclk)
        if (!rst && (r_s[2] ^ r_s[1]) && (left != 8'd0 || flight != 4'd0))
            $fatal(1, "vid_fetch: a line was asked for before the last had arrived");
    always @(posedge pclk)
        // The registered pointer lags, so the live count can be one low; the
        // check uses the fresh conversion to stay exact.
        if (!rst && v_rvalid && (f_w - rg_bin) == 4'd8)
            $fatal(1, "vid_fetch: a word arrived to a full FIFO");
`endif
endmodule

// ---- a falling-edge register for the RAMs' inputs ---------------------------
// Instantiated DFFN, not always @(negedge): TOOL-051 records synth_gowin
// folding enable or reset into such a register and building a rising-edge
// DFFRE behind a LUT1 inverting the clock on fabric routing, which is the
// opposite of what this is for.  fpga/ae350_ddr3/top.v's bnd_ff is the same
// rule for one bit, and tools/ddr3_boundary_check.py refuses a LUT on a clock.
`ifdef MUT_POSLAUNCH
// the mutant: the old launch, straight from the rising-edge registers, which
// the video bench must fail under VID_RAM_SKEW (TinyExult VIDEO-007)
module vid_negff #(parameter integer W = 1) (
    input  wire         clk,
    input  wire [W-1:0] d,
    output wire [W-1:0] q
);
    assign q = d;
endmodule
`else
module vid_negff #(parameter integer W = 1) (
    input  wire         clk,
    input  wire [W-1:0] d,
    output wire [W-1:0] q
);
`ifdef YOSYS
    genvar i;
    generate for (i = 0; i < W; i = i + 1) begin : b
        DFFN ff (.CLK(clk), .D(d[i]), .Q(q[i]));
    end endgenerate
`else
    reg [W-1:0] r = {W{1'b0}};
    always @(negedge clk) r <= d;
    assign q = r;
`endif
endmodule
`endif

// ---- the pixel clock: raster, line buffers, the FIFO's read side ------------
module vid_pix #(
    parameter integer WORDS = 160,
    // how far this unit's raster leads the transmitter's cx/cy (see the
    // cx_in/cy_in comment); the bench pins it to 0 to drive its own
    parameter integer LEAD = 2
) (
    input  wire           pix_clk,
    input  wire           pix_rst,
    // The transmitter's raster (hdl-util's hdmi.sv).  It presents cx/cy for
    // the pixel whose colour it samples next clock, so this unit's own raster
    // runs LEAD pixels ahead of it: one for this register and one for the
    // pairing of the colour with the mode computed from the transmitter's cx
    // (TinyNES's video.sv takes the same lead for the same reason).  With the
    // DVI-only dvi_tx.v there was no transmitter raster to follow and this
    // unit counted its own (core-log entry 21).
    input  wire [10:0]    cx_in,
    input  wire [9:0]     cy_in,
    // the bus side's registers (exts_video), on bus_clk
    input  wire           enable,
    input  wire           mode8,            // bus_clk: the 8-bit indexed mode
    input  wire           scale2,           // bus_clk: with mode8, 640x360 at 2x
    input  wire [31:0]    pal_data,         // bus_clk: {index, 0xRRGGBB}, still from pal_tog's move
    input  wire           pal_tog,
    output reg            pal_ack = 1'b0,
    input  wire [24:0]    base_line,
    input  wire           base_tog,
    output reg            base_ack = 1'b0,
    output reg            vbl_tog = 1'b0,
    output reg            in_vbl = 1'b0,
    output reg  [15:0]    late = 16'd0,
    // the fetcher
    output reg            req_tog = 1'b0,
    output reg  [24:0]    req_addr = 25'd0,
    output reg  [7:0]     req_len = 8'd0,
    input  wire [2047:0]  f_mem,            // PCLK; a word is still once f_wg says it is in
    input  wire [3:0]     f_wg,             // PCLK
    output reg  [3:0]     f_rg = 4'd0,
    // to dvi_tx
    output reg  [23:0]    rgb = 24'd0,
    output reg            de = 1'b0,
    output reg            hs = 1'b0,
    output reg            vs = 1'b0
);
    localparam [7:0] WORDS8 = WORDS[7:0];       // a 32-bit line's words, as req_len carries them
    localparam integer H_ACTIVE = 1280, H_TOTAL = 1650, HS_START = 1390, HS_END = 1430;
    localparam [10:0]  LEAD_WRAP = H_TOTAL - LEAD;
    localparam integer V_ACTIVE = 720,  V_TOTAL = 750,  VS_START = 725,  VS_END = 730;

    function [3:0] b2g(input [3:0] b);
        b2g = b ^ {1'b0, b[3:1]};
    endfunction

    // ---- the registers, synchronised ----
    reg [1:0]  en_s = 2'b00;
    reg [1:0]  m8_s = 2'b00;
    reg        m8_cur = 1'b0;               // this frame's mode
    reg [1:0]  m2_s = 2'b00;
    reg        m2_cur = 1'b0;               // and its 8-bit scale: 2x, not 4x
    reg [2:0]  bt_s = 3'd0;
    reg [2:0]  pt_s = 3'd0;
    reg [24:0] base_pend = 25'h1f80000, base_cur = 25'h1f80000;   // BASE's reset value
    reg        pend = 1'b0;

    // ---- the raster ----
    reg [10:0] cx = 11'd0;
    reg [9:0]  cy = 10'd0;
    wire       line_start = (cx == 11'd0);

    // ---- the fill ----
    reg [3:0]  wg_s1 = 4'd0, wg_s2 = 4'd0;
    reg [3:0]  f_r = 4'd0;                  // the read pointer, binary
    wire       f_any = (b2g(f_r) != wg_s2);
    reg        filling = 1'b0;
    reg [1:0]  done = 2'b00;                // line buffer b holds a whole line
    reg        wbuf = 1'b0;
    reg [9:0]  wptr = 10'd0;                // pixel pair being written
    reg [255:0] wd = 256'd0;                // the word being written
    reg [5:0]  wsub = 6'd0;                 // its pixel pair, or its byte at 4x
    reg        wv = 1'b0;                   // wd holds pairs not yet written
    reg [7:0]  words_in = 8'd0;             // of this request
    reg        f_m8 = 1'b0;                 // this request is a line of the 8-bit mode
    reg        f_m2 = 1'b0;                 // at 2x, a byte to a pair
    reg [7:0]  f_len = 8'd0;                // and its words
    // The writer runs two stages behind wv: stage 1 takes the pair, or in the
    // 8-bit mode the byte, and stage 2 has the byte's palette colour, which
    // is read from pal_mem below.  A 32-bit pair goes straight through both
    // stages unchanged, so the 32-bit mode's timing moves by two clocks and
    // nothing else, which is why every line-buffer write follows ram_in.
    reg        s1_v = 1'b0, s2_v = 1'b0, s1_m8 = 1'b0, s2_m8 = 1'b0;
    reg        s1_buf = 1'b0, s2_buf = 1'b0;
    reg [9:0]  s1_ptr = 10'd0, s2_ptr = 10'd0;
    reg [23:0] s1_e = 24'd0, s1_o = 24'd0, s2_e = 24'd0, s2_o = 24'd0;
    reg [7:0]  s1_idx = 8'd0;
    // the palette: written from pal_data, read by the writer, both on the
    // pixel clock.  no_rw_check for the reason the line buffers carry it: a
    // read of the entry being written may see either, and without it Yosys
    // delays every write a clock through rising-edge registers at the RAM's
    // pins, after ram_in, which brings the hold race back (VIDEO-005).
    (* no_rw_check *)
    reg [23:0] pal_mem [0:255];
    reg [23:0] pal_q = 24'd0;
    reg        pal_we = 1'b0;
    reg [7:0]  pal_wa = 8'd0;
    reg [23:0] pal_wd = 24'd0;

    // the line buffers: pixel pair p of buffer b at {b, p}, even and odd
    // no_rw_check: without it Yosys emulates read-first by delaying every
    // write a clock through rising-edge registers at the RAM's pins, after
    // the ones this unit builds, and those were the registers that raced the
    // pixel clock's skew (VIDEO-007).  With it the RAMs take the launch below
    // and nothing else.
    (* no_rw_check *)
    reg [23:0] even_mem [0:2047];
    (* no_rw_check *)
    reg [23:0] odd_mem  [0:2047];
    reg [23:0] even_q = 24'd0, odd_q = 24'd0;
    // at 2x a word's 32 bytes are 32 pixel pairs; at 4x its 16 even bytes are
    // two pairs each, so a word is four pairs wide and 64 sub-steps
    wire       pair_last = f_m2 ? (wsub[4:0] == 5'd31) :
                           f_m8 ? (wsub == 6'd63) : (wsub[1:0] == 2'd3);
    wire       pop = filling && f_any && (!wv || pair_last);

    // Every input of the two line buffers -- write enable, address and data,
    // and read address -- reaches them through a falling-edge register
    // (vid_negff).  pix_clk is on general routing, because hdmi_pll's outputs
    // reach no global clock (TOOL-075), so it arrives at the RAMs after the
    // flip-flops that feed them; launched on the same rising edge an input
    // could change before the RAM had taken its old value, a hold race that
    // writes a pixel pair to the wrong column -- the vertical lines seen on
    // the board on 2026-12-01 -- varying by seed (VIDEO-004, VIDEO-007).
    // Launched on the falling edge each input holds for half a period after
    // the rising edge the RAM takes it on, and the RAM sees on edge N + 1
    // what was computed on edge N, which is what the registers that sample
    // beside it see too, so the unit's picture is unchanged clock for clock.
    wire        ram_clk;
`ifdef VID_RAM_SKEW
    // the bench clocks the RAMs 1 ns after pix_clk, as the board's routing does
    assign #1 ram_clk = pix_clk;
`else
    assign ram_clk = pix_clk;
`endif
    wire        lb_we;
    wire [10:0] lb_wa, lb_ra;
    wire [23:0] lb_wde, lb_wdo;
    wire        pm_we;
    wire [7:0]  pm_wa, pm_ra;
    wire [23:0] pm_wd;
`ifdef MUT_PAIR
    wire [23:0] wde_now = s1_o;                 // the pair swapped
    wire [23:0] wdo_now = s1_e;
`else
    wire [23:0] wde_now = s1_e;
    wire [23:0] wdo_now = s1_o;
`endif
    vid_negff #(.W(1 + 1 + 10 + 24 + 24 + 11 + 1 + 8 + 24 + 8)) ram_in (
        .clk(pix_clk),
        .d({s2_v, s2_buf, s2_ptr, s2_m8 ? pal_q : s2_e, s2_m8 ? pal_q : s2_o,
            cy[0], cx[10:1], pal_we, pal_wa, pal_wd, s1_idx}),
        .q({lb_we, lb_wa, lb_wde, lb_wdo, lb_ra, pm_we, pm_wa, pm_wd, pm_ra}));

    // the visible line's next visible and its buffer
    wire       want = (cy == V_TOTAL - 1) || (cy < V_ACTIVE - 1);
    wire [9:0] ny = (cy == V_TOTAL - 1) ? 10'd0 : cy + 1'b1;
    // the 8-bit mode's source line: the same frame stretched four times (or
    // twice, at 2x) vertically, so a group of lines shares one fetched line
`ifdef MUT_ROW8
    wire [7:0] sy = {1'b0, ny[9:3]};            // the mutant: source line y / 8
`else
    wire [7:0] sy = ny[9:2];                    // the 8-bit mode's source line
`endif
`ifdef MUT_ROW2
    wire [8:0] sy2 = {1'b0, ny[9:2]};           // the mutant: source line y / 4
`else
    wire [8:0] sy2 = ny[9:1];                   // the 2x scale's source line
`endif

    // display pipeline: stage 1 has the buffers' outputs, stage 2 the pixel
    reg        de1 = 1'b0, hs1 = 1'b0, vs1 = 1'b0, odd1 = 1'b0, on1 = 1'b0;

    always @(posedge pix_clk) begin
        en_s <= {en_s[0], enable};
        m8_s <= {m8_s[0], mode8};
        m2_s <= {m2_s[0], scale2};
        bt_s <= {bt_s[1:0], base_tog};
        pt_s <= {pt_s[1:0], pal_tog};
        // a palette entry: pal_data has been still since pal_tog moved
        pal_we <= 1'b0;
        if (pt_s[2] ^ pt_s[1]) begin
            pal_we <= 1'b1;
            pal_wa <= pal_data[31:24];
            pal_wd <= pal_data[23:0];
            pal_ack <= pt_s[1];
        end
        if (bt_s[2] ^ bt_s[1]) begin
            base_pend <= base_line;
            pend <= 1'b1;
        end

        // raster: the transmitter's position, led by LEAD and wrapping into
        // the next line and frame as its counters do
        if (cx_in >= LEAD_WRAP) begin
            cx <= cx_in - LEAD_WRAP;
            cy <= (cy_in == V_TOTAL - 1) ? 10'd0 : cy_in + 1'b1;
        end else begin
            cx <= cx_in + LEAD;
            cy <= cy_in;
        end

        if (line_start && cy == V_ACTIVE) begin     // the first blank line
            vbl_tog <= ~vbl_tog;
            in_vbl <= 1'b1;
            m8_cur <= m8_s[1];
            m2_cur <= m2_s[1];
            if (pend || (bt_s[2] ^ bt_s[1])) begin
                base_cur <= (bt_s[2] ^ bt_s[1]) ? base_line : base_pend;
                pend <= 1'b0;
                base_ack <= bt_s[1];
            end
        end
        if (line_start && cy == 10'd0)
            in_vbl <= 1'b0;
        if (line_start && cy < V_ACTIVE && en_s[1] && !done[cy[0]])
            late <= late + 1'b1;

        // a fill is asked for at the start of a line, once the last is in.
        // In the 8-bit mode a line of source bytes is ten words (320 wide, at
        // 4x) or twenty (640 wide, at 2x), and a group of visible lines
        // shares it, so the fetcher is asked once per group.
        if (line_start && want && en_s[1] && !filling) begin
            if (m8_cur && m2_cur) begin
                req_addr <= base_cur + {sy2, 4'd0} + {sy2, 2'd0};  // + 20 sy2
                req_len <= 8'd20;
            end else if (m8_cur) begin
                req_addr <= base_cur + {sy, 3'd0} + {sy, 1'b0};    // + 10 sy
                req_len <= 8'd10;
            end else begin
                req_addr <= base_cur + {ny, 7'd0} + {ny, 5'd0};    // + 160 ny
                req_len <= WORDS8;
            end
            f_m8 <= m8_cur;
            f_m2 <= m8_cur && m2_cur;
            f_len <= !m8_cur ? WORDS8 : m2_cur ? 8'd20 : 8'd10;
            req_tog <= ~req_tog;
            filling <= 1'b1;
            wbuf <= ny[0];
            done[ny[0]] <= 1'b0;
            wptr <= 10'd0;
            words_in <= 8'd0;
        end

        // the FIFO's words into the line buffer; the buffer's own write is
        // the pix_clk block below, from ram_in
        wg_s1 <= f_wg;
        wg_s2 <= wg_s1;
        // stage 1: the pair, or the byte whose colour the pair will be
        s1_v <= wv;
        s1_buf <= wbuf;
        s1_ptr <= wptr;
        s1_m8 <= f_m8;
        s1_idx <= f_m2 ? wd[8*wsub[4:0] +: 8] : wd[8*wsub[5:1] +: 8];
`ifdef MUT_PAIR
        s1_e <= wd[64*wsub[1:0] + 32 +: 24];    // the pair swapped
        s1_o <= wd[64*wsub[1:0] +: 24];
`else
        s1_e <= wd[64*wsub[1:0] +: 24];
        s1_o <= wd[64*wsub[1:0] + 32 +: 24];
`endif
        // stage 2: the palette's colour has been read (below); then the write
        s2_v <= s1_v;
        s2_buf <= s1_buf;
        s2_ptr <= s1_ptr;
        s2_m8 <= s1_m8;
        s2_e <= s1_e;
        s2_o <= s1_o;
        if (wv) begin
            wptr <= wptr + 1'b1;
            wsub <= wsub + 1'b1;
            if (pair_last) begin
                wv <= 1'b0;
                // done two clocks before the last pair is written: no buffer
                // is read before the line after it begins
                if (words_in == f_len) begin
                    filling <= 1'b0;
                    done[wbuf] <= 1'b1;
                end
            end
        end
        if (pop) begin
            wd <= f_mem[256*f_r[2:0] +: 256];
            wv <= 1'b1;
            wsub <= 6'd0;
            words_in <= words_in + 1'b1;
            f_r <= f_r + 1'b1;
            f_rg <= b2g(f_r + 1'b1);
        end

        // display: the buffers' outputs are in even_q/odd_q from the RAM
        // block below; choose the half
        de1 <= (cx < H_ACTIVE) && (cy < V_ACTIVE);
        hs1 <= (cx >= HS_START) && (cx < HS_END);
        vs1 <= (cy >= VS_START) && (cy < VS_END);
        odd1 <= cx[0];
        on1 <= en_s[1];
        rgb <= (de1 && on1) ? (odd1 ? odd_q : even_q) : 24'd0;
        de <= de1;
        hs <= hs1;
        vs <= vs1;

        if (pix_rst) begin
            cx <= 11'd0;
            cy <= 10'd0;
            filling <= 1'b0;
            done <= 2'b00;
            wv <= 1'b0;
            pend <= 1'b0;
            f_r <= 4'd0;
            f_rg <= 4'd0;
            late <= 16'd0;
        end
    end

    // The line buffers, one write port and one registered read, both on the
    // pixel clock (tools/ae350_clock_check.py refuses one on two clocks), and
    // every input through ram_in from the falling edge.  Yosys infers a
    // single BRAM per memory from this shape, which is what the seed's BSRAM
    // count already shows; no_rw_check above keeps it to exactly this.  The
    // palette is the third memory, read one clock behind stage 1's index so
    // its colour is in pal_q when stage 2 writes it.
    always @(posedge ram_clk) begin
        if (lb_we) begin
            even_mem[lb_wa] <= lb_wde;
            odd_mem[lb_wa]  <= lb_wdo;
        end
        even_q <= even_mem[lb_ra];
        odd_q  <= odd_mem[lb_ra];
        if (pm_we)
            pal_mem[pm_wa] <= pm_wd;
        pal_q <= pal_mem[pm_ra];
    end
endmodule

`default_nettype wire
