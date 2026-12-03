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
#define TV_VID_ID_VALUE  0x54565632u /* "TVV2": the 8-bit mode at 4x or 2x, and PAL */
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
 * fill and a colour-key blit between two places in the DDR3, on the 256-bit
 * port beside the video and the CPU.  BLIT_DST and BLIT_SRC take byte
 * addresses as BASE does and the hardware drops the low five bits; BLIT_LEN
 * counts 256-bit words, eight pixels each, so one 1280-pixel line is 160 and
 * a 1280x720 frame is 115,200.  Writing BLIT_LEN starts the blit and zero
 * clears the done flag.  The engine does not write the D-cache back: it reads
 * and writes the DDR3 itself, so call tv_dcache_wbinval first and expect the
 * destination's cached lines to be stale afterwards. */
#define TV_BLIT_DST    TV_VID_REG(0x1c)
#define TV_BLIT_SRC    TV_VID_REG(0x20)
#define TV_BLIT_LEN    TV_VID_REG(0x24)
#define TV_BLIT_CTRL   TV_VID_REG(0x28) /* bits 2:0 the op */
#define TV_BLIT_STATUS TV_VID_REG(0x2c) /* bit 0 busy, bit 1 done */
#define TV_BLIT_KEY    TV_VID_REG(0x30)
#define TV_BLIT_PIX    TV_VID_REG(0x34)
#define TV_BLIT_COUNT  TV_VID_REG(0x38) /* pixels the last blit wrote */
/* STATUS bit 1 is the engine's `done`, and in the fabric it is a single pixel
 * clock's pulse with no latch behind it (fpga/ae350_ddr3/top.v wires
 * blit_stream's output straight to exts_video), so a program that polls for it
 * at the bus clock will miss it.  Wait on BUSY going low instead. */
#define TV_BLIT_STATUS_BUSY 0x01u
#define TV_BLIT_STATUS_DONE 0x02u
#define TV_BLIT_OP_COPY     0u
#define TV_BLIT_OP_FILL     1u
#define TV_BLIT_OP_COLORKEY 2u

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
