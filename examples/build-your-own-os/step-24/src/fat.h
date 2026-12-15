#pragma once
#include <stdbool.h>
#include "vfs.h"

/* Read the boot sector and check that the disk holds a FAT32 file system. */
bool fat_init(void);

/* The FAT32 driver, ready to be mounted with vfs_mount. Read-only. */
extern const struct vfs_ops fat_ops;
