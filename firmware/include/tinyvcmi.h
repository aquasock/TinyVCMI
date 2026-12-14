/* SPDX-License-Identifier: GPL-3.0-only
 *
 * From TinyNES f0f8501 firmware/include/tinynes.h, cut to what the TinyVCMI
 * AE350 system has: the UART registers the fabric decodes in the uncached
 * EXTS window (fpga/ae350_ddr3/exts_uart.sv), the memory map, the A25 cache
 * controls and the boot ROM's UART load protocol.
 */
#ifndef TINYVCMI_H
#define TINYVCMI_H

#include <stdint.h>

#define TV_REG(offset) (*(volatile uint32_t *)(0xe8000000u + (offset)))

#define TV_UART_DATA    TV_REG(0x00) /* write: byte to transmit */
#define TV_UART_STATUS  TV_REG(0x04) /* read; write 1s to clear bits 3, 4 */
#define TV_ID           TV_REG(0x08) /* read: TV_ID_VALUE */
#define TV_SCRATCH      TV_REG(0x0c) /* read and write */
#define TV_UART_RX      TV_REG(0x10) /* read: pops the oldest received byte */
#define TV_UART_CTRL    TV_REG(0x14) /* read and write: 0, link mode unused */

#define TV_UART_TX_READY   0x01u /* the transmit holding register is free */
#define TV_UART_TX_IDLE    0x02u /* and the last byte has left the pin */
#define TV_UART_RX_WAITING 0x04u /* a received byte is waiting */
#define TV_UART_RX_OVERRUN 0x08u /* a byte arrived to a full buffer; sticky */
#define TV_UART_RX_FRAME   0x10u /* a byte had no stop bit; sticky */
#define TV_UART_RX_VALID   0x100u /* TV_UART_RX bits 7:0 hold a byte */

#define TV_ID_VALUE        0x54563031u /* "TV01" */

/* The video unit (fpga/ae350_ddr3/exts_video.sv, video_ddr3.v): 1280x720 at
 * 60 Hz on HDMI from a frame buffer in the DDR3, pixel (x, y) the 32-bit
 * word at BASE + 5120 y + 4 x, 0x00RRGGBB. BASE is taken at the next
 * vertical blank, so a page flip is writing it; write the D-cache back
 * first (tv_dcache_wbinval), since the video reads the DDR3, not the cache.
 * The top 16 MiB of the DDR3 below the block RAM are kept for frame
 * buffers: the runtime's heap stops below TV_VIDEO_BASE. */
#define TV_VID_REG(offset) (*(volatile uint32_t *)(0xe8010000u + (offset)))
#define TV_VID_CTRL    TV_VID_REG(0x00) /* bit 0 show, bit 1 8-bit mode, bit 2 that at 2x */
#define TV_VID_STATUS  TV_VID_REG(0x04) /* bit 0 vblank, bit 1 BASE pending, bit 2 PAL pending */
#define TV_VID_FRAMES  TV_VID_REG(0x08) /* vertical blanks since reset */
#define TV_VID_BASE    TV_VID_REG(0x0c) /* frame buffer byte address */
#define TV_VID_LATE    TV_VID_REG(0x10) /* lines shown before they were in */
#define TV_VID_ID      TV_VID_REG(0x14) /* TV_VID_ID_VALUE */
#define TV_VID_PAL     TV_VID_REG(0x18) /* {index, 0xRRGGBB} in the 8-bit mode */
#define TV_VID_ID_VALUE  0x54565633u /* "TVV3": TVV2's video and the rectangle blitter */
#define TV_VID_STATUS_VBLANK  0x01u
#define TV_VID_STATUS_PENDING 0x02u
#define TV_VID_STATUS_PAL     0x04u
#define TV_VID_CTRL_ENABLE    0x01u
#define TV_VID_CTRL_INDEX8    0x02u /* a 320x180 byte page, shown at 4x */
#define TV_VID_CTRL_SCALE2    0x04u /* with INDEX8: a 640x360 byte page, shown at 2x */
#define TV_VID_WIDTH   1280u
#define TV_VID_HEIGHT  720u
#define TV_VID_STRIDE  (TV_VID_WIDTH * 4u)
#define TV_VID_FRAME_BYTES (TV_VID_STRIDE * TV_VID_HEIGHT)
#define TV_VID_STRIDE8  640u              /* a byte a pixel, at 2x */
#define TV_VID_PAGE8_BYTES (TV_VID_STRIDE8 * 360u)   /* 230,400 at 2x, a quarter at 4x */
#define TV_VIDEO_BASE  0x7f000000u /* 16 MiB below the block RAM */

