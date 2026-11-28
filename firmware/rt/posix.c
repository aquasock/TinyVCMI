/* SPDX-License-Identifier: GPL-3.0-only
 *
 * POSIX calls newlib leaves out on riscv, for the libraries VCMI links
 * (minizip-ng, Boost.Filesystem), declared by the headers in
 * firmware/rt/include that wrap newlib's.  The only files are the SD card's,
 * read-only, through card.c: nothing on it is a link, and nothing on it can
 * be changed.
 */
#include <errno.h>
#include <sys/stat.h>
#include <sys/utime.h>

int lstat(const char *path, struct stat *buf)
{
	return stat(path, buf);
}

int utime(const char *path, const struct utimbuf *times)
{
	(void)path;
	(void)times;
	errno = EROFS;
	return -1;
}

#include <sys/statvfs.h>

int statvfs(const char *path, struct statvfs *buf)
{
	(void)path;
	(void)buf;
	errno = ENOSYS;
	return -1;
}

int fstatvfs(int fd, struct statvfs *buf)
{
	(void)fd;
	(void)buf;
	errno = ENOSYS;
	return -1;
}

#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "uart.h"

/* One statically linked image: nothing can be loaded. */
void *dlopen(const char *file, int mode)
{
	(void)file;
	(void)mode;
	return NULL;
}

void *dlsym(void *handle, const char *name)
{
	(void)handle;
	(void)name;
	return NULL;
}

int dlclose(void *handle)
{
	(void)handle;
	return 0;
}

char *dlerror(void)
{
	return (char *)"no dynamic loading on the AE350";
}

int dladdr(const void *addr, Dl_info *info)
{
	(void)addr;
	(void)info;
	return 0;
}

/* -fstack-protector: the canary, and the report when one is found broken.
 * The guard is a fixed word; nothing on the AE350 can read it to forge one. */
uintptr_t __stack_chk_guard = 0x5aa5c33cu;

void __stack_chk_fail(void) __attribute__((noreturn));
void __stack_chk_fail(void)
{
	tv_put_str("TinyVCMI STACK SMASHED\r\n");
	abort();
}

#include <string.h>
#include <sys/times.h>
#include <unistd.h>

#include "tinyvcmi.h"

char *getcwd(char *buf, size_t size)
{
	if (!buf || size < 2) {
		errno = buf ? ERANGE : EINVAL;
		return NULL;
	}
	strcpy(buf, "/");
	return buf;
}

ssize_t readlink(const char *path, char *buf, size_t size)
{
	struct stat st;
	(void)buf;
	(void)size;
	if (stat(path, &st) != 0)
		return -1;
	errno = EINVAL;	/* nothing is a link */
	return -1;
}

/* stdio's per-file locks: threads here are cooperative and no stdio call
 * yields (the UART is written by polling), so a call is never interleaved
 * with another and there is nothing to lock. */
void flockfile(FILE *f)
{
	(void)f;
}

void funlockfile(FILE *f)
{
	(void)f;
}

/* clock() and times(): the core's cycle count, all of it user time, in
 * newlib's ticks (CLOCKS_PER_SEC). */
clock_t _times(struct tms *t)
{
	clock_t ticks = (clock_t)(tv_cycles64() / (TV_CORE_HZ / CLOCKS_PER_SEC));
	if (t) {
		t->tms_utime = ticks;
		t->tms_stime = 0;
		t->tms_cutime = 0;
		t->tms_cstime = 0;
	}
	return ticks;
}
