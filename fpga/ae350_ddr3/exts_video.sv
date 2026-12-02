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
//   0x1c  BLIT_DST, read and write: the blitter's destination, as the same
//         byte address BASE takes; the low five bits are ignored and what the
//         engine gets is byte address >> 5, the DDR3 port's 256-bit word
//         address.  Taking the raw low 25 bits instead put the blitter at
//         address 0 for 0x7f000000, since that byte address needs 31 bits.
//   0x20  BLIT_SRC, read and write: its source, likewise.
//   0x24  BLIT_LEN, read and write: writing it starts a blit of that many
//         256-bit words (eight pixels each) and reads back the length given.
//         Writing zero while busy clears the done flag.
//   0x28  BLIT_CTRL, read and write: bit 0-2 the op (0 copy, 1 fill,
//         2 colour-key), the rest reserved.
//   0x2c  BLIT_STATUS, read: bit 0 busy, bit 1 a blit has finished.
//   0x30  BLIT_KEY, read and write: the colour-key colour.
//   0x34  BLIT_PIX, read and write: the fill colour.
//   0x38  BLIT_COUNT, read: pixels the last blit wrote.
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
// pal_tog and pal_ack.
module exts_video #(
    parameter [31:0] ID_VALUE = 32'h54565632          // "TVV2": the 8-bit mode at 4x or 2x, and PAL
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
    output reg  [24:0] blit_dst = 25'd0,
    output reg  [24:0] blit_src = 25'd0,
    output reg  [31:0] blit_len = 32'd0,
    output reg  [2:0]  blit_op = 3'd0,
    output reg  [31:0] blit_key = 32'd0,
    output reg  [31:0] blit_pix = 32'd0,
    output reg         blit_start = 1'b0,
    input  wire        blit_busy,
    input  wire        blit_done,
    input  wire [31:0] blit_count,      // pixels the last blit wrote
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
    // Four bits: entry 76 added the blitter's eight registers as 4'd8 to 4'd15
    // and left this declaration at [2:0], so they truncated mod 8 and aliased
    // the video's own -- R_BDST onto R_CTRL, R_BKEY onto R_ID and R_BCNT onto
    // R_NONE.  A program reading the ID got blit_key, which resets to zero, and
    // writing BLIT_DST set the video's enable, mode8 and scale2 instead.
    localparam [3:0] R_CTRL = 4'd0, R_STATUS = 4'd1, R_FRAMES = 4'd2,
                     R_BASE = 4'd3, R_LATE = 4'd4, R_ID = 4'd5, R_PAL = 4'd6,
                     R_BDST = 4'd8, R_BSRC = 4'd9, R_BLEN = 4'd10, R_BCTL = 4'd11,
                     R_BSTAT = 4'd12, R_BKEY = 4'd13, R_BPIX = 4'd14, R_BCNT = 4'd15,
                     R_NONE = 4'd7;

    reg [3:0]  target = R_NONE;
    reg        write = 1'b0;
    reg        pending = 1'b0;
    reg        error_second = 1'b0;
    reg [31:0] frames = 32'd0;
    reg [15:0] late_r = 16'd0;
    reg [2:0]  vbl_s = 3'd0;
    reg [1:0]  ack_s = 2'd0, blank_s = 2'd0;
    reg [2:0]  pack_s = 3'd0;

    always @(posedge clk) begin
        vbl_s <= {vbl_s[1:0], vbl_tog};
        ack_s <= {ack_s[0], base_ack};
        blank_s <= {blank_s[0], in_vbl};
        pack_s <= {pack_s[1:0], pal_ack};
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
                    16'h0024: target <= R_BLEN;
                    16'h0028: target <= R_BCTL;
                    16'h002c: target <= R_BSTAT;
                    16'h0030: target <= R_BKEY;
                    16'h0034: target <= R_BPIX;
                    16'h0038: target <= R_BCNT;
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
                    // BASE[29:5]: the port is addressed in 256-bit words, so a
                    // byte address becomes a word address here, as BASE does.
                    if (write) blit_dst <= hwdata[29:5];
                    hrdata <= {7'd0, blit_dst};
                end
                R_BSRC: begin
                    if (write) blit_src <= hwdata[29:5];
                    hrdata <= {7'd0, blit_src};
                end
                R_BLEN: begin
                    // a write starts the blit; zero clears the done flag
                    if (write)
                        blit_len <= hwdata;
                    hrdata <= blit_len;
                end
                R_BCTL: begin
                    if (write)
                        blit_op <= hwdata[2:0];
                    hrdata <= {29'd0, blit_op};
                end
                R_BSTAT: hrdata <= {30'd0, blit_done, blit_busy};
                R_BKEY: begin
                    if (write) blit_key <= hwdata;
                    hrdata <= blit_key;
                end
                R_BPIX: begin
                    if (write) blit_pix <= hwdata;
                    hrdata <= blit_pix;
                end
                R_BCNT: hrdata <= blit_count;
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
        // the blit's start is one bus clock, taken while the length is written
        blit_start <= pending && target == R_BLEN && write && hwdata != 32'd0;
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
            blit_start <= 1'b0;
            mode8 <= 1'b0;
            scale2 <= 1'b0;
            frames <= 32'd0;
        end
    end
endmodule
