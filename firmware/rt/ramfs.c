/* SPDX-License-Identifier: GPL-3.0-only
 *
 * /ram: a tree of files and directories in the DDR3 heap, for what a program
 * writes (VCMI's settings, logs, saves and caches).  It starts empty but for
 * /ram itself and is lost at power-off or reload.  A file's bytes are one
 * malloc'd buffer that doubles as it grows.  An unlinked file still open
 * keeps its bytes until its last descriptor closes, as on POSIX.  Paths are
 * absolute; ".", ".." and repeated or trailing slashes are understood.
 * Single core, cooperative threads: no call here yields, so none needs a
 * lock.
 */
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "files.h"

struct ram_node {
	char *name;
	struct ram_node *parent, *child, *next;	/* next: the parent's next child */
	int dir;
	uint8_t *data;
	uint32_t size, cap;
	int opens, unlinked;
	ino_t ino;
};

struct ram_fd {
	struct ram_node *node;
	uint32_t pos;
	int flags, used;
};

static struct ram_node root = { .name = (char *)"ram", .dir = 1, .ino = 1 };
static struct ram_fd fds[TV_RAM_FDS];
static ino_t next_ino = 2;

int tv_ram_path(const char *name)
{
	return name && strncmp(name, "/ram", 4) == 0 && (name[4] == '\0' || name[4] == '/');
}

/* The next component of *p, its length in *len; NULL at the end. */
static const char *component(const char **p, size_t *len)
{
	const char *s = *p;
	while (*s == '/')
		s++;
	if (!*s)
		return NULL;
	const char *e = s;
	while (*e && *e != '/')
		e++;
	*len = (size_t)(e - s);
	*p = e;
	return s;
}

static struct ram_node *child_of(struct ram_node *dir, const char *name, size_t len)
{
	for (struct ram_node *c = dir->child; c; c = c->next)
		if (strlen(c->name) == len && memcmp(c->name, name, len) == 0)
			return c;
	return NULL;
}

/*
 * Walks name.  With leaf NULL, returns the node it names, or NULL with
 * errno set.  With leaf given, returns the directory that holds the last
 * component and sets *leaf and *leaf_len to that component, which need not
 * exist; /ram itself has no parent here (EBUSY).
 */
static struct ram_node *walk(const char *name, const char **leaf, size_t *leaf_len)
{
	const char *p, *c, *last = NULL;
	size_t len, last_len = 0;
	struct ram_node *at = &root, *parent = NULL;

	if (!tv_ram_path(name)) {
		errno = ENOENT;
		return NULL;
	}
	if (strlen(name) >= TV_PATH_MAX) {
		errno = ENAMETOOLONG;
		return NULL;
	}
	p = name + 4;
	while ((c = component(&p, &len))) {
		if (len == 1 && c[0] == '.')
			continue;
		if (len == 2 && c[0] == '.' && c[1] == '.') {
			if (at->parent)
				at = at->parent;
			parent = at->parent;
			last = NULL;
			continue;
		}
		if (!at || !at->dir) {
			errno = at ? ENOTDIR : ENOENT;
			return NULL;
		}
		parent = at;
		last = c;
		last_len = len;
		at = child_of(at, c, len);
		if (!at) {
			/* only the last component may be missing */
			const char *rest = p;
			size_t l2;
			if (component(&rest, &l2) || !leaf) {
				errno = ENOENT;
				return NULL;
			}
		}
	}
	if (!leaf) {
		if (!at)
			errno = ENOENT;
		return at;
	}
	if (!last) {
		errno = EBUSY;	/* /ram itself */
		return NULL;
	}
	*leaf = last;
	*leaf_len = last_len;
	return parent;
}

static struct ram_node *add_child(struct ram_node *dir, const char *name, size_t len, int is_dir)
{
	struct ram_node *n = calloc(1, sizeof *n);
	if (!n || !(n->name = malloc(len + 1))) {
		free(n);
		errno = ENOMEM;
		return NULL;
	}
	memcpy(n->name, name, len);
	n->name[len] = '\0';
	n->dir = is_dir;
	n->parent = dir;
	n->ino = next_ino++;
	n->next = dir->child;
	dir->child = n;
	return n;
}

static void detach(struct ram_node *n)
{
	struct ram_node **pp = &n->parent->child;
	while (*pp != n)
		pp = &(*pp)->next;
	*pp = n->next;
	n->next = NULL;
	n->parent = NULL;
}

static void release(struct ram_node *n)
{
	free(n->data);
	free(n->name);
	free(n);
}