/* The blitter (fpga/ae350_ddr3/blit_stream.v), in the same unit: a copy, a
 * fill or a colour-key blit of a rectangle of 32-bit pixels between two places
 * in the DDR3, on the 256-bit port beside the video and the CPU (core-log
 * entry 90).  BLIT_DST and BLIT_SRC take the byte address of the rectangle's
 * first pixel, a multiple of 4; BLIT_STRIDE the bytes from a row to the next,
 * the destination's in bits 15:0 and the source's in 31:16; BLIT_SIZE the
 * width in pixels in bits 15:0 and the height in rows in 31:16.  Writing
 * BLIT_SIZE starts the blit; writing 0 clears DONE and ERR.
 *
 * The engine moves whole 256-bit words and masks the pixels outside the
 * rectangle, so it has no lane shifter: unless the op is FILL, DST and SRC
 * must sit at the same pixel of their 32-byte words (equal bits 4:2), and the
 * two strides must agree in bits 4:2 when there is more than one row.  A
 * start that breaks this, or comes while BUSY, or has only one of width and
 * height zero, is refused and sets ERR.  The descriptor registers ignore
 * writes while BUSY.
 *
 * The engine does not write the D-cache back: it reads and writes the DDR3
 * itself, so call tv_dcache_wbinval first and expect the destination's cached
 * lines to be stale afterwards. */
#define TV_BLIT_DST    TV_VID_REG(0x1c)
#define TV_BLIT_SRC    TV_VID_REG(0x20)
#define TV_BLIT_SIZE   TV_VID_REG(0x24) /* {height, width}; a write starts */
#define TV_BLIT_CTRL   TV_VID_REG(0x28) /* bits 2:0 the op */
#define TV_BLIT_STATUS TV_VID_REG(0x2c) /* bit 0 busy, 1 done, 2 refused */
#define TV_BLIT_KEY    TV_VID_REG(0x30) /* COLORKEY: source pixels equal in bits 23:0 are not written */
#define TV_BLIT_PIX    TV_VID_REG(0x34) /* FILL: the colour */
#define TV_BLIT_COUNT  TV_VID_REG(0x38) /* 256-bit words the last blit wrote */
#define TV_BLIT_STRIDE TV_VID_REG(0x3c) /* {source, destination} bytes a row */
/* The palette for an 8-bit source: bits 29:5 its first 256-bit word in the
 * DDR3, bit 0 asks for a reload when the same address holds a new table. */
#define TV_BLIT_PAL    TV_VID_REG(0x40)

/* ---------------------------------------------------------------- audio
 * The I2S sample FIFO (fpga/ae350_ddr3/i2s_out.sv) at 0xe8030000, whose
 * frame stream the HDMI transmitter carries in its data islands.  One
 * sample pair is taken per frame at TV_AUDIO_RATE_HZ -- the bus clock over
 * 1536, so 48,828.125 Hz at 75 MHz, not a nominal 48 kHz -- from a FIFO of
 * TV_AUDIO_DEPTH pairs.  An empty FIFO underruns and is counted.  The unit's
 * decode takes exts_addr[17] and [16] together; the perf registers sit at
 * 0xe8020000 and are narrowed to [17] alone for exactly this reason
 * (core-log entry 21).
 *
 * The base in i2s_out.sv's own header comment says 0xe8050000.  That comment
 * is stale in both repositories: the decode has always been [17] && [16],
 * which is 0xe8030000, and this is the address TinyExult's board runs use. */
