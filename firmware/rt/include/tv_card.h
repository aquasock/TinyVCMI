/* SPDX-License-Identifier: GPL-3.0-only
 *
 * Reading the SD card from a runtime program, through TinyTang's card file
 * service (ae350run in 2-wire mode, PROT-004): a request line on the UART,
 * the answer pushed back in the boot ROM's load protocol.  firmware/rt/card.c
 * implements it, and syscalls.c maps paths under /card/ onto it so that
 * open, read, lseek, stat and opendir work; this header is for programs that
 * want the service directly.
 *
 * Paths are relative to /root/media/vcmi on the card ("data/Data/H3bitmap.lod");
 * through the C library they are "/card/data/Data/H3bitmap.lod".  The card is
 * FAT, so names match without regard to case.  Nothing is ever written.
 */
#ifndef TV_CARD_H
#define TV_CARD_H

#include <stdint.h>

/* Status codes: 0, or a negative errno. */
#define TV_CARD_KIND_FILE 1
#define TV_CARD_KIND_DIR  2

/* The size and kind of a path; 0 or a negative errno. */
int tv_card_stat(const char *path, uint32_t *size, int *kind);

/* Up to length bytes of path from offset into buf; the bytes read (0 at the
 * end of the file) or a negative errno. One request reads at most
 * TV_CARD_READ_MAX bytes. */
#define TV_CARD_READ_MAX (64u * 1024u)
int tv_card_read(const char *path, uint32_t offset, void *buf, uint32_t length);

/* The directory's entries from index on, as packed records (a kind byte, the
 * size in 32 bits little-endian, a length byte and the name), at most room
 * bytes of them; the bytes written or a negative errno, and *total the
 * number of entries the directory holds. */
int tv_card_list(const char *path, uint32_t index, void *buf, uint32_t room,
		 uint32_t *total);

/* Requests sent and bytes received since the program started, and the read
 * cache's hits and misses, for measuring. */
struct tv_card_stats {
	uint32_t requests, bytes, retries;
	uint32_t cache_hits, cache_misses;
	uint64_t cycles;	/* spent waiting on the service */
	/* by operation, TV_CARD_OP_STAT, _READ, _LIST and _INPUT: requests
	   made, reply bytes and cycles from first try to reply */
	uint32_t op_count[4], op_bytes[4];
	uint64_t op_cycles[4];
	uint32_t stat_hits;	/* STATs answered from the kept answers */
	uint32_t cache_blocks;	/* blocks the cache holds */
};
/* Write "TVF <opens> <hits> <misses> <bytes fetched> <path>" for each file
   whose counts changed since the last call, ending each line with end_line
   (the profiler's, which paces its output). */
void tv_card_report_files(void (*end_line)(void));
#define TV_CARD_OP_STAT 0
#define TV_CARD_OP_READ 1
#define TV_CARD_OP_LIST 2
#define TV_CARD_OP_INPUT 3

/* The keyboard and mouse, from TinyTang's desk (its INPUT request,
   tang_osd_desk.h): movement and wheel since the last call, the buttons
   (left 1, right 2, middle 4) and the HID boot keyboard report as they are
   now.  0, or -EIO when no answer came. */
struct tv_card_input {
	int16_t dx, dy, wheel;
	uint8_t buttons, mods, keys[6];
};
int tv_card_input(struct tv_card_input *in);
void tv_card_get_stats(struct tv_card_stats *stats);

#endif