static struct ram_fd *fd_of(int fd)
{
	if (fd < TV_RAM_FD0 || fd >= TV_RAM_FD0 + TV_RAM_FDS || !fds[fd - TV_RAM_FD0].used) {
		errno = EBADF;
		return NULL;
	}
	return &fds[fd - TV_RAM_FD0];
}

/* Makes room for size bytes, zeroing what is new. */
static int reserve(struct ram_node *n, uint32_t size)
{
	if (size > n->cap) {
		uint32_t cap = n->cap ? n->cap : 256;
		while (cap < size)
			cap = cap > 0x40000000u ? size : cap * 2;
		uint8_t *d = realloc(n->data, cap);
		if (!d) {
			errno = ENOSPC;
			return -1;
		}
		n->data = d;
		n->cap = cap;
	}
	if (size > n->size)
		memset(n->data + n->size, 0, size - n->size);
	return 0;
}

int tv_ram_open(const char *name, int flags)
{
	const char *leaf;
	size_t len;
	struct ram_node *n, *dir;
	int acc = flags & O_ACCMODE;

	dir = walk(name, &leaf, &len);
	if (!dir) {
		if (errno != EBUSY)
			return -1;
		n = &root;	/* /ram itself */
	} else {
		n = child_of(dir, leaf, len);
	}
	if (n && (flags & O_CREAT) && (flags & O_EXCL)) {
		errno = EEXIST;
		return -1;
	}
	if (!n) {
		if (!(flags & O_CREAT)) {
			errno = ENOENT;
			return -1;
		}
		n = add_child(dir, leaf, len, 0);
		if (!n)
			return -1;
	}
	if (n->dir && acc != O_RDONLY) {
		errno = EISDIR;
		return -1;
	}
	for (int i = 0; i < TV_RAM_FDS; i++) {
		if (fds[i].used)
			continue;
		if ((flags & O_TRUNC) && !n->dir && acc != O_RDONLY)
			n->size = 0;
		fds[i] = (struct ram_fd){ .node = n, .pos = 0, .flags = flags, .used = 1 };
		n->opens++;
		return TV_RAM_FD0 + i;
	}
	errno = EMFILE;
	return -1;
}

int tv_ram_read(int fd, char *buf, int len)
{
	struct ram_fd *f = fd_of(fd);
	if (!f)
		return -1;
	if (f->node->dir) {
		errno = EISDIR;
		return -1;
	}
	if ((f->flags & O_ACCMODE) == O_WRONLY) {
		errno = EBADF;
		return -1;
	}
	if (len < 0 || f->pos >= f->node->size)
		return 0;
	uint32_t n = f->node->size - f->pos;
	if (n > (uint32_t)len)
		n = (uint32_t)len;
	memcpy(buf, f->node->data + f->pos, n);
	f->pos += n;
	return (int)n;
}

int tv_ram_write(int fd, const char *buf, int len)
{
	struct ram_fd *f = fd_of(fd);
	if (!f)
		return -1;
	if ((f->flags & O_ACCMODE) == O_RDONLY) {
		errno = EBADF;
		return -1;
	}
	if (len <= 0)
		return 0;
	struct ram_node *n = f->node;
	if (f->flags & O_APPEND)
		f->pos = n->size;
	uint32_t end = f->pos + (uint32_t)len;
	if (end < f->pos) {
		errno = EFBIG;
		return -1;
	}
	if (reserve(n, end))
		return -1;
	memcpy(n->data + f->pos, buf, (size_t)len);
	f->pos = end;
	if (end > n->size)
		n->size = end;
	return len;
}

int tv_ram_lseek(int fd, int offset, int whence)
{
	struct ram_fd *f = fd_of(fd);
	int64_t at;
	if (!f)
		return -1;
	at = whence == SEEK_SET ? offset :
	     whence == SEEK_CUR ? (int64_t)f->pos + offset :
	     whence == SEEK_END ? (int64_t)f->node->size + offset : -1;
	if (at < 0 || at > 0x7fffffff) {
		errno = EINVAL;
		return -1;
	}
	f->pos = (uint32_t)at;	/* past the end reads nothing; a write fills the gap with zeros */
	return (int)at;
}

int tv_ram_close(int fd)
{
	struct ram_fd *f = fd_of(fd);
	if (!f)
		return -1;
	struct ram_node *n = f->node;
	f->used = 0;
	if (--n->opens == 0 && n->unlinked)
		release(n);
	return 0;
}

static void fill(struct stat *st, const struct ram_node *n)
{
	memset(st, 0, sizeof *st);
	st->st_mode = n->dir ? (S_IFDIR | 0755) : (S_IFREG | 0644);
	st->st_size = (off_t)n->size;
	st->st_nlink = 1;
	st->st_ino = n->ino;
	st->st_blksize = 4096;
}

