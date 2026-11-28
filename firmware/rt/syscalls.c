/* SPDX-License-Identifier: GPL-3.0-only
 *
 * From TinyNES f0f8501 firmware/rt/syscalls.c. The newlib system calls for
 * runtime programs: standard output and error go to the UART (\n sent as
 * \r\n), standard input reads it, the heap runs from _end to the block RAM
 * at the top of the DDR3, time is the core cycle counter. There are no files
 * or directories but those under /card/, which card.c reads from the SD
 * card through TinyTang's file service (PROT-005), and those under /ram/,
 * which ramfs.c keeps in the heap (files.h). _exit and traps report on the
 * UART and restart the boot ROM, which waits for the next program.
 */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

#include "files.h"
#include "tinyvcmi.h"
#include "uart.h"

#undef errno
extern int errno;

extern char _end[], __heap_end[];

void tv_rt_reboot(void) __attribute__((noreturn));

static int is_ram_fd(int fd)
{
	return fd >= TV_RAM_FD0 && fd < TV_RAM_FD0 + TV_RAM_FDS;
}

int _close(int fd);
int _fstat(int fd, struct stat *st);
int _getpid(void);
int _gettimeofday(struct timeval *tv, void *tz);
int _isatty(int fd);
int _kill(int pid, int sig);
int _lseek(int fd, int offset, int whence);
int _open(const char *name, int flags, int mode);
int _read(int fd, char *buf, int len);
int _stat(const char *name, struct stat *st);
void *_sbrk(ptrdiff_t increment);
int _write(int fd, const char *buf, int len);
void _exit(int code) __attribute__((noreturn));

int _write(int fd, const char *buf, int len)
{
	if (is_ram_fd(fd))
		return tv_ram_write(fd, buf, len);
	if (fd >= 3) {
		errno = EROFS;	/* the card's files */
		return -1;
	}
	if (fd != 1 && fd != 2) {
		errno = EBADF;
		return -1;
	}
	for (int i = 0; i < len; i++) {
		if (buf[i] == '\n')
			tv_put_char('\r');
		tv_put_char(buf[i]);
	}
	return len;
}

/* Blocks for the first byte, then takes what has already arrived. */
int _read(int fd, char *buf, int len)
{
	int count = 0;
	uint32_t value;

	if (is_ram_fd(fd))
		return tv_ram_read(fd, buf, len);
	if (fd >= 3)
		return tv_rt_file_read(fd, buf, len);
	if (fd != 0) {
		errno = EBADF;
		return -1;
	}
	while (count < len) {
		value = TV_UART_RX;
		if (value & TV_UART_RX_VALID)
			buf[count++] = (char)value;
		else if (count)
			break;
	}
	return count;
}

void *_sbrk(ptrdiff_t increment)
{
	static char *brk = _end;
	char *old = brk;

	if (increment > __heap_end - brk || increment < _end - brk) {
		errno = ENOMEM;
		return (void *)-1;
	}
	brk += increment;
	return old;
}

int _close(int fd)
{
	if (is_ram_fd(fd))
		return tv_ram_close(fd);
	if (fd >= 3)
		return tv_rt_file_close(fd);
	errno = EBADF;
	return -1;
}

int _fstat(int fd, struct stat *st)
{
	if (is_ram_fd(fd))
		return tv_ram_fstat(fd, st);
	if (fd >= 3)
		return tv_rt_file_fstat(fd, st);
	if (fd < 0) {
		errno = EBADF;
		return -1;
	}
	st->st_mode = S_IFCHR;
	return 0;
}

int _isatty(int fd)
{
	return fd >= 0 && fd <= 2;
}

int _lseek(int fd, int offset, int whence)
{
	if (is_ram_fd(fd))
		return tv_ram_lseek(fd, offset, whence);
	if (fd >= 3)
		return tv_rt_file_lseek(fd, offset, whence);
	errno = ESPIPE;
	return -1;
}

/* Only /card/ and /ram/ have files; see card.c and ramfs.c. */
int _open(const char *name, int flags, int mode)
{
	(void)mode;
	if (tv_ram_path(name))
		return tv_ram_open(name, flags);
	return tv_rt_file_open(name, flags);
}

int _stat(const char *name, struct stat *st)
{
	if (tv_ram_path(name))
		return tv_ram_stat(name, st);
	return tv_rt_file_stat(name, st);
}

/* The card is read-only: what changes a file or directory works in /ram
   only, and anywhere else fails with EROFS, or ENOENT outside both trees. */
static int read_only(const char *name)
{
	struct stat st;
	errno = tv_rt_file_stat(name, &st) == 0 ? EROFS : ENOENT;
	return -1;
}

int mkdir(const char *name, mode_t mode)
{
	(void)mode;
	if (tv_ram_path(name))
		return tv_ram_mkdir(name);
	if (tv_rt_file_stat(name, &(struct stat){ 0 }) == 0) {
		errno = EEXIST;
		return -1;
	}
	errno = strncmp(name, "/card/", 6) == 0 ? EROFS : ENOENT;
	return -1;
}

int rmdir(const char *name)
{
	return tv_ram_path(name) ? tv_ram_rmdir(name) : read_only(name);
}

int _unlink(const char *name)
{
	return tv_ram_path(name) ? tv_ram_unlink(name) : read_only(name);
}

int _link(const char *from, const char *to)
{
	(void)from;
	(void)to;
	errno = EMLINK;
	return -1;
}

int rename(const char *from, const char *to)
{
	if (tv_ram_path(from) && tv_ram_path(to))
		return tv_ram_rename(from, to);
	if (tv_ram_path(from) || tv_ram_path(to)) {
		errno = EXDEV;
		return -1;
	}
	return read_only(from);
}

int ftruncate(int fd, off_t length)
{
	if (is_ram_fd(fd))
		return tv_ram_ftruncate(fd, length);
	errno = fd >= 3 ? EROFS : EINVAL;
	return -1;
}

int truncate(const char *name, off_t length)
{
	if (!tv_ram_path(name))
		return read_only(name);
	int fd = tv_ram_open(name, O_WRONLY);
	if (fd < 0)
		return -1;
	int rc = tv_ram_ftruncate(fd, length);
	tv_ram_close(fd);
	return rc;
}

int fsync(int fd)
{
	(void)fd;
	return 0;
}

DIR *opendir(const char *name)
{
	if (tv_ram_path(name))
		return tv_ram_opendir(name);
	return tv_rt_opendir(name);
}

struct dirent *readdir(DIR *dir)
{
	return dir->ram ? tv_ram_readdir(dir) : tv_rt_readdir(dir);
}

int closedir(DIR *dir)
{
	return dir->ram ? tv_ram_closedir(dir) : tv_rt_closedir(dir);
}

int _getpid(void)
{
	return 1;
}

int _kill(int pid, int sig)
{
	(void)pid;
	(void)sig;
	errno = EINVAL;
	return -1;
}

int _gettimeofday(struct timeval *tv, void *tz)
{
	uint64_t cycles = tv_cycles64();

	(void)tz;
	if (tv) {
		tv->tv_sec = (time_t)(cycles / TV_CORE_HZ);
		tv->tv_usec = (suseconds_t)(cycles % TV_CORE_HZ /
					    (TV_CORE_HZ / 1000000));
	}
	return 0;
}

void _exit(int code)
{
	tv_put_str("TinyVCMI EXIT ");
	if (code < 0) {
		tv_put_char('-');
		tv_put_dec(-(uint32_t)code);
	} else {
		tv_put_dec((uint32_t)code);
	}
	tv_put_str("\r\n");
	tv_wait_tx_idle();
	tv_rt_reboot();
}
