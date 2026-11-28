/* SPDX-License-Identifier: GPL-3.0-only
 *
 * For host tests of firmware/rt: the runtime's DIR and struct dirent
 * (firmware/rt/include/sys/dirent.h) in place of the host's.
 */
#ifndef TINYVCMI_HOST_DIRENT_H
#define TINYVCMI_HOST_DIRENT_H
#include <sys/types.h>
typedef struct tv_dir DIR;
struct dirent {
	char d_name[256];
};
#endif
