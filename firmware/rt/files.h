/* SPDX-License-Identifier: GPL-3.0-only
 *
 * The runtime's two file trees, private to firmware/rt: /card, read from the
 * SD card through TinyTang's card file service (card.c, PROT-005), and /ram,
 * files and directories held in the DDR3 heap until power-off (ramfs.c).
 * syscalls.c hands each call to one of them by its path or descriptor:
 * descriptors 3 to 34 are the card's, TV_RAM_FD0 and up the RAM's.
 */
#ifndef TINYVCMI_RT_FILES_H
#define TINYVCMI_RT_FILES_H

#include <dirent.h>
#include <stdint.h>
#include <sys/stat.h>

#define TV_PATH_MAX 192
#define TV_RAM_FD0  64
#define TV_RAM_FDS  32

struct ram_node;

/* DIR: a listing of either tree. */
struct tv_dir {
	int ram;		/* 1: a /ram directory, 0: the card's */
	/* the card's: its path and the current page of TVF1 listing */
	char path[TV_PATH_MAX];
	uint32_t index, total, at, length;
	uint8_t page[4096];
	/* the RAM's: the directory and the next entry to return */
	struct ram_node *node;
	uint32_t next;
	struct dirent entry;
};

/* card.c */
int tv_rt_file_open(const char *name, int flags);
int tv_rt_file_read(int fd, char *buf, int len);
int tv_rt_file_lseek(int fd, int offset, int whence);
int tv_rt_file_close(int fd);
int tv_rt_file_fstat(int fd, struct stat *st);
int tv_rt_file_stat(const char *name, struct stat *st);
DIR *tv_rt_opendir(const char *name);
struct dirent *tv_rt_readdir(DIR *dir);
int tv_rt_closedir(DIR *dir);

/* ramfs.c */
int tv_ram_path(const char *name);	/* 1 if name is /ram or under it */
int tv_ram_open(const char *name, int flags);
int tv_ram_read(int fd, char *buf, int len);
int tv_ram_write(int fd, const char *buf, int len);
int tv_ram_lseek(int fd, int offset, int whence);
int tv_ram_close(int fd);
int tv_ram_fstat(int fd, struct stat *st);
int tv_ram_ftruncate(int fd, off_t length);
int tv_ram_stat(const char *name, struct stat *st);
int tv_ram_mkdir(const char *name);
int tv_ram_rmdir(const char *name);
int tv_ram_unlink(const char *name);
int tv_ram_rename(const char *from, const char *to);
DIR *tv_ram_opendir(const char *name);
struct dirent *tv_ram_readdir(DIR *dir);
int tv_ram_closedir(DIR *dir);

#endif
