#pragma once
#include <stdint.h>
#include <stdbool.h>

/* One file or directory, as found in a directory. */
struct fat_entry {
    char name[13];              /* "NAME.EXT" plus '\0'          */
    bool is_directory;
    uint32_t first_cluster;
    uint32_t size;              /* in bytes; 0 for directories   */
};

/* Read the boot sector and check that the disk holds a FAT32 file system. */
bool fat_init(void);

/* Find a file or directory by path, such as "DOCS/NOTES.TXT". "" or "/" is the root. */
bool fat_find(const char *path, struct fat_entry *out);

/* Print the contents of a directory. */
void fat_list(const char *path);

/* Read a whole file into memory from kmalloc. The caller kfrees it. NULL on error. */
uint8_t *fat_read_file(const struct fat_entry *file);
