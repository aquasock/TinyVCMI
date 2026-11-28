/* SPDX-License-Identifier: GPL-3.0-only
 *
 * Host test of firmware/rt/ramfs.c, the runtime's /ram tree: built natively
 * and run by tests/host/run.sh.  Prints each wrong result and ends with
 * "ramfs: N checks, M wrong".
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "files.h"

static int checks, wrong;

#define CHECK(cond) do { checks++; if (!(cond)) { wrong++; \
	printf("WRONG line %d: %s (errno %d)\n", __LINE__, #cond, errno); } } while (0)

static int names(const char *dir, char *out, size_t room)
{
	DIR *d = tv_ram_opendir(dir);
	struct dirent *e;
	int n = 0;
	out[0] = '\0';
	if (!d)
		return -1;
	while ((e = tv_ram_readdir(d))) {
		strncat(out, e->d_name, room - strlen(out) - 2);
		strcat(out, " ");
		n++;
	}
	tv_ram_closedir(d);
	return n;
}

int main(void)
{
	struct stat st;
	char buf[256], list[512];
	int fd, fd2;

	/* the paths it owns */
	CHECK(tv_ram_path("/ram") && tv_ram_path("/ram/") && tv_ram_path("/ram/x"));
	CHECK(!tv_ram_path("/rams") && !tv_ram_path("/card/x") && !tv_ram_path("ram/x"));

	/* /ram is there, and is a directory */
	CHECK(tv_ram_stat("/ram", &st) == 0 && S_ISDIR(st.st_mode));
	CHECK(tv_ram_mkdir("/ram") == -1 && errno == EEXIST);

	/* directories, nested, with the forms of path a library makes */
	CHECK(tv_ram_mkdir("/ram/config") == 0);
	CHECK(tv_ram_mkdir("/ram/config/") == -1 && errno == EEXIST);
	CHECK(tv_ram_mkdir("/ram/a/b") == -1 && errno == ENOENT);
	CHECK(tv_ram_mkdir("/ram/data") == 0 && tv_ram_mkdir("/ram//data/./Saves") == 0);
	CHECK(tv_ram_stat("/ram/data/Saves/", &st) == 0 && S_ISDIR(st.st_mode));
	CHECK(tv_ram_stat("/ram/data/Saves/../../config", &st) == 0 && S_ISDIR(st.st_mode));
	CHECK(tv_ram_stat("/ram/nothing", &st) == -1 && errno == ENOENT);

	/* a file: create, write, read back, append, seek past the end */
	fd = tv_ram_open("/ram/config/settings.json", O_WRONLY | O_CREAT | O_TRUNC);
	CHECK(fd >= TV_RAM_FD0);
	CHECK(tv_ram_write(fd, "{\"a\":1}", 7) == 7);
	CHECK(tv_ram_close(fd) == 0);
	CHECK(tv_ram_stat("/ram/config/settings.json", &st) == 0 && S_ISREG(st.st_mode) && st.st_size == 7);
	fd = tv_ram_open("/ram/config/settings.json", O_RDONLY);
	CHECK(tv_ram_read(fd, buf, sizeof buf) == 7 && memcmp(buf, "{\"a\":1}", 7) == 0);
	CHECK(tv_ram_read(fd, buf, sizeof buf) == 0);
	CHECK(tv_ram_write(fd, "x", 1) == -1 && errno == EBADF);
	CHECK(tv_ram_close(fd) == 0);
	fd = tv_ram_open("/ram/config/settings.json", O_WRONLY | O_APPEND);
	CHECK(tv_ram_write(fd, "!", 1) == 1);
	CHECK(tv_ram_lseek(fd, 10, SEEK_SET) == 10 && tv_ram_write(fd, "z", 1) == 1);
	CHECK(tv_ram_fstat(fd, &st) == 0 && st.st_size == 9);	/* O_APPEND wrote at the end */
	CHECK(tv_ram_close(fd) == 0);
	fd = tv_ram_open("/ram/config/settings.json", O_RDWR);
	CHECK(tv_ram_lseek(fd, 12, SEEK_SET) == 12 && tv_ram_write(fd, "q", 1) == 1);
	CHECK(tv_ram_lseek(fd, 0, SEEK_SET) == 0 && tv_ram_read(fd, buf, sizeof buf) == 13);
	CHECK(memcmp(buf, "{\"a\":1}!z\0\0\0q", 13) == 0);	/* the gap reads as zeros */
	CHECK(tv_ram_ftruncate(fd, 4) == 0 && tv_ram_fstat(fd, &st) == 0 && st.st_size == 4);
	/* bytes cut off and then reached again read as zeros, not as before */
	CHECK(tv_ram_lseek(fd, 8, SEEK_SET) == 8 && tv_ram_write(fd, "w", 1) == 1);
	CHECK(tv_ram_lseek(fd, 0, SEEK_SET) == 0 && tv_ram_read(fd, buf, sizeof buf) == 9);
	CHECK(memcmp(buf, "{\"a\"\0\0\0\0w", 9) == 0);
	CHECK(tv_ram_ftruncate(fd, 4) == 0);
	CHECK(tv_ram_close(fd) == 0);
	CHECK(tv_ram_close(fd) == -1 && errno == EBADF);

	/* O_EXCL, O_TRUNC, a directory opened for writing, a missing file */
	CHECK(tv_ram_open("/ram/config/settings.json", O_WRONLY | O_CREAT | O_EXCL) == -1 && errno == EEXIST);
	CHECK(tv_ram_open("/ram/config", O_WRONLY) == -1 && errno == EISDIR);
	CHECK(tv_ram_open("/ram/config/none", O_RDONLY) == -1 && errno == ENOENT);
	CHECK(tv_ram_open("/ram/none/x", O_WRONLY | O_CREAT) == -1 && errno == ENOENT);
	fd = tv_ram_open("/ram/config/settings.json", O_WRONLY | O_TRUNC);
	CHECK(tv_ram_fstat(fd, &st) == 0 && st.st_size == 0);
	tv_ram_close(fd);

	/* a large file grows */
	static char big[300000];
	for (size_t i = 0; i < sizeof big; i++)
		big[i] = (char)(i * 7);
	fd = tv_ram_open("/ram/data/Saves/game.vsgm1", O_WRONLY | O_CREAT);
	int put = 0;
	for (size_t at = 0; at < sizeof big; at += 4096)
		put += tv_ram_write(fd, big + at, sizeof big - at < 4096 ? (int)(sizeof big - at) : 4096);
	CHECK(put == (int)sizeof big);
	tv_ram_close(fd);
	fd = tv_ram_open("/ram/data/Saves/game.vsgm1", O_RDONLY);
	static char back[300000];
	int got = 0, n;
	while ((n = tv_ram_read(fd, back + got, 5000)) > 0)
		got += n;
	CHECK(got == (int)sizeof big && memcmp(big, back, sizeof big) == 0);
	tv_ram_close(fd);

	/* listing */
	CHECK(names("/ram", list, sizeof list) == 2 && strstr(list, "config ") && strstr(list, "data "));
	CHECK(names("/ram/data/Saves", list, sizeof list) == 1 && strcmp(list, "game.vsgm1 ") == 0);
	CHECK(tv_ram_opendir("/ram/data/Saves/game.vsgm1") == NULL && errno == ENOTDIR);

	/* rename: a file over another, a directory, into itself, across */
	fd = tv_ram_open("/ram/config/new.json", O_WRONLY | O_CREAT);
	tv_ram_write(fd, "new", 3);
	tv_ram_close(fd);
	CHECK(tv_ram_rename("/ram/config/new.json", "/ram/config/settings.json") == 0);
	CHECK(tv_ram_stat("/ram/config/new.json", &st) == -1 && errno == ENOENT);
	CHECK(tv_ram_stat("/ram/config/settings.json", &st) == 0 && st.st_size == 3);
	CHECK(tv_ram_rename("/ram/data", "/ram/data/Saves/x") == -1 && errno == EINVAL);
	CHECK(tv_ram_rename("/ram/data/Saves", "/ram/config") == -1 && errno == ENOTEMPTY);
	CHECK(tv_ram_rename("/ram/data/Saves", "/ram/Saves2") == 0);
	CHECK(tv_ram_stat("/ram/Saves2/game.vsgm1", &st) == 0 && st.st_size == (off_t)sizeof big);
	CHECK(tv_ram_rename("/ram/config/settings.json", "/ram/Saves2") == -1 && errno == EISDIR);

	/* unlink while open keeps the bytes until the last close */
	fd = tv_ram_open("/ram/Saves2/game.vsgm1", O_RDONLY);
	fd2 = tv_ram_open("/ram/Saves2/game.vsgm1", O_RDONLY);
	CHECK(fd2 >= 0 && fd2 != fd);
	CHECK(tv_ram_unlink("/ram/Saves2/game.vsgm1") == 0);
	CHECK(tv_ram_stat("/ram/Saves2/game.vsgm1", &st) == -1 && errno == ENOENT);
	CHECK(tv_ram_read(fd, back, 10) == 10 && memcmp(back, big, 10) == 0);
	tv_ram_close(fd);
	CHECK(tv_ram_read(fd2, back, 10) == 10);
	tv_ram_close(fd2);
	CHECK(tv_ram_unlink("/ram/Saves2") == -1 && errno == EISDIR);

	/* rmdir */
	CHECK(tv_ram_rmdir("/ram/config") == -1 && errno == ENOTEMPTY);
	CHECK(tv_ram_unlink("/ram/config/settings.json") == 0 && tv_ram_rmdir("/ram/config") == 0);
	CHECK(tv_ram_rmdir("/ram/Saves2") == 0 && tv_ram_rmdir("/ram/data") == 0);
	CHECK(tv_ram_rmdir("/ram") == -1 && errno == EBUSY);
	CHECK(names("/ram", list, sizeof list) == 0);

	/* descriptors run out, and come back */
	int many[TV_RAM_FDS + 1], opened = 0;
	tv_ram_mkdir("/ram/f");
	for (int i = 0; i <= TV_RAM_FDS; i++)
		if ((many[i] = tv_ram_open("/ram/f/x", O_RDWR | O_CREAT)) >= 0)
			opened++;
	CHECK(opened == TV_RAM_FDS && many[TV_RAM_FDS] == -1 && errno == EMFILE);
	for (int i = 0; i < TV_RAM_FDS; i++)
		tv_ram_close(many[i]);
	CHECK((fd = tv_ram_open("/ram/f/x", O_RDONLY)) >= 0);
	tv_ram_close(fd);

	printf("ramfs: %d checks, %d wrong\n", checks, wrong);
	return wrong != 0;
}
