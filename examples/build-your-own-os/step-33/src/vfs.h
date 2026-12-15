#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* The virtual file system (VFS): one set of functions for files, whatever
   file system they are stored in. Each file system driver fills in a
   struct vfs_ops, and is "mounted" at a path such as "/" or "/fat". */

#define VFS_NAME_MAX 64

struct vfs_ops;

/* One file or directory. */
struct vfs_node {
    char name[VFS_NAME_MAX];
    bool is_directory;
    uint64_t size;                  /* in bytes; 0 for directories         */
    uint16_t mode;                  /* type and permissions, as in ext2    */
    uint16_t links;                 /* how many names it has               */
    uint32_t mtime;                 /* last changed, in Unix time          */
    uint64_t id;                    /* the driver's own number for it      */
    const struct vfs_ops *ops;      /* the driver that knows how to use it */
};

/* Called once for each entry when listing a directory.
   Return false to stop early. */
typedef bool (*vfs_visit)(const struct vfs_node *entry, void *context);

/* What every file system driver provides. */
struct vfs_ops {
    const char *type;                                   /* such as "fat32" */
    /* The root directory of the file system. */
    void (*root)(struct vfs_node *out);
    /* Find `name` (`length` characters, not '\0'-terminated) in a directory. */
    bool (*lookup)(const struct vfs_node *dir, const char *name, size_t length,
                   struct vfs_node *out);
    /* Call `visit` for each entry in a directory. */
    void (*list)(const struct vfs_node *dir, vfs_visit visit, void *context);
    /* Copy up to `length` bytes, starting `offset` bytes into the file.
       Returns how many bytes were copied (0 at the end), or -1 on error. */
    int64_t (*read)(const struct vfs_node *file, uint64_t offset,
                    void *buffer, uint64_t length);

    /* The rest change the disk. A read-only driver leaves them NULL. */

    /* Make a new, empty file or directory called `name` in `dir`. */
    bool (*create)(const struct vfs_node *dir, const char *name, size_t length,
                   bool directory, struct vfs_node *out);
    /* Copy `length` bytes into the file at `offset`, growing it if needed.
       Updates file->size. Returns bytes written, or -1 on error. */
    int64_t (*write)(struct vfs_node *file, uint64_t offset,
                     const void *buffer, uint64_t length);
    /* Make the file empty, giving its blocks back. */
    bool (*truncate)(struct vfs_node *file);
    /* Delete `name` from `dir`. Directories must be empty. */
    bool (*remove)(const struct vfs_node *dir, const char *name, size_t length);
    /* Move `name` in `from` to `new_name` in `to` (both on this file system).
       The new name must not exist yet. */
    bool (*rename)(const struct vfs_node *from, const char *name, size_t length,
                   const struct vfs_node *to, const char *new_name, size_t new_length);
};

/* Make a file system appear at `path`. Returns false if the table is full. */
bool vfs_mount(const char *path, const struct vfs_ops *ops);

/* Print the mount table. */
void vfs_list_mounts(void);

/* Find a file or directory by its path, such as "/docs/notes.txt".
   A path without a leading '/' is treated as if it had one. */
bool vfs_find(const char *path, struct vfs_node *out);

/* List the directory at `path`. False if there is no such directory. */
bool vfs_list(const char *path, vfs_visit visit, void *context);

/* Read part of a file: see struct vfs_ops. */
int64_t vfs_read(const struct vfs_node *file, uint64_t offset, void *buffer, uint64_t length);

/* Read a whole file into memory from kmalloc, with a '\0' after the last
   byte. The caller kfrees it. NULL on error. */
uint8_t *vfs_read_file(const struct vfs_node *file);

/* Make a new empty file (or directory) at `path`. Fails if it exists already,
   if its directory does not exist, or if the file system is read-only. */
bool vfs_create(const char *path, bool directory, struct vfs_node *out);

/* Write to a file: see struct vfs_ops. -1 on error or if read-only. */
int64_t vfs_write(struct vfs_node *file, uint64_t offset, const void *buffer, uint64_t length);

/* Make a file empty. */
bool vfs_truncate(struct vfs_node *file);

/* Delete the file or empty directory at `path`. */
bool vfs_remove(const char *path);

/* Move or rename `from` to `to`. Both must be full paths on the same file
   system, and `to` must not exist yet. */
bool vfs_rename(const char *from, const char *to);
