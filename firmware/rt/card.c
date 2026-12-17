/* SPDX-License-Identifier: GPL-3.0-only
 *
 * The SD card, read through TinyTang's card file service (PROT-004), and the
 * file and directory calls syscalls.c hands it for paths under /card/.
 *
 * A request is one line on the UART,
 *
 *   TinyVCMI FILE READ <address> <room> <offset> <length> <path>
 *   TinyVCMI FILE STAT <address> <room> <path>
 *   TinyVCMI FILE LIST <address> <room> <index> <path>
 *
 * and TinyTang, which runs the program with ae350run and owns the card,
 * answers by pushing a "TVF1" reply to <address> in the boot ROM's load
 * protocol (tinyvcmi.h, firmware/boot/load.c): a 24-byte header, 8 KiB
 * blocks each with its CRC-32, ACK or NAK for each, and a final ACK once the
 * whole image checks.  The receiver here is that protocol's, written again
 * for a running program: it takes the image into a buffer and returns
 * instead of jumping to it, and it checks the reply lands where it asked.
 * The reply: "TVF1", status, size, count, then count bytes (see TinyTang's
 * ports/bl616/tang_fpga_uart.c, ae350_file_service).
 *
 * Reads go through a cache of 64 KiB blocks in the DDR3, because a request
 * costs a round trip and the link moves about 187 KB/s at 2 Mbaud: VCMI
 * reads its archives' tables and then small entries, often from the same
 * blocks.  Nothing is written to the card; opening for writing fails with
 * EROFS.
 */
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "files.h"
#include "tinyvcmi.h"
#include "tv_profile.h"
#include "tv_card.h"
#include "uart.h"

#define TVF1         0x31465654u /* "TVF1" */
#define REPLY_HEADER 16u
#define BYTE_TIMEOUT (TV_CORE_HZ / 10)
#define REPLY_WAIT   ((uint64_t)TV_CORE_HZ * 4u) /* for the reply to start */
#define QUIET_CYCLES (TV_CORE_HZ / 100)
#define TRIES        3
/* How many times one block of an image is asked for again before the image is
   abandoned.  Without this the block loop below had no exit: a sender that
   stopped (the link dropped, or TinyTang's file service gave up) left the
   caller spinning in the UART poll for the rest of the session, and the game
   thread that asked never returned -- the screen froze with the mouse still
   moving, because the present thread is a different one. */
#define BLOCK_TRIES  3

/* ------------------------------------------------------------ the receiver */

static uint32_t crc32_byte(uint32_t crc, uint8_t byte)
{
	crc ^= byte;
	for (int k = 0; k < 8; k++)
		crc = (crc >> 1) ^ (0xedb88320u & -(crc & 1));
	return crc;
}

static int get_byte(uint32_t timeout)
{
	uint32_t start = tv_cycles();

	do {
		uint32_t value = TV_UART_RX;
		if (value & TV_UART_RX_VALID)
			return (int)(value & 0xff);
	} while (tv_cycles() - start < timeout);
	return -1;
}

static int get_bytes(uint8_t *dst, uint32_t count, uint32_t *crc)
{
	while (count--) {
		int byte = get_byte(BYTE_TIMEOUT);
		if (byte < 0)
			return -1;
		*dst++ = (uint8_t)byte;
		*crc = crc32_byte(*crc, (uint8_t)byte);
	}
	return 0;
}