#define TV_AUDIO_REG(offset) (*(volatile uint32_t *)(0xe8030000u + (offset)))
#define TV_AUDIO_ID      TV_AUDIO_REG(0x00) /* read: TV_AUDIO_ID_VALUE */
#define TV_AUDIO_CTRL    TV_AUDIO_REG(0x04) /* bit 0 plays; write bit 1 flushes */
#define TV_AUDIO_STATUS  TV_AUDIO_REG(0x08) /* level bits 13:0, underruns 31:16 */
#define TV_AUDIO_DATA    TV_AUDIO_REG(0x0c) /* write: one pair, {left, right} */
#define TV_AUDIO_FRAMES  TV_AUDIO_REG(0x10) /* read: frames sent since reset */
#define TV_AUDIO_DROPS   TV_AUDIO_REG(0x14) /* read: writes to a full FIFO */
#define TV_AUDIO_RATE    TV_AUDIO_REG(0x18) /* bit 0: 0 = 48,828 Hz, 1 = 44,100 */
#define TV_AUDIO_ID_VALUE 0x544e4131u /* "TNA1" */
#define TV_AUDIO_ENABLE   0x1u
#define TV_AUDIO_FLUSH    0x2u
#define TV_AUDIO_LEVEL(s) ((s) & 0x3fffu) /* 14 bits: the depth is 8192 pairs */
#define TV_AUDIO_UNDERRUNS(s) ((s) >> 16)
#define TV_AUDIO_DEPTH    8192u /* 168 ms at TV_AUDIO_RATE_HZ */
#define TV_AUDIO_RATE_HZ  48828u /* 75000000 / 1536, the unit's own rate */
#define TV_AUDIO_RATE_44K 44100u /* selected by TV_AUDIO_RATE bit 0 */
#define TV_AUDIO_RATE_NUM 75000000u
#define TV_AUDIO_RATE_DEN 1536u
/* BUSY rises in the write that starts the blit and falls once its last write
 * is in the DDR3; DONE then holds until the next start. */
#define TV_BLIT_STATUS_BUSY 0x01u
#define TV_BLIT_STATUS_DONE 0x02u
#define TV_BLIT_STATUS_ERR  0x04u
#define TV_BLIT_OP_COPY     0u
#define TV_BLIT_OP_FILL     1u
#define TV_BLIT_OP_COLORKEY 2u
/* One byte a pixel, expanded through TV_BLIT_PAL.  Opaque, and keyed on the
 * palette entry's alpha: an entry with alpha 0 leaves its lane alone, which
 * is how SDL's key entry is expressed. */
#define TV_BLIT_OP_PAL8     3u
#define TV_BLIT_OP_PAL8KEY  4u
/* BLIT_CTRL bit 8, read only: the engine realigns a COPY or COLORKEY whose
 * source and destination differ in lane or in their strides' lanes (R32,
 * core-log entry 48).  An image without it refuses those, and reads 0. */
#define TV_BLIT_CTRL_R32    0x100u

/* Read-latency counters (fpga/ae350_ddr3/exts_perf.sv, ddr3_perf.v), read
 * only but for TV_PERF_PF_DEPTH, counting from reset and wrapping; see
 * exts_perf.sv for each word.  TV_PERF_SNAP(0..7) and TV_PERF_SNAP_HI(8..11)
 * are ddr3_perf's PCLK snapshot, renewed about every 10 us; it is one
 * snapshot while TV_PERF_NSNAP holds still. */
