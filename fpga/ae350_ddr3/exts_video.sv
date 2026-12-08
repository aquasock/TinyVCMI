// SPDX-License-Identifier: GPL-3.0-only
// The video unit's registers in the AE350's EXTS window, on the bus clock,
// at 0xe8010000 (ae350_sys selects this slave for 0xe8010000 to 0xe801ffff).
// Offsets:
//   0x00  CTRL, read and write: bit 0 shows the frame buffer; 0, the reset
//         value, shows black and fetches nothing.  Bit 1 selects the 8-bit
//         indexed mode from the next vertical blank: a 320x180 frame of
//         palette indexes, pixel (x, y) the byte at BASE + 320 y + x, shown
//         four times larger in each direction (video_ddr3.v).  Bit 2, with
//         bit 1, makes that frame 640x360, pixel (x, y) at BASE + 640 y + x,
//         shown twice as large.
//   0x04  STATUS, read: bit 0 the raster is in vertical blank, bit 1 a BASE
//         written is still waiting for the next vertical blank, bit 2 a PAL
//         written is still crossing to the pixel clock.
//   0x08  FRAMES, read: vertical blanks since reset.
//   0x0c  BASE, read and write: the frame buffer's byte address in the DDR3,
//         a multiple of 32 (the low five bits are ignored), taken at the
//         next vertical blank, so writing it between frames flips pages
//         without tearing.  Pixel (x, y) is the 32-bit word at BASE + 5120 y
//         + 4 x, 0x00RRGGBB.  Reset 0x7f000000.
//   0x10  LATE, read: lines shown since reset whose pixels were not all in
//         the line buffer when the line began, as of the last vertical blank.
//   0x14  ID, read: ID_VALUE.
//   0x1c  BLIT_DST, read and write: the rectangle's first pixel, a byte
//         address in the DDR3 as BASE takes, a multiple of 4 (the low two
//         bits are ignored).  The engine gets byte address >> 2, a pixel
//         address; bits 31 and 30 are ignored and read back as 0b01.
//   0x20  BLIT_SRC, read and write: the source's first pixel, likewise.
//   0x24  BLIT_SIZE, read and write: bits 15 to 0 the width in pixels, 31 to
//         16 the height in rows.  Writing it with both nonzero starts a blit;
//         writing zero clears the done and error flags.  A start is refused,
//         and sets the error flag instead, while a blit is running, when only
//         one of the two is zero, and -- unless the op is FILL, which reads
//         nothing -- when DST and SRC sit at different pixels within their
//         32-byte words (DST bits 4 to 2 differ from SRC's), or the height is
//         above 1 and the two strides' bits 4 to 2 differ: the engine moves
//         256-bit words and has no lane shifter (blit_stream.v).
//   0x28  BLIT_CTRL, read and write: bit 0-2 the op (0 copy, 1 fill,
//         2 colour-key, 3 an 8-bit source through the palette, 4 the same
//         keyed on the palette entry's alpha), the rest reserved.  Ops 3 and
//         4 read one byte a pixel and are anchored by the engine itself, so
//         the lane rules below do not apply to them, their source address is
//         a byte address rather than a pixel address, and their source stride
//         is a byte count.
//   0x2c  BLIT_STATUS, read: bit 0 busy, bit 1 a blit has finished since the
//         last start, bit 2 a start was refused.
//   0x30  BLIT_KEY, read and write: the colour-key colour; a source pixel
//         equal to it in bits 23 to 0 is not written.
//   0x34  BLIT_PIX, read and write: the fill colour.
//   0x38  BLIT_COUNT, read: 256-bit words the last blit wrote, valid once it
//         is done.
//   0x3c  BLIT_STRIDE, read and write: bits 15 to 0 the destination's stride
//         in pixels, 31 to 18 the source's, each a multiple of 4 -- except
//         for ops 3 and 4, where bits 31 to 16 carry the source's stride in
//         bytes, low bits and all.
//   0x40  BLIT_PAL, read and write: an 8-bit source's palette, 256 entries of
//         32-bit ARGB.  Bits 29 to 5 name its first 256-bit word in the DDR3
//         and the engine reads the 1 KiB itself before the first row; bit 0
//         asks for a reload when the same address holds a different table.
//         One 256-bit write covers eight destination pixels, so eight entries
//         are wanted in a clock and the table is kept in eight copies.
// The descriptor registers -- DST, SRC, STRIDE, CTRL, KEY, PIX and PAL --
// ignore writes while a blit is running.
//   0x18  PAL, read and write: a write sets palette entry bits 31 to 24 to
//         the colour 0xRRGGBB in bits 23 to 0; it takes effect at once, a
//         few pixel clocks later, and a write while the last is still
//         crossing waits for it.  Reads the last value written.
// Any other offset gets an AHB ERROR response.  Each transfer takes one wait
// state, as exts_uart's do, so every output to the AE350 is a flip-flop.
//
// The pixel side (video_ddr3.v) runs on its own clock: BASE crosses by a
// toggle, base_tog, moved with the value, and comes back as
// base_ack; vbl_tog toggles at every vertical blank, and LATE is copied
// when that toggle arrives, the pixel side changing it only at the start of
// a visible line, never in the blank.  PAL crosses the same way, through
// pal_tog and pal_ack.  A blit's start crosses to pclk the same way, by
// blit_req_tog, and its end comes back by blit_ack_tog; the descriptor is
// held still from before the toggle moves until the end comes back.
module exts_video #(
    parameter [31:0] ID_VALUE = 32'h54565633          // "TVV3": the rectangle blitter
) (
    input  wire        clk,
    input  wire        resetn,
    input  wire [31:0] haddr,
    input  wire [1:0]  htrans,
    input  wire        hsel,
    input  wire        hwrite,
    input  wire [31:0] hwdata,
    input  wire        hready_in,       // the EXTS port's HREADY
    output reg  [31:0] hrdata = 32'd0,
    output reg         hready = 1'b1,
    output reg         hresp = 1'b0,

    output reg         enable = 1'b0,
    output reg         mode8 = 1'b0,
    output reg         scale2 = 1'b0,
    // the blitter's descriptor, held here so a program can set one up
    output reg  [27:0] blit_dst = 28'd0,       // pixel addresses: byte >> 2
    // The source address is a pixel address for the 32-bit ops and a byte
    // address for ops 3 and 4, whose 8-bit source can sit anywhere in the
    // 1 GiB and so needs all 30 bits.
    output reg  [29:0] blit_src = 30'd0,
    output reg  [13:0] blit_dstride = 14'd0,   // pixels
    // Pixels for the 32-bit ops, bytes for ops 3 and 4: an 8-bit source's
    // pitch is not a multiple of four and dropping its low two bits would
    // move every row.
    output reg  [15:0] blit_sstride = 16'd0,
    output reg  [15:0] blit_w = 16'd0,
    output reg  [15:0] blit_h = 16'd0,
    output reg  [2:0]  blit_op = 3'd0,
    // The palette an 8-bit source needs: its first 256-bit word in the DDR3,
    // which the engine reads itself before the first row.
    output reg  [24:0] blit_pal = 25'd0,
    output reg         blit_pal_reload = 1'b0,
    output reg  [31:0] blit_key = 32'd0,
    output reg  [31:0] blit_pix = 32'd0,
    output reg         blit_req_tog = 1'b0,
    input  wire        blit_ack_tog,    // pclk
    input  wire [31:0] blit_count,      // pclk, still once the blit is done
    output reg  [31:0] pal_data = 32'd0,
    output reg         pal_tog = 1'b0,
    input  wire        pal_ack,         // pix_clk
    output reg  [24:0] base_line = 25'h1f80000,    // BASE[29:5]: 0x7f000000
    output reg         base_tog = 1'b0,
    input  wire        base_ack,        // pix_clk
    input  wire        vbl_tog,         // pix_clk
    input  wire        in_vbl,          // pix_clk
    input  wire [15:0] late             // pix_clk, still during the blank
);
    // Five bits since entry 90 added BLIT_STRIDE.  Four bits: entry 76 added the blitter's eight registers as 4'd8 to 4'd15
    // and left this declaration at [2:0], so they truncated mod 8 and aliased
    // the video's own -- R_BDST onto R_CTRL, R_BKEY onto R_ID and R_BCNT onto
    // R_NONE.  A program reading the ID got blit_key, which resets to zero, and
    // writing BLIT_DST set the video's enable, mode8 and scale2 instead.
    localparam [4:0] R_CTRL = 5'd0, R_STATUS = 5'd1, R_FRAMES = 5'd2,
                     R_BASE = 5'd3, R_LATE = 5'd4, R_ID = 5'd5, R_PAL = 5'd6,
                     R_BDST = 5'd8, R_BSRC = 5'd9, R_BSIZE = 5'd10, R_BCTL = 5'd11,
                     R_BSTAT = 5'd12, R_BKEY = 5'd13, R_BPIX = 5'd14, R_BCNT = 5'd15,
                     R_BSTR = 5'd16, R_BPAL = 5'd17, R_NONE = 5'd7;

    reg [4:0]  target = R_NONE;
    reg        write = 1'b0;
    reg        pending = 1'b0;
    reg        error_second = 1'b0;
    reg [31:0] frames = 32'd0;
    reg [15:0] late_r = 16'd0;
    reg [2:0]  vbl_s = 3'd0;
    reg [1:0]  ack_s = 2'd0, blank_s = 2'd0;
    reg [2:0]  pack_s = 3'd0;

    // The blit's handshake: bwait from the accepted SIZE write until the
    // engine's ack toggle comes back, kick for the one clock between that
    // write and the request toggle moving.
    (* async_reg = "true" *) reg [1:0] back_s = 2'd0;
    reg        bwait = 1'b0, kick = 1'b0, bdone = 1'b0, berr = 1'b0;
    wire       bfill = (blit_op == 3'd1);
    // An 8-bit source (ops 3 and 4) reads one byte a pixel and is anchored by
    // the engine itself, so the 32-bit ops' lane rules do not apply to it: its
    // destination and source need not share a pixel offset, and its source
    // stride is a byte count whose low bits are real.  Applying them would
    // refuse every palette blit.
    wire       b8op  = (blit_op == 3'd3) || (blit_op == 3'd4);
    // what a SIZE write would start, checked as it is written
    wire [15:0] sz_w = hwdata[15:0], sz_h = hwdata[31:16];
    wire       sz_bad = bwait || sz_w == 16'd0 || sz_h == 16'd0
                     || (!bfill && !b8op && blit_dst[2:0] != blit_src[2:0])
                     || (!bfill && !b8op && sz_h != 16'd1 &&
                         blit_dstride[2:0] != blit_sstride[2:0]);

    always @(posedge clk) begin
        vbl_s <= {vbl_s[1:0], vbl_tog};
        ack_s <= {ack_s[0], base_ack};
        blank_s <= {blank_s[0], in_vbl};
        pack_s <= {pack_s[1:0], pal_ack};
        back_s <= {back_s[0], blit_ack_tog};
        // the toggle moves a clock after the descriptor's last change
        if (kick) begin
            kick <= 1'b0;
            blit_req_tog <= ~blit_req_tog;
        end else if (bwait && blit_req_tog == back_s[1]) begin
            bwait <= 1'b0;
            bdone <= 1'b1;
            // The engine has looked at the descriptor and finished with it:
            // a reload is one blit's worth.
            blit_pal_reload <= 1'b0;
        end
        if (vbl_s[2] ^ vbl_s[1]) begin
            frames <= frames + 1'b1;
            late_r <= late;
        end

        error_second <= 1'b0;
        if (hready) begin
            hresp <= 1'b0;
            if (hready_in && hsel && htrans[1]) begin
                case (haddr[15:0])
                    16'h0000: target <= R_CTRL;
                    16'h0004: target <= hwrite ? R_NONE : R_STATUS;
                    16'h0008: target <= hwrite ? R_NONE : R_FRAMES;
                    16'h000c: target <= R_BASE;
                    16'h0010: target <= hwrite ? R_NONE : R_LATE;
                    16'h0014: target <= hwrite ? R_NONE : R_ID;
                    16'h0018: target <= R_PAL;
                    16'h001c: target <= R_BDST;
                    16'h0020: target <= R_BSRC;
                    16'h0024: target <= R_BSIZE;
                    16'h0028: target <= R_BCTL;
                    16'h002c: target <= R_BSTAT;
                    16'h0030: target <= R_BKEY;
                    16'h0034: target <= R_BPIX;
                    16'h0038: target <= hwrite ? R_NONE : R_BCNT;
                    16'h003c: target <= R_BSTR;
                    16'h0040: target <= R_BPAL;
                    default:  target <= R_NONE;
                endcase
                write <= hwrite;
                pending <= 1'b1;
                hready <= 1'b0;
            end
        end
        if (pending) begin
            pending <= 1'b0;
            hready <= 1'b1;
            case (target)
                R_CTRL: begin
                    if (write) begin
                        enable <= hwdata[0];
                        mode8  <= hwdata[1];
                        scale2 <= hwdata[2];
                    end
                    hrdata <= {29'd0, scale2, mode8, enable};
                end
                R_STATUS: hrdata <= {29'd0, pal_tog != pack_s[1],
                                     base_tog != ack_s[1], blank_s[1]};
                R_FRAMES: hrdata <= frames;
                R_BASE: begin
                    // a write while the last is still crossing waits for it
                    if (write && base_tog != ack_s[1]) begin
                        pending <= 1'b1;
                        hready <= 1'b0;
                    end else if (write) begin
                        base_line <= hwdata[29:5];
                    end
                    hrdata <= {2'b01, base_line, 5'd0};
                end
                R_BDST: begin
                    if (write && !bwait) blit_dst <= hwdata[29:2];
                    hrdata <= {2'b01, blit_dst, 2'b00};
                end
                R_BSRC: begin
                    if (write && !bwait)
                        blit_src <= b8op ? hwdata[29:0] : {2'b00, hwdata[29:2]};
                    hrdata <= {2'b01, blit_src};
                end
                R_BSTR: begin
                    if (write && !bwait) begin
                        blit_dstride <= hwdata[15:2];
                        // Ops 3 and 4 take the source pitch in bytes; the
                        // 32-bit ops keep pixels, which is what they have
                        // always had.
                        blit_sstride <= b8op ? hwdata[31:16] : {2'b00, hwdata[31:18]};
                    end
                    hrdata <= b8op ? {blit_sstride, blit_dstride, 2'b00}
                                   : {blit_sstride[13:0], 2'b00, blit_dstride, 2'b00};
                end
                R_BSIZE: begin
                    // a write starts the blit; zero clears done and error
                    if (write && hwdata == 32'd0) begin
                        if (!bwait) bdone <= 1'b0;
                        berr <= 1'b0;
                    end else if (write && sz_bad) begin
                        berr <= 1'b1;
                    end else if (write) begin
                        blit_w <= sz_w;
                        blit_h <= sz_h;
                        /* blit_pal_reload is NOT cleared here: the engine
                           samples it at `go`, which is a couple of pclk after
                           this write when the request toggle crosses, so
                           clearing it now left it 0 at the only moment it is
                           read.  With one fixed table address the engine then
                           reused the first palette it ever loaded and every
                           later palette blit came out in the wrong colours.
                           It is cleared when the blit completes, below. */
                        bwait  <= 1'b1;
                        kick   <= 1'b1;
                        bdone  <= 1'b0;
                        berr   <= 1'b0;
                    end
                    hrdata <= {blit_h, blit_w};
                end
                R_BCTL: begin
                    if (write && !bwait)
                        blit_op <= hwdata[2:0];
                    hrdata <= {29'd0, blit_op};
                end
                R_BSTAT: hrdata <= {29'd0, berr, bdone, bwait};
                R_BPAL: begin
                    // Bits 29 to 5 name the table's first 256-bit word in the
                    // DDR3; bit 0 asks for a reload when the same address now
                    // holds a different table, which is what a palette's
                    // version means.
                    if (write && !bwait) begin
                        blit_pal <= hwdata[29:5];
                        if (hwdata[0])
                            blit_pal_reload <= 1'b1;
                    end
                    hrdata <= {2'b01, blit_pal, 5'd0};
                end
                R_BKEY: begin
                    if (write && !bwait) blit_key <= hwdata;
                    hrdata <= blit_key;
                end
                R_BPIX: begin
                    if (write && !bwait) blit_pix <= hwdata;
                    hrdata <= blit_pix;
                end
                // still while idle: the engine counts only while it runs
                R_BCNT: hrdata <= bwait ? 32'd0 : blit_count;
                R_LATE: hrdata <= {16'd0, late_r};
                R_ID: hrdata <= ID_VALUE;
                R_PAL: begin
                    // as BASE: a write while the last is still crossing waits
                    if (write && pal_tog != pack_s[1]) begin
                        pending <= 1'b1;
                        hready <= 1'b0;
                    end else if (write) begin
                        pal_data <= hwdata;
                    end
                    hrdata <= pal_data;
                end
                default: begin
                    hresp <= 1'b1;
                    hready <= 1'b0;
                    error_second <= 1'b1;
                end
            endcase
        end
        // the toggle moves at the edge the value is written, and the pixel
        // side copies the value two of its own clocks after it sees the
        // toggle, so it never copies a BASE that is still changing
        if (pending && target == R_BASE && write && base_tog == ack_s[1])
            base_tog <= ~base_tog;
        // and PAL the same way
        if (pending && target == R_PAL && write && pal_tog == pack_s[1])
            pal_tog <= ~pal_tog;
        if (error_second)
            hready <= 1'b1;

        if (!resetn) begin
            target <= R_NONE;
            write <= 1'b0;
            pending <= 1'b0;
            error_second <= 1'b0;
            hrdata <= 32'd0;
            hready <= 1'b1;
            hresp <= 1'b0;
            enable <= 1'b0;
            bwait <= 1'b0;
            kick <= 1'b0;
            bdone <= 1'b0;
            berr <= 1'b0;
            mode8 <= 1'b0;
            scale2 <= 1'b0;
            frames <= 32'd0;
        end
    end
endmodule