static int get_word(uint32_t *word, uint32_t *crc)
{
	uint8_t b[4];

	if (get_bytes(b, 4, crc))
		return -1;
	*word = (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 |
		(uint32_t)b[3] << 24;
	return 0;
}

static void rx_clear(void)
{
	TV_UART_STATUS = TV_UART_RX_OVERRUN | TV_UART_RX_FRAME;
}

static void nak(char reason)
{
	uint32_t begin = tv_cycles();
	uint32_t start = begin;

	/* Quiet, not silent forever: a link that keeps delivering bytes must not
	   hold this here, so the wait for quiet is itself capped. */
	while (tv_cycles() - start < QUIET_CYCLES &&
	       tv_cycles() - begin < 10u * QUIET_CYCLES)
		if (TV_UART_RX & TV_UART_RX_VALID)
			start = tv_cycles();
	rx_clear();
	tv_put_char((char)TV_LOAD_NAK);
	tv_put_char(reason);
}

/* Wait up to REPLY_WAIT for an image addressed to dst of at most room
 * bytes and receive it; its length, or -1.  The sender's text (TinyTang
 * echoes nothing, but a stray line is harmless) is skipped while hunting
 * for the magic. */
static int receive(uint8_t *dst, uint32_t room)
{
	uint64_t start = tv_cycles64();
	uint32_t window = 0;

	for (;;) {
		uint32_t value = TV_UART_RX;

		if (tv_cycles64() - start > REPLY_WAIT)
			return -1;
		if (!(value & TV_UART_RX_VALID))
			continue;
		window = window >> 8 | (value & 0xff) << 24;
		if (window == TV_LOAD_MAGIC)
			break;
	}
	rx_clear();

	uint32_t header[6], crc = ~0u, unused = 0;
	for (int i = 0; i < 4; i++)
		crc = crc32_byte(crc, (uint8_t)(TV_LOAD_MAGIC >> (8 * i)));
	for (int i = 1; i < 5; i++)
		if (get_word(&header[i], &crc)) {
			nak(TV_LOAD_TIMEOUT);
			return -1;
		}
	if (get_word(&header[5], &unused)) {
		nak(TV_LOAD_TIMEOUT);
		return -1;
	}
	if (~crc != header[5]) {
		nak(TV_LOAD_HEADER_CRC);
		return -1;
	}
	const uint32_t address = header[1], length = header[2];
	if (address != (uint32_t)(uintptr_t)dst || length == 0 || length > room) {
		nak(TV_LOAD_ADDRESS);
		return -1;
	}
	tv_put_char((char)TV_LOAD_ACK);

	int block_tries = 0;

	for (uint32_t done = 0; done < length;) {
		uint32_t count = length - done, block_crc;
		uint8_t *p = dst + done;
		int first;

		if (count > TV_LOAD_BLOCK_BYTES)
			count = TV_LOAD_BLOCK_BYTES;
		first = get_byte(2u * TV_CORE_HZ);
		if (first < 0)
			return -1;
		*p = (uint8_t)first;
		crc = crc32_byte(~0u, (uint8_t)first);
		if (get_bytes(p + 1, count - 1, &crc) ||
		    get_word(&block_crc, &unused)) {
			/* Bounded: a block that never arrives ends the image, and
			   request() retries the whole request a bounded number of
			   times.  Ending here is what the other refusals above and
			   below already do. */
			if (++block_tries > BLOCK_TRIES)
				return -1;
			nak(TV_LOAD_TIMEOUT);
			continue;
		}
		if (TV_UART_STATUS & TV_UART_RX_OVERRUN) {
			if (++block_tries > BLOCK_TRIES)
				return -1;
			nak(TV_LOAD_OVERRUN);
			continue;
		}
		if (~crc != block_crc) {
			if (++block_tries > BLOCK_TRIES)
				return -1;
			nak(TV_LOAD_BLOCK_CRC);
			continue;
		}
		tv_put_char((char)TV_LOAD_ACK);
		done += count;
		block_tries = 0;
	}

	/* The CPU wrote every byte itself, so the cache holds them. */
	crc = ~0u;
	for (uint32_t i = 0; i < length; i++)
		crc = crc32_byte(crc, dst[i]);
	if (~crc != header[4]) {
		nak(TV_LOAD_IMAGE_CRC);
		return -1;
	}
	tv_put_char((char)TV_LOAD_ACK);
	return (int)length;
}

/* ------------------------------------------------------------ the requests */

static uint8_t reply_buf[REPLY_HEADER + TV_CARD_READ_MAX] __attribute__((aligned(64)));
static struct tv_card_stats stats;

static uint32_t le32(const uint8_t *p)
{
	return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 |
	       (uint32_t)p[3] << 24;
}

/* Send "TinyVCMI FILE <op> <address> <room> <nums...> <path>" and take the
 * reply into reply_buf; the reply's status, or -EIO if none came.  READ and
 * LIST replies carry count bytes after the header; a STAT reply is the
 * header alone, its count the entry's kind. */
static int request(const char *op, const uint32_t *nums, int n,
		   const char *path, uint32_t room, uint32_t *size,
		   uint32_t *count)
{
	const int has_body = strcmp(op, "STAT") != 0;
	const int kind = op[0] == 'S' ? TV_CARD_OP_STAT : op[0] == 'R' ? TV_CARD_OP_READ :
			 op[0] == 'I' ? TV_CARD_OP_INPUT : TV_CARD_OP_LIST;

	uint64_t t0 = tv_cycles64();
	struct tv_prof_span span;

	tv_prof_span_begin(&span);
	/* The profiler (profile.c) writes nothing between the request's
	   first byte and the reply's last. */
	tv_rt_quiet = 1;
	fflush(stdout);
	fflush(stderr);
	tv_wait_tx_idle();
	for (int attempt = 0; attempt < TRIES; attempt++) {
		rx_clear();
		/* The request must be a line of its own: TinyTang looks for it
		 * at a line's start.  The text before it may have left one open
		 * -- VCMI's log sends its colour reset after the newline, and a
		 * request behind that was printed as text, went unanswered and
		 * stopped the game for REPLY_WAIT -- and a retry ends whatever
		 * part of the last request arrived. */
		if (attempt)
			stats.retries++;
		if (attempt || tv_uart_line_open)
			tv_put_str("\r\n");
		tv_put_str("TinyVCMI FILE ");
		tv_put_str(op);
		tv_put_char(' ');
		tv_put_hex((uint32_t)(uintptr_t)reply_buf);
		tv_put_char(' ');
		tv_put_hex(room);
		for (int i = 0; i < n; i++) {
			tv_put_char(' ');
			tv_put_hex(nums[i]);
		}
		tv_put_char(' ');
		tv_put_str(path);
		tv_put_str("\r\n");
		stats.requests++;
		int got = receive(reply_buf, room);
		if (got < (int)REPLY_HEADER || le32(reply_buf) != TVF1)
			continue;
		tv_uart_line_open = 0;	/* the last byte out was an ACK */
		int status = (int)le32(reply_buf + 4);
		*size = le32(reply_buf + 8);
		*count = le32(reply_buf + 12);
		if (status == 0 &&
		    (uint32_t)got != REPLY_HEADER + (has_body ? *count : 0u))
			continue;
		stats.bytes += (uint32_t)got;
		stats.cycles += tv_cycles64() - t0;
		stats.op_count[kind]++;
		stats.op_bytes[kind] += (uint32_t)got;
		stats.op_cycles[kind] += tv_cycles64() - t0;
		tv_rt_quiet = 0;
		if (kind != TV_CARD_OP_INPUT)	/* one a frame */
			tv_prof_span_end(&span, op);
		return status;
	}
	stats.cycles += tv_cycles64() - t0;
	stats.op_count[kind]++;
	stats.op_cycles[kind] += tv_cycles64() - t0;
	tv_rt_quiet = 0;
	return -EIO;
}

int tv_card_stat(const char *path, uint32_t *size, int *kind)
{
	uint32_t s = 0, c = 0;
	int rc = request("STAT", NULL, 0, path, REPLY_HEADER, &s, &c);

	if (rc == 0) {
		*size = s;
		*kind = (int)c;
	}
	return rc;
}

int tv_card_read(const char *path, uint32_t offset, void *buf, uint32_t length)
{
	uint32_t size = 0, count = 0, nums[2];
	int rc;

	if (length > TV_CARD_READ_MAX)
		length = TV_CARD_READ_MAX;
	nums[0] = offset;
	nums[1] = length;
	rc = request("READ", nums, 2, path, REPLY_HEADER + length, &size, &count);
	if (rc != 0)
		return rc;
	memcpy(buf, reply_buf + REPLY_HEADER, count);
	return (int)count;
}

int tv_card_list(const char *path, uint32_t index, void *buf, uint32_t room,
		 uint32_t *total)
{
	uint32_t size = 0, count = 0;
	int rc;

	if (room > TV_CARD_READ_MAX)
		room = TV_CARD_READ_MAX;
	rc = request("LIST", &index, 1, path, REPLY_HEADER + room, &size, &count);
	if (rc != 0)
		return rc;
	memcpy(buf, reply_buf + REPLY_HEADER, count);
	*total = size;
	return (int)count;
}

/* The reply is 16 bytes: dx, dy and wheel as little-endian 16-bit, the
   buttons, the modifiers, the six usage codes, two spare.  No path: the
   request ends in a space, which TinyTang's parse ignores. */
int tv_card_input(struct tv_card_input *in)
{
	uint32_t size = 0, count = 0;
	int rc = request("INPUT", NULL, 0, "", REPLY_HEADER + 16u, &size, &count);
	const uint8_t *p = reply_buf + REPLY_HEADER;

	if (rc != 0)
		return rc;
	if (count < 16u)
		return -EIO;
	in->dx = (int16_t)(p[0] | p[1] << 8);
	in->dy = (int16_t)(p[2] | p[3] << 8);
	in->wheel = (int16_t)(p[4] | p[5] << 8);
	in->buttons = p[6];
	in->mods = p[7];
	memcpy(in->keys, p + 8, 6);
	return 0;
}

/* ------------------------------------------------------------- the cache */

/*
 * Every path the program names on the card gets an entry: a stable id for
 * its blocks in the cache, however often it is opened again, its STAT
 * answer, kept since nothing on the card changes, and the counts the
 * profiler reports (tv_card_report_files).  Entries are never freed.
 *
 * Blocks of BLOCK bytes are kept up to MAX_SLOTS (384 MiB of the DDR3),
 * allocated as they are first needed and found through a hash of (id,
 * block); when the cache is full, or the heap has no block to give, the
 * least recently used one is taken.  Entry 52 measured the old cache, 64
 * blocks keyed by each open rather than each file, at 4,527 READs (253 MB)
 * and 5,294 STATs (98 s) for VCMI's start and a map's first turns.
 *
 * Nothing here yields, and the profiler's interrupt only reads entries a
 * finished insert has linked in, so no lock is needed.
 */
#define BLOCK      TV_CARD_READ_MAX
#ifndef TV_CARD_MAX_SLOTS
#define TV_CARD_MAX_SLOTS 6144u	/* 384 MiB; card_test builds with 2 to evict */
#endif
#define MAX_SLOTS  TV_CARD_MAX_SLOTS
#define SLOT_HASH  8192u
#define PATH_HASH  4096u
#define PATH_MAX_  TV_PATH_MAX
#define STAT_NONE  1		/* no STAT answer kept yet */

struct entry {
	struct entry *chain;	/* in its path_heads bucket */
	struct entry *next;	/* every entry, oldest first */
	uint32_t hash, id;
	int status;		/* a kept STAT answer: 0 or -errno, else STAT_NONE */
	uint32_t size;
	int kind;
	uint32_t opens, hits, misses, fetched;
	uint32_t shown_opens, shown_hits, shown_misses;
	char path[];
};

struct file {
	struct entry *e;
	uint32_t pos;
	int used;
};

struct slot {
	uint32_t id, block, length, age;
	int32_t chain;		/* next slot in its slot_heads bucket, or -1 */
	uint8_t *data;
};

static struct file files[32];
static struct entry *path_heads[PATH_HASH];
static struct entry *volatile entries_first;
static struct entry *entries_last;
static uint32_t next_id = 1, clock_;
static struct slot *slots;
static int32_t *slot_heads;
static uint32_t slots_used;

static uint32_t hash_path(const char *path)
{
	uint32_t h = 2166136261u;
	while (*path)
		h = (h ^ (uint8_t)*path++) * 16777619u;
	return h;
}

/* The entry for a path the service names, made on first use; NULL only if
 * the heap is exhausted. */
static struct entry *entry_of(const char *path)
{
	uint32_t h = hash_path(path);
	struct entry **head = &path_heads[h & (PATH_HASH - 1)];
	for (struct entry *e = *head; e; e = e->chain)
		if (e->hash == h && strcmp(e->path, path) == 0)
			return e;
	size_t n = strlen(path);
	struct entry *e = calloc(1, sizeof *e + n + 1);
	if (!e)
		return NULL;
	memcpy(e->path, path, n + 1);
	e->hash = h;
	e->id = next_id++;
	e->status = STAT_NONE;
	e->chain = *head;
	*head = e;
	/* linked last, once whole, for the profiler's interrupt to walk */
	if (entries_last)
		entries_last->next = e;
	else
		entries_first = e;
	entries_last = e;
	return e;
}

/* tv_card_stat for a path, asked of the card once: its answer, a missing
 * file included, is kept; a failed exchange (-EIO) is not. */
static int stat_cached(const char *path, uint32_t *size, int *kind)
{
	struct entry *e = entry_of(path);
	if (!e)
		return tv_card_stat(path, size, kind);
	if (e->status == STAT_NONE) {
		uint32_t s = 0;
		int k = 0;
		int rc = tv_card_stat(path, &s, &k);
		if (rc == -EIO)
			return rc;
		e->status = rc;
		e->size = s;
		e->kind = k;
	} else {
		stats.stat_hits++;
	}
	if (e->status == 0) {
		*size = e->size;
		*kind = e->kind;
	}
	return e->status;
}

static uint32_t slot_bucket(uint32_t id, uint32_t block)
{
	return ((id * 2654435761u) ^ (block * 40503u)) & (SLOT_HASH - 1);
}

static void slot_unlink(int32_t i)
{
	int32_t *link = &slot_heads[slot_bucket(slots[i].id, slots[i].block)];
	while (*link != i)
		link = &slots[*link].chain;
	*link = slots[i].chain;
}

/* The cached block of a file, read from the card on a miss; NULL on error. */
static struct slot *block_of(struct entry *e, uint32_t block)
{
	if (!slots) {
		slots = calloc(MAX_SLOTS, sizeof *slots);
		slot_heads = malloc(SLOT_HASH * sizeof *slot_heads);
		if (!slots || !slot_heads)
			return NULL;
		for (uint32_t i = 0; i < SLOT_HASH; i++)
			slot_heads[i] = -1;
	}
	uint32_t bucket = slot_bucket(e->id, block);
	for (int32_t i = slot_heads[bucket]; i >= 0; i = slots[i].chain)
		if (slots[i].id == e->id && slots[i].block == block) {
			slots[i].age = ++clock_;
			stats.cache_hits++;
			e->hits++;
			return &slots[i];
		}
	stats.cache_misses++;
	e->misses++;

	int32_t v = -1;
	if (slots_used < MAX_SLOTS) {
		uint8_t *data = malloc(BLOCK);
		if (data) {
			v = (int32_t)slots_used++;
			slots[v].data = data;
		}
	}
	if (v < 0) {
		/* full, or no memory for another: the least recently used */
		if (!slots_used)
			return NULL;
		v = 0;
		for (uint32_t i = 1; i < slots_used; i++)
			if (slots[i].age < slots[v].age)
				v = (int32_t)i;
		if (slots[v].id)
			slot_unlink(v);
		slots[v].id = 0;
	}
	struct slot *s = &slots[v];
	int got = tv_card_read(e->path, block * BLOCK, s->data, BLOCK);
	if (got < 0) {
		s->id = 0;
		s->age = 0;
		s->chain = -1;
		return NULL;
	}
	e->fetched += (uint32_t)got;
	s->id = e->id;
	s->block = block;
	s->length = (uint32_t)got;
	s->age = ++clock_;
	s->chain = slot_heads[bucket];
	slot_heads[bucket] = v;
	return s;
}

void tv_card_report_files(void (*end_line)(void))
{
	for (struct entry *e = entries_first; e; e = e->next) {
		if (e->opens == e->shown_opens && e->hits == e->shown_hits &&
		    e->misses == e->shown_misses)
			continue;
		/* TVF <opens> <block hits> <block misses> <bytes fetched> <path>,
		   counts since the start, in decimal */
		tv_put_str("TVF ");
		tv_put_dec(e->opens);
		tv_put_char(' ');
		tv_put_dec(e->hits);
		tv_put_char(' ');
		tv_put_dec(e->misses);
		tv_put_char(' ');
		tv_put_dec(e->fetched);
		tv_put_char(' ');
		tv_put_str(e->path);
		end_line();
		e->shown_opens = e->opens;
		e->shown_hits = e->hits;
		e->shown_misses = e->misses;
	}
}

/* The service's path for a name under /card, "/card" itself being its root
 * (the empty path); NULL for any other name. */
static const char *card_path(const char *name)
{
	if (strcmp(name, "/card") == 0)
		return "";
	return strncmp(name, "/card/", 6) == 0 ? name + 6 : NULL;
}

/* fds 3 and up are files on the card, files[fd - 3]. */
static struct file *file_of(int fd)
{
	if (fd < 3 || fd >= 3 + (int)(sizeof files / sizeof files[0]) ||
	    !files[fd - 3].used) {
		errno = EBADF;
		return NULL;
	}
	return &files[fd - 3];
}

static int fail(int rc)
{
	errno = rc < 0 ? -rc : EIO;
	return -1;
}

int tv_rt_file_open(const char *name, int flags)
{
	const char *path = card_path(name);
	uint32_t size;
	int kind, rc;

	if (!path) {
		errno = ENOENT;
		return -1;
	}
	if ((flags & O_ACCMODE) != O_RDONLY || (flags & (O_CREAT | O_TRUNC))) {
		errno = EROFS;
		return -1;
	}
	if (strlen(path) >= PATH_MAX_) {
		errno = ENAMETOOLONG;
		return -1;
	}
	rc = stat_cached(path, &size, &kind);
	if (rc)
		return fail(rc);
	if (kind != TV_CARD_KIND_FILE) {
		errno = EISDIR;
		return -1;
	}
	struct entry *e = entry_of(path);
	if (!e) {
		errno = ENOMEM;
		return -1;
	}
	for (int i = 0; i < (int)(sizeof files / sizeof files[0]); i++)
		if (!files[i].used) {
			struct file *f = &files[i];
			f->e = e;
			f->pos = 0;
			f->used = 1;
			e->opens++;
			return 3 + i;
		}
	errno = EMFILE;
	return -1;
}

int tv_rt_file_read(int fd, char *buf, int len)
{
	struct file *f = file_of(fd);
	int done = 0;

	if (!f)
		return -1;
	while (len > 0 && f->pos < f->e->size) {
		uint32_t block = f->pos / BLOCK, at = f->pos % BLOCK;
		struct slot *s = block_of(f->e, block);
		if (!s)
			return done ? done : fail(-EIO);
		if (at >= s->length)
			break;
		uint32_t n = s->length - at;
		if (n > (uint32_t)len)
			n = (uint32_t)len;
		if (n > f->e->size - f->pos)
			n = f->e->size - f->pos;
		memcpy(buf + done, s->data + at, n);
		done += (int)n;
		len -= (int)n;
		f->pos += n;
	}
	return done;
}

int tv_rt_file_lseek(int fd, int offset, int whence)
{
	struct file *f = file_of(fd);
	int64_t at;

	if (!f)
		return -1;
	at = whence == SEEK_SET ? offset :
	     whence == SEEK_CUR ? (int64_t)f->pos + offset :
	     whence == SEEK_END ? (int64_t)f->e->size + offset : -1;
	if (at < 0 || at > 0x7fffffff) {
		errno = EINVAL;
		return -1;
	}
	f->pos = (uint32_t)at;
	return (int)at;
}

int tv_rt_file_close(int fd)
{
	struct file *f = file_of(fd);

	if (!f)
		return -1;
	/* its blocks stay cached under its entry's id */
	f->used = 0;
	return 0;
}

static void fill_stat(struct stat *st, uint32_t size, int kind)
{
	memset(st, 0, sizeof *st);
	st->st_mode = kind == TV_CARD_KIND_DIR ? (S_IFDIR | 0555) : (S_IFREG | 0444);
	st->st_size = (off_t)size;
	st->st_nlink = 1;
	st->st_blksize = (blksize_t)BLOCK;
}

int tv_rt_file_fstat(int fd, struct stat *st)
{
	struct file *f = file_of(fd);

	if (!f)
		return -1;
	fill_stat(st, f->e->size, TV_CARD_KIND_FILE);
	return 0;
}

int tv_rt_file_stat(const char *name, struct stat *st)
{
	const char *path = card_path(name);
	uint32_t size;
	int kind, rc;

	if (!path) {
		errno = ENOENT;
		return -1;
	}
	if (!*path) {
		fill_stat(st, 0, TV_CARD_KIND_DIR);
		return 0;
	}
	rc = stat_cached(path, &size, &kind);
	if (rc)
		return fail(rc);
	fill_stat(st, size, kind);
	return 0;
}

/* ----------------------------------------------------------- directories */

/* struct tv_dir is files.h's, shared with ramfs.c's /ram listings. */

DIR *tv_rt_opendir(const char *name)
{
	const char *path = card_path(name);
	struct tv_dir *d;
	uint32_t size;
	int kind, rc;

	if (!path) {
		errno = ENOENT;
		return NULL;
	}
	/* "/card/x/" and "/card/x" are the same directory. */
	char clean[PATH_MAX_];
	size_t n = strlen(path);
	if (n >= sizeof clean) {
		errno = ENAMETOOLONG;
		return NULL;
	}
	memcpy(clean, path, n + 1);
	while (n > 0 && clean[n - 1] == '/')
		clean[--n] = '\0';
	if (n > 0) {
		rc = stat_cached(clean, &size, &kind);
		if (rc) {
			fail(rc);
			return NULL;
		}
		if (kind != TV_CARD_KIND_DIR) {
			errno = ENOTDIR;
			return NULL;
		}
	}
	d = calloc(1, sizeof *d);
	if (!d) {
		errno = ENOMEM;
		return NULL;
	}
	/* The empty path is the service's root, /root/media/vcmi. */
	strcpy(d->path, clean);
	return d;
}

struct dirent *tv_rt_readdir(DIR *dir)
{
	struct tv_dir *d = dir;

	if (d->at >= d->length) {
		if (d->length && d->index >= d->total)
			return NULL;
		int got = tv_card_list(d->path, d->index, d->page,
				       sizeof d->page, &d->total);
		if (got <= 0)
			return NULL;
		d->length = (uint32_t)got;
		d->at = 0;
	}
	const uint8_t *r = d->page + d->at;
	uint32_t n = r[5];
	memcpy(d->entry.d_name, r + 6, n);
	d->entry.d_name[n] = '\0';
	d->at += 6 + n;
	d->index++;
	return &d->entry;
}

int tv_rt_closedir(DIR *dir)
{
	free(dir);
	return 0;
}

void tv_card_get_stats(struct tv_card_stats *out)
{
	*out = stats;
	out->cache_blocks = slots_used;
}