int tv_ram_fstat(int fd, struct stat *st)
{
	struct ram_fd *f = fd_of(fd);
	if (!f)
		return -1;
	fill(st, f->node);
	return 0;
}

int tv_ram_ftruncate(int fd, off_t length)
{
	struct ram_fd *f = fd_of(fd);
	if (!f)
		return -1;
	if (f->node->dir || (f->flags & O_ACCMODE) == O_RDONLY || length < 0) {
		errno = EINVAL;
		return -1;
	}
	if (reserve(f->node, (uint32_t)length))
		return -1;
	f->node->size = (uint32_t)length;
	return 0;
}

int tv_ram_stat(const char *name, struct stat *st)
{
	struct ram_node *n = walk(name, NULL, NULL);
	if (!n)
		return -1;
	fill(st, n);
	return 0;
}

int tv_ram_mkdir(const char *name)
{
	const char *leaf;
	size_t len;
	struct ram_node *dir = walk(name, &leaf, &len);
	if (!dir) {
		if (errno == EBUSY)
			errno = EEXIST;
		return -1;
	}
	if (child_of(dir, leaf, len)) {
		errno = EEXIST;
		return -1;
	}
	return add_child(dir, leaf, len, 1) ? 0 : -1;
}

int tv_ram_rmdir(const char *name)
{
	struct ram_node *n = walk(name, NULL, NULL);
	if (!n)
		return -1;
	if (n == &root || n->opens) {
		errno = EBUSY;
		return -1;
	}
	if (!n->dir) {
		errno = ENOTDIR;
		return -1;
	}
	if (n->child) {
		errno = ENOTEMPTY;
		return -1;
	}
	detach(n);
	release(n);
	return 0;
}

int tv_ram_unlink(const char *name)
{
	struct ram_node *n = walk(name, NULL, NULL);
	if (!n)
		return -1;
	if (n->dir) {
		errno = EISDIR;
		return -1;
	}
	detach(n);
	if (n->opens)
		n->unlinked = 1;
	else
		release(n);
	return 0;
}

int tv_ram_rename(const char *from, const char *to)
{
	const char *leaf;
	size_t len;
	struct ram_node *n = walk(from, NULL, NULL), *dir, *old;
	if (!n)
		return -1;
	if (n == &root) {
		errno = EBUSY;
		return -1;
	}
	dir = walk(to, &leaf, &len);
	if (!dir) {
		if (errno == EBUSY)
			errno = EINVAL;
		return -1;
	}
	for (struct ram_node *a = dir; a; a = a->parent)
		if (a == n) {
			errno = EINVAL;	/* into itself */
			return -1;
		}
	old = child_of(dir, leaf, len);
	if (old == n)
		return 0;
	if (old) {
		if (old->dir != n->dir) {
			errno = old->dir ? EISDIR : ENOTDIR;
			return -1;
		}
		if (old->dir && old->child) {
			errno = ENOTEMPTY;
			return -1;
		}
	}
	char *name = malloc(len + 1);
	if (!name) {
		errno = ENOMEM;
		return -1;
	}
	memcpy(name, leaf, len);
	name[len] = '\0';
	if (old) {
		detach(old);
		if (old->opens)
			old->unlinked = 1;
		else
			release(old);
	}
	detach(n);
	free(n->name);
	n->name = name;
	n->parent = dir;
	n->next = dir->child;
	dir->child = n;
	return 0;
}

DIR *tv_ram_opendir(const char *name)
{
	struct ram_node *n = walk(name, NULL, NULL);
	struct tv_dir *d;
	if (!n)
		return NULL;
	if (!n->dir) {
		errno = ENOTDIR;
		return NULL;
	}
	d = calloc(1, sizeof *d);
	if (!d) {
		errno = ENOMEM;
		return NULL;
	}
	d->ram = 1;
	d->node = n;
	n->opens++;
	return d;
}

/* Entries by position; one removed while listing may shift the rest. */
struct dirent *tv_ram_readdir(DIR *dir)
{
	struct tv_dir *d = dir;
	struct ram_node *c = d->node->child;
	for (uint32_t i = 0; c && i < d->next; i++)
		c = c->next;
	if (!c)
		return NULL;
	d->next++;
	strncpy(d->entry.d_name, c->name, sizeof d->entry.d_name - 1);
	d->entry.d_name[sizeof d->entry.d_name - 1] = '\0';
	return &d->entry;
}

int tv_ram_closedir(DIR *dir)
{
	struct tv_dir *d = dir;
	d->node->opens--;
	free(d);
	return 0;
}