#define TV_PERF_REG(offset) (*(volatile uint32_t *)(0xe8020000u + (offset)))
#define TV_PERF_ID      TV_PERF_REG(0x00) /* TV_PERF_ID_VALUE */
#define TV_PERF_BUSCLK  TV_PERF_REG(0x04) /* bus clocks */
#define TV_PERF_BEATS   TV_PERF_REG(0x08) /* DDR3 read beats ahb_ram took */
#define TV_PERF_BEAT_T  TV_PERF_REG(0x0c) /* bus clocks those beats waited */
#define TV_PERF_MISSES  TV_PERF_REG(0x10) /* demand reads the bridge queued */
#define TV_PERF_MISS_T  TV_PERF_REG(0x14) /* bus clocks it waited on DDR3 for a beat */
#define TV_PERF_STALL_T TV_PERF_REG(0x18) /* bus clocks the RAM port held HREADY low */
#define TV_PERF_NSNAP   TV_PERF_REG(0x1c) /* PCLK snapshots taken */
#define TV_PERF_SNAP(n) TV_PERF_REG(0x20 + 4 * (n))
#define TV_PERF_PF_DEPTH TV_PERF_REG(0x40) /* read/write: lines read ahead, 0 to 3 */
#define TV_PERF_PF      TV_PERF_REG(0x44) /* prefetches the bridge queued */
#define TV_PERF_PFHIT   TV_PERF_REG(0x48) /* lookups a prefetched line served */
#define TV_PERF_IDLE_T  TV_PERF_REG(0x4c) /* bus clocks the RAM port was idle */
#define TV_PERF_SNAP_HI(n) TV_PERF_REG(0x50 + 4 * ((n) - 8)) /* words 8 to 11 */
#define TV_PERF_ID_VALUE 0x54565031u /* "TVP1" */

#define TV_UART_BAUD 2000000u
#define TV_CORE_HZ   750000000u

/* The boot ROM at the reset vector, and on the RAM port the DDR3 at
 * 0x40000000 (fpga/ae350_ddr3/ahb_ddr3.v) with the fabric block RAM over
 * its top 64 KiB (ahb_ram.sv). */
#define TV_ROM_BASE   0x80000000u
#define TV_BRAM_BASE  0x7fff0000u
#define TV_BRAM_BYTES (64u << 10)
#define TV_DDR3_BASE  0x40000000u
#define TV_DDR3_BYTES (TV_BRAM_BASE - TV_DDR3_BASE)

/* mcache_ctl bit 0 enables the L1 I-cache, bit 1 the L1 D-cache;
 * mcctlcommand 6 writes back and invalidates the whole L1 D-cache. */
#define CSR_MCACHE_CTL    0x7ca
#define CSR_MCCTLCOMMAND  0x7cc
#define MCCTL_L1D_WBINVAL_ALL 6u

/* The boot ROM loads a program into the DDR3 over the UART (all words
 * little-endian, CRCs IEEE CRC-32 as zlib.crc32):
 *
 *   header: TV_LOAD_MAGIC, load address, length, entry, CRC of the image,
 *           CRC of the first 20 header bytes
 *   then the image in TV_LOAD_BLOCK_BYTES blocks (the last may be shorter),
 *   each followed by its CRC.
 *
 * The ROM answers the header, each block and the whole image with
 * TV_LOAD_ACK, or TV_LOAD_NAK and a reason letter; a NAKed block is sent
 * again. After the last ACK it prints "TinyVCMI RUN <entry>" and jumps.
 * The magic is TinyNES's, so its tools/load_ae350.py speaks to this ROM. */
#define TV_LOAD_MAGIC        0x314c4e54u /* "TNL1" */
#define TV_LOAD_HEADER_BYTES 24u
#define TV_LOAD_BLOCK_BYTES  8192u
#define TV_LOAD_ACK          0x06u
#define TV_LOAD_NAK          0x15u
#define TV_LOAD_TIMEOUT      'T' /* a byte took over 100 ms */
#define TV_LOAD_HEADER_CRC   'H'
#define TV_LOAD_ADDRESS      'A' /* the image is not inside the DDR3 */
#define TV_LOAD_BLOCK_CRC    'C'
#define TV_LOAD_OVERRUN      'O' /* the receive buffer overflowed */
#define TV_LOAD_IMAGE_CRC    'I' /* the image read back from the DDR3 */

#define CSR_STR(x) #x
#define CSR_SET(csr, value) \
	__asm__ volatile("csrs " CSR_STR(csr) ", %0" :: "r"(value) : "memory")
#define CSR_WRITE(csr, value) \
	__asm__ volatile("csrw " CSR_STR(csr) ", %0" :: "r"(value) : "memory")

static inline void tv_dcache_wbinval(void)
{
	CSR_WRITE(CSR_MCCTLCOMMAND, MCCTL_L1D_WBINVAL_ALL);
}

