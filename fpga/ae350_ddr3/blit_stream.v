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
//     and the destination at the same pixel within their 256-bit words on
//     every row take the direct path below, word for word; a page-to-page
//     copy always does.  Any other COPY or COLORKEY is realigned (R32, core-log
//     entry 48): the read side anchors each source row at the destination's
//     lane, and the write side takes each destination word as eight pixels
//     from a window of two source words, the 8-bit path's machinery with a
//     group of eight whole pixels.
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
// On the direct path the k-th word read is the k-th word written: both sides
// walk the same rows with the same number of words in each, which is what the
// equal alignment guarantees, so no address needs storing beside a returned
// word.  The 8-bit and R32 paths read a row's source words in order and
// consume them through the window, so the same holds row by row.
//
// Nothing that loads a wide register waits on the arbiter's grant beyond the
// load enable itself.  The offer used to be chosen with `!wtake`/`!rtake`,
// both the grant combinationally, which put ddr3_arb's v_slot, x_blt and
// b_valid_q in front of d_addr's multiplexer: on all twelve seeds of entry
// 47's sweep that loop, about 12 ns, was among the worst pclk paths.  The
// offer is only ever chosen while the port is free, so a pending request of a
// kind (d_valid and d_we) stands for "that kind is being taken now".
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
    // A 30-bit address: a pixel address (byte >> 2) for the 32-bit ops, whose
    // two top bits are always zero, and a byte address for ops 3 and 4, which
    // need all 30 because an 8-bit source can sit anywhere in the 1 GiB.
    input  wire [AW+4:0] dst_px,
    input  wire [AW+4:0] src_px,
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

    // The palette an 8-bit source (ops 3 and 4) needs, named by its first
    // 256-bit word in the DDR3: 256 entries of 32-bit ARGB, 1 KiB, entry i at
    // byte lane i%8 of word i/8.  The engine reads the table itself before
    // the first row, so no bus-domain value crosses into this clock and a
    // palette change costs no register writes.  pal_reload forces the read
    // when the same address holds a different table, which SDL signals with
    // its palette version.
    input  wire [AW-1:0] pal_px = {AW{1'b0}},
    input  wire          pal_reload = 1'b0,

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
    // The same, one bit a pixel, and back.
    function [7:0] keybits(input [255:0] w, input [31:0] key);
        reg [31:0] m;
        integer i;
        begin
            m = keymask(w, key);
            for (i = 0; i < 8; i = i + 1)
                keybits[i] = m[4*i];
        end
    endfunction
    function [31:0] kexp(input [7:0] b);
        integer i;
        begin
            for (i = 0; i < 8; i = i + 1)
                kexp[4*i +: 4] = {4{b[i]}};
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

    // ---- the palette -----------------------------------------------------
    // One 256-bit write covers eight destination pixels, so eight entries are
    // wanted in the same clock, and a block RAM offers one read port: the
    // table is kept eight times over and lane i reads copy i.  Every copy
    // holds all 256 entries, so any lane can name any entry.  A load writes
    // all eight together, one entry a clock, 256 clocks for the table; that
    // is why they stay identical.
    reg        pw_en = 1'b0;
    reg [7:0]  pw_ad = 8'd0;
    reg [31:0] pw_dt = 32'd0;
    wire [63:0] pal_rad;                  // one index a lane
    wire [255:0] pal_rgb;                 // their colours

    genvar pi;
    generate
        for (pi = 0; pi < 8; pi = pi + 1) begin : pal
            reg [31:0] mem [0:255];
            reg [31:0] q = 32'd0;
            // One clocked read port and one write port: a simple dual-port
            // block RAM, one block a copy.  The read is registered because a
            // block RAM's is, which is why the expansion is a pipeline.
            always @(posedge clk) begin
                if (pw_en)
                    mem[pw_ad] <= pw_dt;
                q <= mem[pal_rad[8*pi +: 8]];
            end
            assign pal_rgb[32*pi +: 32] = q;
        end
    endgenerate

    // Eight lanes' masks for a keyed 8-bit run: an entry with alpha 0 leaves
    // its lane alone.  SDL's 1-to-4 key blit compares the source *index* with
    // the key, and Heroes 3 palettes repeat colours, so keying on the looked-up
    // colour would also drop entries that merely share it; the driver sets the
    // key entry's alpha to 0 instead, which is both correct and eight bits
    // wide rather than twenty-four.
    function [31:0] alphamask(input [255:0] w);
        integer i;
        begin
            for (i = 0; i < 8; i = i + 1)
                alphamask[4*i +: 4] = (w[32*i + 24 +: 8] == 8'd0) ? 4'hf : 4'h0;
        end
    endfunction

    // ---- loading the palette from the DDR3 -------------------------------
    // Before its first row an 8-bit blit reads the table's 32 words through
    // the same port and writes them in, unless the last table it loaded is
    // the same address and no reload was asked for.  pl_left counts the words
    // still to read, pl_idx the entries still to write.
    reg          pl_run = 1'b0, pl_have = 1'b0;
    reg          pl_wait = 1'b0, pl_wr = 1'b0;
    reg [5:0]    pl_left = 6'd0;
    reg [AW-1:0] pl_px = {AW{1'b0}}, pl_cur = {AW{1'b0}}, pl_base = {AW{1'b0}};
    reg [255:0]  pl_word = 256'd0;
    reg [7:0]    pl_idx = 8'd0;
    wire [8:0]   pl_entry = {1'b0, pl_idx[2:0], 5'b0};

    // ---- the request toggle, into pclk -----------------------------------
    (* async_reg = "true" *) reg [1:0] req_s = 2'b00;
    always @(posedge clk) req_s <= {req_s[0], req_tog};
    wire go = !busy && (req_s[1] != ack_tog);

    // Whether this blit must read the palette first.
    wire pal_need = ((op == 3'd3) || (op == 3'd4)) &&
                    (pal_reload || !pl_have || (pal_px != pl_cur));
    // Whether a 32-bit blit needs realigning: its two sides at different
    // pixels of their words, or, over more than one row, strides whose lanes
    // differ so that the rows drift apart.
`ifdef MUT_NOALIGN
    wire al_go = 1'b0;    // the mutant: misaligned blits go the direct path
`else
    wire al_go = ((op == 3'd0) || (op == 3'd2)) &&
                 ((dst_px[2:0] != src_px[2:0]) ||
                  (height != 16'd1 && dst_stride[2:0] != src_stride[2:0]));
`endif

    // ---- the descriptor, latched at the start ----------------------------
    reg          fill_q = 1'b0, key_q = 1'b0;
    // An 8-bit source (op 3 opaque, op 4 keyed): the write side expands each
    // group of eight source bytes into one word of eight ARGB pixels through
    // the palette, so the destination cursor, the edge masks and the key
    // logic are the ones the 32-bit ops already use.  b8_cur holds the source
    // word being consumed and hd the one after it, which is all the window an
    // eight-byte group can ever need: the group starts at b8_off within
    // b8_cur, b8_off is below 32, so the eight bytes end at most at 38.
    reg          bpp8_q = 1'b0;
    // R32: a 32-bit COPY or COLORKEY whose source and destination differ in
    // lane or in their strides' lanes.  It uses the 8-bit path's window --
    // hd, b8_pre, b8_spill_last and b8_cur_v, with al_cur in b8_cur's place
    // -- with a group of eight whole pixels: each destination word is the
    // window shifted by al_r pixels,
    // which is the row's anchored source base's lane and is fixed for the
    // row, and the window slides one word for every write.
    reg          al_q = 1'b0;
    reg [2:0]    al_r = 3'd0;
    // Four copies of al_r, each steering a quarter of the shifter: one copy's
    // three bits fanned out to all 256 multiplexers took 4.4 ns of route on
    // the third R32 sweep.  keep stops synthesis merging them back.
    (* keep *) reg [2:0] al_r0 = 3'd0, al_r1 = 3'd0, al_r2 = 3'd0, al_r3 = 3'd0;
    reg [255:0]  b8_cur = 256'd0;
    reg          b8_cur_v = 1'b0;
    reg          b8_pre = 1'b0;           // a row's first word is still hd
    reg [5:0]    b8_off = 6'd0;           // byte offset of the next group
    // Whether the row's LAST group spills usefully past its own source word.
    // The answer depends only on the row's geometry, so it is worked out once
    // when the row starts and held in a flop.  Tracking it as a running byte
    // offset instead cost a 17-bit incrementer in the write path, whose carry
    // chain became the design's critical path (12.84 ns) and held pclk to
    // 78 MHz against a 100 MHz requirement.
    reg          b8_spill_last = 1'b0;
    reg [15:0]   wm1 = 16'd0;             // width - 1
    reg [SW-1:0] sstr = {SW{1'b0}}, dstr = {SW{1'b0}};
    reg [31:0]   fpix = 32'd0, kpix = 32'd0;

    // ---- the read side: the next word to read ----------------------------
    reg          r_setup = 1'b0, r_run = 1'b0, r_lastrow = 1'b0, r_at_last = 1'b0;
    // A row starts with two clocks: r_prep registers the row's first word and
    // its word count from r_px, and r_setup loads the cursor from those.  In
    // one clock the count's adders ran into r_left and the r_at_last compare,
    // which the first R32 sweep (core-log entry 48) failed by 2.3 ns.
    reg          r_prep = 1'b0;
    reg [AW+4:0] r_px = {(AW+5){1'b0}};   // the current row's first pixel
    // An 8-bit source's row starts (dest_row & 7) bytes before the row's
    // source byte, so that destination word j lines up with source bytes 8j
    // onwards.  Both the source start and the destination start are tracked,
    // because a stride that is not a multiple of eight moves that correction
    // every row.
    reg [AW+4:0] r_sp = {(AW+5){1'b0}}, r_dp = {(AW+5){1'b0}};
    wire [AW+4:0] r_sp_next = r_sp + {{(AW+5-SW){1'b0}}, sstr};
    wire [AW+4:0] r_dp_next = r_dp + {{(AW+5-SW){1'b0}}, dstr};
    wire [AW+4:0] r_px_next8 = r_sp_next - {27'd0, r_dp_next[2:0]};
    // The anchored next row start, registered every clock: r_sp and r_dp
    // change only at go and at a row's end, and the next row's end is at
    // least four clocks later (prep, setup, a take and its rtake_q), so the
    // register always holds the value for the current r_sp and r_dp there.
    reg [AW+4:0] r_pxn8_q = {(AW+5){1'b0}};
    reg [15:0]   r_rows = 16'd0;
    reg [AW-1:0] r_addr = {AW{1'b0}};
    reg [13:0]   r_left = 14'd0;          // words after this one in the row
    // An 8-bit source packs 32 of them into a 256-bit word, a 32-bit source
    // 8, so the read cursor's word geometry depends on the op.
    // An 8-bit row needs source bytes src .. src + w - 1, which relative to
    // the anchored word base (base = src - d) end at o0 + d + w - 1, where
    // o0 = base & 31.  Reading only to the last GROUP's start is wrong: the
    // last group's eight bytes can spill into the following word and those
    // bytes are needed.  So the read runs to the end, and the pop side must
    // match it, which is what the spill term in b8_slide is for.
    wire [16:0]  b8_span   = {1'b0, (r_dp[2:0] + wm1)};   // d + w - 1
    wire [16:0]  r_end8    = {14'd0, r_px[4:0]} + b8_span;
    // A 32-bit source anchors the row the same way in pixels: base = src - d,
    // and the row needs source pixels up to base + (base & 7) + d + w - 1 from
    // the base's word.  R32 needs it; an aligned blit gets the same words from
    // it -- its base is word-aligned and its end d + w - 1, as from src -- and
    // its next row's base is src + sstr less d's lane, the same lane, so the
    // read side never asks which of the two a 32-bit blit is.  Asking put the
    // realignment's compares in front of r_px on the third R32 sweep.
    wire [16:0]  r_endal   = {14'd0, r_px[2:0]} + b8_span;
    wire [16:0]  r_end   = bpp8_q ? r_end8 : r_endal;
    wire [AW-1:0] r_addr0 = bpp8_q ? r_px[AW+4:5] : r_px[AW+2:3];
    wire [13:0]   r_left0 = bpp8_q ? r_end[16:5]  : r_end[16:3];
    reg  [AW-1:0] r_addr0_q = {AW{1'b0}};
    reg  [13:0]   r_left0_q = 14'd0;

    // ---- the write side: the next word to write --------------------------
    reg          w_setup = 1'b0, w_run = 1'b0, w_lastrow = 1'b0, w_at_last = 1'b0;
    reg          w_first = 1'b0;
    reg [AW+4:0] w_px = {(AW+5){1'b0}};
    reg [AW+4:0] w_src = {(AW+5){1'b0}};   // 8-bit source: this row's byte address
    reg [15:0]   w_rows = 16'd0;
    reg [AW-1:0] w_addr = {AW{1'b0}};
    reg [13:0]   w_left = 14'd0;
    reg [31:0]   m_first = 32'd0, m_last = 32'd0;
    wire [16:0]  w_end = {14'd0, w_px[2:0]} + {1'b0, wm1};

    // ---- the 8-bit row's geometry, worked out once per row --------------
    // (after the write side's declarations, which it reads: a use before
    // the declaration is not Verilog, and Icarus 14 refuses it)
    // o0 is the row's first source byte's offset within its source word, and
    // the row covers w_end[16:3] + 1 destination words, one group each.  The
    // last group starts 8 * w_end[16:3] bytes after o0 and spills usefully
    // when it crosses into the next word and the row's last needed byte
    // (o0 + w_px[2:0] + wm1) reaches that word.
    wire [5:0]   b8_o0    = (w_src - {27'd0, w_px[2:0]}) & 6'd31;
    // The row's last needed source byte, and the first byte of its last group.
    // Both are counted from the row's word base, and the row's last group
    // always holds that last byte, so the group spills usefully exactly when
    // the two fall in different source words -- a comparison of two word
    // indexes instead of a shift, an add and a 17-bit compare.
    wire [16:0]  b8_lb    = {11'd0, b8_o0} + {11'd0, w_px[2:0]} + {1'b0, wm1};
    wire [16:0]  b8_labs  = {11'd0, b8_o0} + {11'd0, w_end[16:3], 3'b000};
    wire         b8_lspill = (b8_lb[16:5] != b8_labs[16:5]);
    // R32: the row's anchored source base sits at pixel al_o0 of its word, and
    // the row reads one source word more than it writes exactly when its last
    // needed source pixel, al_o0 + d + w - 1 from the base's word, lies in a
    // later word than the row's last destination word, d + w - 1.
    wire [2:0]   al_o0    = w_src[2:0] - w_px[2:0];
    wire [16:0]  al_lb    = {14'd0, al_o0} + {14'd0, w_px[2:0]} + {1'b0, wm1};
    wire         al_lspill = (al_lb[16:3] != w_end[16:3]);

    // ---- the return FIFO: a RAM behind a head register --------------------
    localparam integer QA = $clog2(DEPTH);
    reg [255:0]  q_mem [0:DEPTH-1];
    reg [QA:0]   q_wp = {(QA+1){1'b0}}, q_rp = {(QA+1){1'b0}};
    wire         q_empty = (q_wp == q_rp);
    wire [QA:0]  q_cnt = q_wp - q_rp;
    reg [255:0]  hd = 256'd0;
    // The head's key compares, one bit a pixel, made as the word leaves the
    // queue so that no 24-bit compare stands between a register and a mask:
    // the direct path's d_wmask and R32's s2_mask both read them registered.
    reg [7:0]    hd_k = 8'd0;
    reg          hd_v = 1'b0;

    // ---- the handshake ---------------------------------------------------
    wire taken    = d_valid && d_ready;
    wire wtake    = taken && d_we;
    wire rtake    = taken && !d_we;
    wire free_now = !d_valid || d_ready;
    reg  wtake_q = 1'b0, rtake_q = 1'b0;
    // a write taken empties the head: the copy's word is in the request now.
    // An 8-bit source slides one source word per four destination words, so
    // the pop happens on the slide rather than on every write; on the row's
    // last write it happens only when the group's spill bytes are inside the
    // row, since only then is the following word actually needed.
    wire        b8_spill_used = w_at_last && b8_spill_last;
    // b8_off is below 32 and steps by eight, so "this group ends past its
    // word" is just "b8_off is at least 24", which is two bits ANDed.  Written
    // as `b8_off + 8 >= 32` it was an adder whose carry landed in pop_q and
    // then in the clock enable of all 256 hd flops, the worst pclk path on
    // three seeds.
    wire b8_end_word = b8_off[4] & b8_off[3];
    wire b8_slide = bpp8_q && !fill_q &&
                    (b8_pre ? hd_v
                            : (wtake_q && ((!w_at_last && b8_end_word)
                                           || (w_at_last && b8_spill_used))));
    // R32 slides one source word for every write, except that the row's last
    // write slides only when the row read one more word than it writes.  At a
    // row's start the first source word moves into al_cur, as for 8-bit.
    wire al_slide = al_q && (b8_pre ? hd_v
                                    : (wtake_q && (!w_at_last || b8_spill_last)));
    wire pop_q    = bpp8_q ? b8_slide : al_q ? al_slide : (wtake_q && !fill_q);

    // Words promised a FIFO slot: reads taken, in flight, queued or at the
    // head.  It moves on the registered takes, a clock late, which only
    // makes it larger than the truth for that clock; and a read is never
    // offered in the clock it is taken or the next, so the late count is the
    // one the next offer sees.
    reg [QA+1:0] pipe_q = {(QA+2){1'b0}};
    localparam [QA+1:0] DEPTH_W = DEPTH[QA+1:0];
    wire         room = (pipe_q < DEPTH_W);

    // The eight source bytes one destination word expands from.  They start
    // at b8_off within b8_cur, so they lie in one of four 16-byte pairs: word
    // b8_off/8 of b8_cur and the word after it, which is hd's first when the
    // group starts in the last word.  Because b8_off steps by eight and wraps
    // by -24, its low three bits never change within a row, so the pair is
    // chosen by two bits and the rest is a 3-bit rotate.
    //
    // Shifting the whole 512-bit window by six bits instead cost 70,659 MUX
    // cells on its own and was why pclk fell from 102 MHz to 74-85 MHz across
    // ten seeds, against a 100 MHz requirement.
    // b8_cur is 32 bytes, so the pair for block k is bytes 8k..8k+15, and
    // block 3's second half is hd's first eight bytes.
    wire [127:0] b8_pair0 = b8_cur[127:  0];
    wire [127:0] b8_pair1 = b8_cur[191: 64];
    wire [127:0] b8_pair2 = b8_cur[255:128];
    wire [127:0] b8_pair3 = {hd[63:0], b8_cur[255:192]};
    wire [127:0] b8_pair  = (b8_off[4:3] == 2'd0) ? b8_pair0 :
                            (b8_off[4:3] == 2'd1) ? b8_pair1 :
                            (b8_off[4:3] == 2'd2) ? b8_pair2 : b8_pair3;

    // The expansion runs in two stages, because in one clock it would be a
    // 32:1 byte selector, eight 256:1 palette lookups and eight alpha
    // compares: more than pclk's margin, and simulation cannot show it.
    // Stage 1 picks a group's eight indices and holds the row's bookkeeping
    // for it; the palette's own output registers are stage 2.
    // Stage 0 holds the group's 16-byte pair, chosen by b8_off's top bits,
    // and the 3-bit rotate is stage 1's.  In one clock the two were b8_off's
    // fan-out into a 4:1 pair select and an 8:1 byte rotate, the path into
    // p1_rad that failed pclk on all twelve seeds of entry 47's sweep.
    reg  [127:0] p0_pair = 128'd0;
    reg  [2:0]   p0_off = 3'd0;
    reg  [AW-1:0] p0_addr = {AW{1'b0}};
    reg  [31:0]  p0_mfirst = 32'd0, p0_mlast = 32'd0;
    reg          p0_first = 1'b0, p0_last = 1'b0, p0_v = 1'b0;
    wire [127:0] p0_sh = p0_pair >> {p0_off, 3'b000};
    reg  [63:0]  p1_rad = 64'd0;
    reg  [AW-1:0] p1_addr = {AW{1'b0}};
    reg  [31:0]  p1_mfirst = 32'd0, p1_mlast = 32'd0;
    reg          p1_first = 1'b0, p1_last = 1'b0;
    reg          p1_v = 1'b0, p2_v = 1'b0, s2_v = 1'b0;
    assign pal_rad = p1_rad;

    // Stage 2: the looked-up colours and the mask that goes with them, held in
    // registers beside the palette.  Measured on ten seeds, the unregistered
    // version put the palette's block-RAM output through the alpha compares
    // and the row masks into the arbiter's write-mask flop, 12.62 ns of which
    // 5.60 was routing from the scattered palette blocks to the arbiter.  A
    // register here ends that path at one LUT next to the palette.
    reg  [255:0] s2_data = 256'd0;
    reg  [31:0]  s2_mask = 32'd0;
    reg  [AW-1:0] s2_addr = {AW{1'b0}};

    // A lane is left alone when it is outside the row, or, for a keyed 8-bit
    // run, when its palette entry is transparent.
    wire [31:0]  p2_mask = (p1_first ? p1_mfirst : 32'd0)
                         | (p1_last  ? p1_mlast  : 32'd0)
                         | (key_q ? alphamask(pal_rgb) : 32'd0);

    // The 32-bit and fill word.  It must not name the palette: this word
    // feeds keymask, and with pal_rgb in it the block RAM drove the key
    // compares into the arbiter's write mask combinationally, which is the
    // path that held pclk at 90 MHz.  An 8-bit write takes s2_data instead.
    wire [255:0] w_data  = fill_q ? {8{fpix}} : hd;
    // The key compares read `hd`, not `w_data`.  A fill is never keyed --
    // fill_q is op 1 and key_q is ops 2 and 4 -- so the two give the same
    // answer, and taking w_data out of the compares removes the 256-bit fill
    // multiplexer from the front of them: 11.7 ns on seed 2, 7.9 of it
    // routing.
    wire [31:0]  w_mask  = (w_first   ? m_first : 32'd0)
                         | (w_at_last ? m_last  : 32'd0)
                         | (key_q ? kexp(hd_k) : 32'd0);
    // R32: eight pixels from the two-word window, starting at the row's lane.
    // The shifted word is registered in s2_data and the key compares read that
    // register at the offer, as the direct path's read hd, so no compare sits
    // behind the shifter.
    //
    // The key compares are made on each window word as it arrives -- one bit a
    // pixel, al_khd for the head and al_kcur, registered with b8_cur, for the
    // current word -- and shifted with the pixels, so the capture folds the
    // key into s2_mask and the offer takes s2_mask as it is.  Comparing the
    // shifted word at the offer put kpix, a 24-bit compare and a three-way
    // mask choice in front of d_wmask, 2.1 ns over on the first R32 sweep.
    // R32 has its own window word and its own write stage rather than the
    // 8-bit path's b8_cur and s2_data: shared, b8_cur's 256 enables carried
    // both paths' slide logic, the 8-bit offset compare included, and the
    // shifter's output was multiplexed into s2_data beside the palette RAMs'
    // outputs, where the placer put it 6 ns of route from al_r (fourth R32
    // sweep, core-log entry 48).
    reg  [255:0] al_cur  = 256'd0;
    reg  [255:0] al_data = 256'd0;
    reg  [31:0]  al_mask = 32'd0;
    wire [511:0] al_win  = {hd, al_cur};
    wire [255:0] al_sel;
    assign al_sel[  0 +: 32] = al_win[32*({1'b0, al_r0} + 4'd0) +: 32];
    assign al_sel[ 32 +: 32] = al_win[32*({1'b0, al_r0} + 4'd1) +: 32];
    assign al_sel[ 64 +: 32] = al_win[32*({1'b0, al_r1} + 4'd2) +: 32];
    assign al_sel[ 96 +: 32] = al_win[32*({1'b0, al_r1} + 4'd3) +: 32];
    assign al_sel[128 +: 32] = al_win[32*({1'b0, al_r2} + 4'd4) +: 32];
    assign al_sel[160 +: 32] = al_win[32*({1'b0, al_r2} + 4'd5) +: 32];
    assign al_sel[192 +: 32] = al_win[32*({1'b0, al_r3} + 4'd6) +: 32];
    assign al_sel[224 +: 32] = al_win[32*({1'b0, al_r3} + 4'd7) +: 32];
    reg  [7:0]   al_kcur = 8'd0;
    wire [15:0]  al_kwin = {hd_k, al_kcur};
    wire [7:0]   al_ksel = al_kwin[al_r +: 8];
    wire [31:0]  al_kmask = kexp(al_ksel);
`ifdef MUT_NOEDGE
    wire [31:0]  al_emask = 32'd0;
`else
    wire [31:0]  al_emask = (w_first ? m_first : 32'd0) | (w_at_last ? m_last : 32'd0);
`endif
    // Ready to write: a 32-bit op needs the head, an 8-bit one needs its
    // current source word and, when the group crosses into the next word, the
    // head as well -- except on the row's last write.  There the group may
    // still spill past the word, but the lanes those spilled bytes would
    // reach are masked out by the row's edge mask, so the head is not needed
    // and must not be waited for: the row's read count stops at the last byte
    // it actually needs, so a head that is not in flight would stall forever.
    // The head is needed when the group crosses into the next word, unless
    // this is the row's last write and none of the spilled bytes are inside
    // the row -- then those lanes are masked off and waiting for a word that
    // was never read would stall the row forever.
    wire b8_need_hd = (b8_off > 6'd24) && (!w_at_last || b8_spill_last);
    wire b8_ready = b8_cur_v && (!b8_need_hd || hd_v);
    // An R32 write needs the head unless it is the row's last and the row read
    // no word past it; with al_r 0 the head's lanes are then all masked off.
    wire al_need_hd = !w_at_last || b8_spill_last;
    wire al_ready   = b8_cur_v && (!al_need_hd || hd_v);

    // A 32-bit or fill word goes straight from the head.  An 8-bit group is
    // captured into stage 1, waits for the palette, and is offered from stage
    // 2; one group is in flight at a time, so the window behind it cannot
    // move until its write has been taken.
    // The offer is only loaded while the port is free (free_now), so a
    // pending write, d_valid && d_we, is one being taken this clock; testing
    // that register instead of wtake keeps the grant out of the choice.
    wire w_pend   = d_valid && d_we;
    wire r_pend   = d_valid && !d_we;
    wire w_direct = !bpp8_q && !al_q && w_run && !w_pend && !wtake_q && (fill_q || hd_v);
    wire b8_cap   = bpp8_q && w_run && !wtake_q && b8_ready &&
                    !p0_v && !p1_v && !p2_v && !s2_v && !w_pend;
    wire al_cap   = al_q && w_run && !wtake_q && al_ready && !s2_v && !w_pend;
    wire w_offer  = (bpp8_q || al_q) ? (s2_v && !wtake_q) : w_direct;
    // The load asks for one word at a time and waits for it, so its reads
    // need no FIFO room; a row's reads do.
    wire pl_rd = pl_run && !pl_wait && !pl_wr && !r_pend && !rtake_q;
    wire r_ok = !fill_q && (pl_run ? pl_rd : (r_run && !r_pend && !rtake_q && room));

    wire hd_load = (!hd_v || pop_q) && !q_empty;

    // A returned word always has a slot (`room`), and this array is written
    // in its own block so it can be inferred as a RAM.
    // A word the palette load asked for goes to the palette, not the FIFO.
    wire q_put = d_rvalid && !pl_run;
    always @(posedge clk)
        if (q_put)
            q_mem[q_wp[QA-1:0]] <= d_rdata;

    always @(posedge clk) begin
        done <= 1'b0;
        if (busy) clocks <= clocks + 1'b1;
        wtake_q <= wtake;
        rtake_q <= rtake;
        // The request's payload loads whenever the port is free, not under go
        // and busy as d_valid does: nothing reads it while d_valid is low, and
        // the two extra terms sat in front of some 300 enables that the
        // arbiter's grant already reaches (free_now holds d_ready).
        if (free_now) begin
            d_we    <= w_offer;
            d_addr  <= w_offer ? ((bpp8_q || al_q) ? s2_addr : w_addr)
                               : (pl_run ? pl_px : r_addr);
            d_wdata <= bpp8_q ? s2_data : al_q ? al_data : w_data;
            // a mask bit of 1 keeps the byte the DDR3 holds
`ifdef MUT_NOEDGE
            d_wmask <= (key_q ? (bpp8_q ? s2_mask : al_q ? al_mask
                                                  : kexp(hd_k)) : 32'd0);
`else
            d_wmask <= bpp8_q ? s2_mask : al_q ? al_mask : w_mask;
`endif
        end
        r_pxn8_q <= r_px_next8;
        // The windows' current words: loaded on the path's slide alone, not
        // under go and busy, which only cost their 256 enables depth (a slide
        // outside a blit is harmless: go clears b8_cur_v).  R32 keeps the
        // word's key compares beside it.
        if (b8_slide)
            b8_cur <= hd;
        if (al_slide) begin
            al_cur  <= hd;
            al_kcur <= hd_k;
        end

        if (q_put)
            q_wp <= q_wp + 1'b1;
        if (hd_load) begin
            hd   <= q_mem[q_rp[QA-1:0]];
            hd_k <= keybits(q_mem[q_rp[QA-1:0]], kpix);
            hd_v <= 1'b1;
            q_rp <= q_rp + 1'b1;
        end else if (pop_q)
            hd_v <= 1'b0;

        // ---- the expansion's stages ----------------------------------
        if (b8_cap) begin
            p0_pair   <= b8_pair;
            p0_off    <= b8_off[2:0];
            p0_addr   <= w_addr;
            p0_first  <= w_first;
            p0_last   <= w_at_last;
            p0_mfirst <= m_first;
            p0_mlast  <= m_last;
        end
        p0_v <= b8_cap;
        if (p0_v) begin
            p1_rad    <= p0_sh[63:0];
            p1_addr   <= p0_addr;
            p1_first  <= p0_first;
            p1_last   <= p0_last;
            p1_mfirst <= p0_mfirst;
            p1_mlast  <= p0_mlast;
        end
        p1_v <= p0_v;
        // The palette's read is registered, so its colour appears a clock
        // after the capture; the next stage holds it while the port is busy.
        if (p1_v) begin
            p2_v <= 1'b1;
        end else if (p2_v && !s2_v)
            p2_v <= 1'b0;
        // R32 loads its stage, al_data and al_mask, on every clock s2_v is
        // clear, not only on al_cap, so the 256-bit register's enable is two
        // flops rather than the capture's whole condition; what it loads is
        // only used once al_cap has set s2_v, and nothing loads it while s2_v
        // holds a word.  s2_v and s2_addr serve both paths: the 8-bit path's
        // p2_v never rises in R32.
        if (p2_v) begin
            s2_data <= pal_rgb;
            s2_mask <= p2_mask;
        end
        if (al_q && !s2_v) begin
            al_data <= al_sel;
            al_mask <= al_emask | (key_q ? al_kmask : 32'd0);
        end
        if (p2_v || (al_q && !s2_v))
            s2_addr <= bpp8_q ? p1_addr : w_addr;
        if (p2_v || al_cap)
            s2_v <= 1'b1;
        else if (s2_v && free_now && !wtake_q)
            s2_v <= 1'b0;      // its write has been taken
        if (go) begin
            p0_v <= 1'b0;
            p1_v <= 1'b0;
            p2_v <= 1'b0;
            s2_v <= 1'b0;
        end

        // A load read takes no FIFO slot, so it is not counted here.
        pipe_q <= pipe_q + {{(QA+1){1'b0}}, (rtake_q && !pl_run)}
                         - {{(QA+1){1'b0}}, pop_q};

        if (go) begin
            ack_tog <= (width == 16'd0 || height == 16'd0) ? ~ack_tog : ack_tog;
            busy    <= !(width == 16'd0 || height == 16'd0);
            clocks  <= 32'd0;
            words   <= 32'd0;
            fill_q  <= (op == 3'd1);
            key_q   <= (op == 3'd2) || (op == 3'd4);
            bpp8_q  <= (op == 3'd3) || (op == 3'd4);
            al_q    <= al_go;
            // An 8-bit source starts (dst_px[2:0]) bytes before the rectangle's
            // first source byte, so that destination word j's eight pixels
            // line up with source bytes 8j onwards.  Those leading bytes are
            // outside the rectangle and are masked out on the first word.
            r_px    <= src_px - {27'd0, dst_px[2:0]};
            w_src   <= src_px;   // an 8-bit row's own start; the word base is
                                 // (w_src - w_px[2:0]), computed per row
            b8_cur_v  <= 1'b0;
            b8_off    <= 6'd0;
            wm1     <= width - 16'd1;
            sstr    <= src_stride;
            dstr    <= dst_stride;
            fpix    <= fill_pix;
            kpix    <= key_pix;
            r_rows  <= height;
            r_lastrow <= (height == 16'd1);
            // An 8-bit blit reads its palette first; the rows wait for it.
            // The load is skipped when the table at this address is the one
            // already in the copies, unless the descriptor asks for a reload.
            pl_base  <= pal_px;
            pl_px    <= pal_px;
            pl_left  <= 6'd32;
            pl_wait  <= 1'b0;
            pl_wr    <= 1'b0;
            pl_idx   <= 8'd0;
            pl_run   <= pal_need;
            r_prep  <= (op != 3'd1) && !pal_need;
            r_sp    <= src_px;
            r_dp    <= dst_px;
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
            if (free_now)
                d_valid <= w_offer || r_ok;

            // ---- the read cursor ----------------------------------------
            if (r_prep) begin
                r_prep    <= 1'b0;
                r_setup   <= 1'b1;
                r_addr0_q <= r_addr0;
                r_left0_q <= r_left0;
            end else if (r_setup) begin
                r_setup   <= 1'b0;
                r_run     <= 1'b1;
                r_addr    <= r_addr0_q;
                r_left    <= r_left0_q;
                r_at_last <= (r_left0_q == 14'd0);
            end else if (rtake_q && !pl_run) begin
                if (!r_at_last) begin
                    r_addr    <= r_addr + 1'b1;
                    r_left    <= r_left - 1'b1;
                    r_at_last <= (r_left == 14'd1);
                end else begin
                    r_run <= 1'b0;
                    if (!r_lastrow) begin
                        r_prep    <= 1'b1;
                        r_sp      <= r_sp_next;
                        r_dp      <= r_dp_next;
                        // an 8-bit row begins at its source byte less the
                        // destination's offset within a word
                        r_px      <= r_pxn8_q;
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
                // An 8-bit source starts this row's window afresh at the
                // byte lane the row begins on.
                if (bpp8_q) begin
                    b8_pre   <= 1'b1;
                    b8_cur_v <= 1'b0;
                    b8_off   <= b8_o0[5:0];
                    b8_spill_last <= b8_lspill;
                end
                if (al_q) begin
                    b8_pre   <= 1'b1;
                    b8_cur_v <= 1'b0;
                    al_r     <= al_o0;
                    al_r0    <= al_o0;
                    al_r1    <= al_o0;
                    al_r2    <= al_o0;
                    al_r3    <= al_o0;
                    b8_spill_last <= al_lspill;
                end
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
                        w_px      <= w_px + {{(AW+5-SW){1'b0}}, dstr};
                        // the next row's source byte address, so its window's
                        // lane offset is known when the row starts
                        if (bpp8_q || al_q)
                            w_src <= w_src + {{(AW+5-SW){1'b0}}, sstr};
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

            // ---- the 8-bit source window --------------------------------
            // A slide hands the head to b8_cur and asks for the next word;
            // between slides the group offset walks eight bytes along.
            if (bpp8_q && !fill_q) begin
                if (b8_slide) begin
                    b8_cur_v <= 1'b1;
                    b8_pre   <= 1'b0;
                    b8_off   <= b8_pre ? b8_off : (b8_off - 6'd24);
                    end else if (wtake_q && !b8_pre) begin
                    b8_off <= b8_off + 6'd8;
                end
            end

            // ---- the R32 source window ----------------------------------
            if (al_q && al_slide) begin
                b8_cur_v <= 1'b1;
                b8_pre   <= 1'b0;
            end
        end else
            d_valid <= 1'b0;

        // ---- the palette load ---------------------------------------
        // One word at a time: ask for it, take it when it returns, write its
        // eight entries, then ask for the next.  It runs before the first
        // row, so nothing else is using the port or the table.
        // A palette read's take moves the loader's cursor a clock later, apart
        // from the chain below: a take only follows a read offered while
        // neither pl_wait nor pl_wr was up, and neither rises before it, so the
        // chain's order never mattered to it and only lengthened pl_px's path.
        if (pl_run && rtake_q) begin
            pl_px   <= pl_px + 1'b1;
            pl_left <= pl_left - 1'b1;
        end
        if (pl_run && !go) begin
            if (pl_wait) begin
                if (d_rvalid) begin
                    pl_wait <= 1'b0;
                    pl_word <= d_rdata;
                    pl_wr   <= 1'b1;
                    // pl_idx keeps counting across words: the table address
                    // is the entry's own index, not its lane within a word.
                end
            end else if (pl_wr) begin
                pw_en <= 1'b1;
                pw_ad <= pl_idx;
                pw_dt <= pl_word[pl_entry +: 32];
                pl_idx <= pl_idx + 8'd1;
                pl_wr  <= (pl_idx[2:0] != 3'd7);
                if (pl_idx[2:0] == 3'd7 && pl_left == 6'd0) begin
                    pl_run  <= 1'b0;
                    pl_have <= 1'b1;
                    pl_cur  <= pl_base;
                    r_prep  <= (op != 3'd1);
                end
            end else if (rtake_q) begin
                // a clock after the take, so the arbiter's grant reaches only
                // rtake_q's flop; the word is at least LAT clocks away
                pl_wait <= 1'b1;
            end
        end else begin
            pw_en <= 1'b0;
        end

        if (rst) begin
            busy <= 1'b0; done <= 1'b0; d_valid <= 1'b0; d_we <= 1'b0;
            ack_tog <= req_s[1];
            wtake_q <= 1'b0; rtake_q <= 1'b0;
            r_prep <= 1'b0; r_setup <= 1'b0; r_run <= 1'b0; w_setup <= 1'b0; w_run <= 1'b0;
            pipe_q <= {(QA+2){1'b0}};
            hd_v <= 1'b0;
            q_wp <= {(QA+1){1'b0}}; q_rp <= {(QA+1){1'b0}};
            words <= 32'd0; clocks <= 32'd0;
            pl_run <= 1'b0; pl_wait <= 1'b0; pl_wr <= 1'b0; pw_en <= 1'b0;
            p0_v <= 1'b0; p1_v <= 1'b0; p2_v <= 1'b0; s2_v <= 1'b0;
            al_q <= 1'b0;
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
            // A 32-bit copy's write needs the head; an 8-bit one needs its
            // source window, which legitimately does not include the head
            // when the group does not cross a word boundary.
            if (wtake && !fill_q && !(bpp8_q ? b8_ready : al_q ? al_ready : hd_v)) begin
                $display("FAIL  blit_stream: a copy's write taken with no source word at %0t", $time);
                $finish;
            end
        end
    end
`endif
endmodule

`default_nettype wire