/* Run a pass without the D-cache, so its stores go straight to the DDR3
 * instead of allocating lines first.  This no longer pays and is not for
 * speed: on the bridge of core-log entries 30 to 35 a store-only pass costs
 * 187.1 cycles a 32-byte line cached and 319.9 with the D-cache off, and a
 * copy 881.8 against 1,020.0 (AE350-010, entry 40).  It won, 683.3 against
 * 479.9, only while a cached store paid a 501.7-cycle read-allocate fill
 * through a one-transfer-at-a-time crossing.  The pair stays for the probes
 * that measure it (pma_probe, write_depth, amo_probe); no atomic may run
 * between them (AE350-011).
 *
 * The sequence is not optional. tv_dcache_save_off writes back and invalidates
 * the whole cache first, because a dirty line of the buffer left behind would
 * be written back over the new data later; and it must be called with the
 * buffer already in the DDR3, so the invalidation discards nothing wanted.
 * With the cache off every data access costs a DDR3 transfer, so the pass
 * belongs in a leaf loop that keeps its state in registers, must not call
 * anything, and must not touch data it needs quickly. Nothing else may run
 * between the two calls.
 *
 * tv_dcache_restore needs no write-back afterwards: the cache holds nothing
 * valid from the window, so later reads refill from the DDR3. */
static inline uint32_t tv_dcache_save_off(void)
{
	uint32_t saved;

	__asm__ volatile("csrr %0, 0x7ca" : "=r"(saved));
	tv_dcache_wbinval();
	__asm__ volatile("csrw 0x7ca, %0" :: "r"(saved & ~0x2u) : "memory");
	__asm__ volatile("fence" ::: "memory");
	return saved;
}

static inline void tv_dcache_restore(uint32_t saved)
{
	__asm__ volatile("csrw 0x7ca, %0" :: "r"(saved) : "memory");
	__asm__ volatile("fence" ::: "memory");
}

/* Start a blit of a w x h rectangle.  dst and src are the byte addresses of
 * the first pixels, the strides bytes a row; set TV_BLIT_PIX or TV_BLIT_KEY
 * first for FILL and COLORKEY.  The caller owns the cache: see above. */
static inline void tv_blit_start(uint32_t op, uint32_t dst, uint32_t dst_stride,
				 uint32_t src, uint32_t src_stride,
				 uint32_t w, uint32_t h)
{
	TV_BLIT_CTRL = op;
	TV_BLIT_DST = dst;
	TV_BLIT_SRC = src;
	TV_BLIT_STRIDE = (src_stride << 16) | (dst_stride & 0xffffu);
	TV_BLIT_SIZE = (h << 16) | (w & 0xffffu);   /* the write starts it */
}

/* Wait for the blit to finish and return the final STATUS: DONE set and ERR
 * clear is a blit made. */
static inline uint32_t tv_blit_wait(void)
{
	uint32_t status;

	do
		status = TV_BLIT_STATUS;
	while (status & TV_BLIT_STATUS_BUSY);
	return status;
}

static inline uint32_t tv_blit_rect(uint32_t op, uint32_t dst, uint32_t dst_stride,
				    uint32_t src, uint32_t src_stride,
				    uint32_t w, uint32_t h)
{
	tv_blit_start(op, dst, dst_stride, src, src_stride, w, h);
	return tv_blit_wait();
}

static inline uint32_t tv_cycles(void)
{
	uint32_t value;
	__asm__ volatile("csrr %0, mcycle" : "=r"(value));
	return value;
}

/* The whole 64-bit cycle count, reread if the low half carried between
 * the reads of the high half. */
static inline uint64_t tv_cycles64(void)
{
	uint32_t high, low, check;
	do {
		__asm__ volatile("csrr %0, mcycleh" : "=r"(high));
		__asm__ volatile("csrr %0, mcycle" : "=r"(low));
		__asm__ volatile("csrr %0, mcycleh" : "=r"(check));
	} while (high != check);
	return (uint64_t)high << 32 | low;
}

#endif
