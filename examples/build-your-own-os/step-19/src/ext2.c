#include <stdint.h>
#include "ext2.h"
#include "ata.h"
#include "heap.h"
#include "print.h"
#include "string.h"

/* ---- What is on the disk ------------------------------------------------ */

#define EXT2_MAGIC  0xEF53
#define ROOT_INODE  2               /* the root directory is always inode 2 */

/* The superblock: the file system's facts and figures. It is always at
   byte 1024 of the disk, whatever the block size. Only the fields we use
   are named; the real one goes on to 1024 bytes. */
struct __attribute__((packed)) superblock {
    uint32_t inodes_count;          /*   0: inodes in the file system     */
    uint32_t blocks_count;          /*   4: blocks in the file system     */
    uint32_t reserved_blocks;       /*   8: kept back for the superuser   */
    uint32_t free_blocks;           /*  12                                */
    uint32_t free_inodes;           /*  16                                */
    uint32_t first_data_block;      /*  20: 1 for 1 KiB blocks, else 0    */
    uint32_t log_block_size;        /*  24: block size = 1024 << this     */
    uint32_t log_frag_size;         /*  28                                */
    uint32_t blocks_per_group;      /*  32                                */
    uint32_t frags_per_group;       /*  36                                */
    uint32_t inodes_per_group;      /*  40                                */
    uint32_t mount_time;            /*  44                                */
    uint32_t write_time;            /*  48                                */
    uint16_t mount_count;           /*  52                                */
    uint16_t max_mount_count;       /*  54                                */
    uint16_t magic;                 /*  56: 0xEF53                        */
    uint16_t state;                 /*  58: 1 = cleanly unmounted         */
    uint16_t errors;                /*  60                                */
    uint16_t minor_rev_level;       /*  62                                */
    uint32_t last_check;            /*  64                                */
    uint32_t check_interval;        /*  68                                */
    uint32_t creator_os;            /*  72                                */
    uint32_t rev_level;             /*  76: 0 = original, 1 = dynamic     */
    uint16_t default_uid;           /*  80                                */
    uint16_t default_gid;           /*  82                                */
    uint32_t first_inode;           /*  84: first inode for normal files  */
    uint16_t inode_size;            /*  88: bytes per inode on the disk   */
    uint16_t block_group_number;    /*  90                                */
    uint32_t feature_compat;        /*  92: safe to ignore                */
    uint32_t feature_incompat;      /*  96: must understand to use at all */
    uint32_t feature_ro_compat;     /* 100: must understand to write      */
    uint8_t  uuid[16];              /* 104                                */
    char     volume_name[16];       /* 120                                */
};

/* One block group descriptor: where a group keeps its bitmaps and inodes. */
struct __attribute__((packed)) group_desc {
    uint32_t block_bitmap;          /* block number of the block bitmap */
    uint32_t inode_bitmap;          /* block number of the inode bitmap */
    uint32_t inode_table;           /* first block of the inode table   */
    uint16_t free_blocks;
    uint16_t free_inodes;
    uint16_t used_dirs;
    uint16_t padding;
    uint8_t  reserved[12];
};
_Static_assert(sizeof(struct group_desc) == 32, "group descriptors are 32 bytes");

/* An inode: everything about a file except its name. */
struct __attribute__((packed)) inode {
    uint16_t mode;                  /* type (top 4 bits) and permissions */
    uint16_t uid;
    uint32_t size;                  /* in bytes (lower 32 bits)          */
    uint32_t atime, ctime, mtime, dtime;
    uint16_t gid;
    uint16_t links_count;           /* how many directory entries name it */
    uint32_t sectors;               /* 512-byte sectors in use, not blocks! */
    uint32_t flags;
    uint32_t osd1;
    uint32_t block[15];             /* 12 direct, then 1, 2, 3 levels of indirect */
    uint32_t generation;
    uint32_t file_acl;
    uint32_t size_high;
    uint32_t fragment_address;
    uint8_t  osd2[12];
};
_Static_assert(sizeof(struct inode) == 128, "the classic inode is 128 bytes");

#define MODE_TYPE       0xF000
#define MODE_DIRECTORY  0x4000
#define MODE_FILE       0x8000

/* A directory entry. Entries are packed one after another in the
   directory's blocks; rec_len says where the next one starts. */
struct __attribute__((packed)) dir_entry {
    uint32_t inode;                 /* 0 means "unused"                  */
    uint16_t rec_len;               /* bytes from here to the next entry */
    uint8_t  name_len;
    uint8_t  file_type;             /* 1 = file, 2 = directory           */
    char     name[];                /* name_len bytes, no '\0'           */
};

#define INCOMPAT_FILETYPE 0x0002    /* file_type in directory entries    */
#define INCOMPAT_EXTENTS  0x0040    /* ext4's extents instead of block[] */
#define COMPAT_JOURNAL    0x0004    /* ext3 and ext4 keep a journal      */

/* ---- The driver's state ------------------------------------------------- */

static int drive;
static struct superblock sb;
static uint32_t block_size;         /* 1024, 2048 or 4096                */
static uint32_t sectors_per_block;
static uint32_t group_count;
static uint32_t inode_size;
static struct group_desc *groups;   /* the whole group descriptor table  */

static bool read_block(uint32_t block, void *buffer) {
    if (block >= sb.blocks_count) return false;             /* not on this file system */
    return ata_read(drive, block * sectors_per_block, sectors_per_block, buffer);
}

/* A damaged or hostile disk can hold any numbers in its superblock. The
   code below divides by some of them, sizes buffers with others and indexes
   the group table with the rest, so check them all before using any. */
static const char *superblock_problem(void) {
    uint32_t size = 1024u << sb.log_block_size;
    uint32_t inode_bytes = sb.rev_level == 0 ? 128 : sb.inode_size;
    if (sb.blocks_per_group == 0 || sb.inodes_per_group == 0) return "a group of size 0";
    if (sb.blocks_per_group > size * 8 || sb.inodes_per_group > size * 8)
        return "a group bigger than its one-block bitmap";
    if (inode_bytes < 128 || inode_bytes > size || (inode_bytes & (inode_bytes - 1)))
        return "a bad inode size";
    if (sb.first_data_block != (size == 1024 ? 1u : 0u)) return "a bad first data block";
    if (sb.blocks_count <= sb.first_data_block) return "no blocks";
    if ((uint64_t)sb.blocks_count * (size / SECTOR_SIZE) > ata_sector_count(drive))
        return "more blocks than the disk has";
    uint64_t groups = (sb.blocks_count - sb.first_data_block + sb.blocks_per_group - 1) /
                      sb.blocks_per_group;
    if (sb.inodes_count == 0 || sb.inodes_count > groups * sb.inodes_per_group)
        return "more inodes than its groups hold";
    return NULL;
}

bool ext2_init(int disk) {
    drive = disk;
    uint8_t raw[1024];
    if (!ata_read(drive, 2, 2, raw)) return false;          /* bytes 1024-2047 */
    memcpy(&sb, raw, sizeof(sb));

    if (sb.magic != EXT2_MAGIC) {
        kprintf("ext2: no ext2 file system on this disk\n");
        return false;
    }
    if (sb.log_block_size > 2) {
        kprintf("ext2: blocks bigger than 4 KiB are not supported\n");
        return false;
    }
    uint32_t unknown = sb.feature_incompat & ~INCOMPAT_FILETYPE;
    if (unknown & INCOMPAT_EXTENTS) {
        kprintf("ext2: this is ext4 (it uses extents). Make the disk with mke2fs -t ext2\n");
        return false;
    }
    if (unknown) {
        kprintf("ext2: the disk needs features we do not know (0x%x)\n", unknown);
        return false;
    }
    if (sb.feature_compat & COMPAT_JOURNAL) {
        kprintf("ext2: the disk has a journal (ext3); reading it as plain ext2\n");
    }

    const char *problem = superblock_problem();
    if (problem) {
        kprintf("ext2: the superblock is damaged (%s)\n", problem);
        return false;
    }

    block_size        = 1024 << sb.log_block_size;
    sectors_per_block = block_size / SECTOR_SIZE;
    inode_size        = sb.rev_level == 0 ? 128 : sb.inode_size;
    group_count       = (sb.blocks_count - sb.first_data_block + sb.blocks_per_group - 1)
                        / sb.blocks_per_group;

    /* The group descriptor table starts in the block after the superblock. */
    uint32_t table_bytes  = group_count * sizeof(struct group_desc);
    uint32_t table_blocks = (table_bytes + block_size - 1) / block_size;
    groups = kmalloc(table_blocks * block_size);
    if (groups == NULL) return false;
    for (uint32_t i = 0; i < table_blocks; i++) {
        if (!read_block(sb.first_data_block + 1 + i, (uint8_t *)groups + i * block_size)) {
            return false;
        }
    }

    char name[17];
    memcpy(name, sb.volume_name, 16);
    name[16] = '\0';
    kprintf("ext2: volume %s, %u-byte blocks, %u groups, %u of %u inodes free\n",
            name[0] ? name : "(no name)", block_size, group_count,
            sb.free_inodes, sb.inodes_count);
    return true;
}

/* ---- Inodes and their blocks -------------------------------------------- */

static bool read_inode(uint32_t number, struct inode *out) {
    if (number == 0 || number > sb.inodes_count) return false;
    uint32_t group = (number - 1) / sb.inodes_per_group;   /* inodes count from 1 */
    uint32_t index = (number - 1) % sb.inodes_per_group;
    uint32_t byte  = index * inode_size;                    /* into the inode table */

    uint8_t *buffer = kmalloc(block_size);
    if (buffer == NULL) return false;
    bool ok = read_block(groups[group].inode_table + byte / block_size, buffer);
    if (ok) memcpy(out, buffer + byte % block_size, sizeof(*out));
    kfree(buffer);
    return ok;
}

/* Entry `index` of a block full of block numbers. 0 if `block` is 0. */
static uint32_t read_pointer(uint32_t block, uint32_t index) {
    if (block == 0) return 0;
    uint32_t *pointers = kmalloc(block_size);
    if (pointers == NULL) return 0;
    uint32_t result = read_block(block, pointers) ? pointers[index] : 0;
    kfree(pointers);
    return result;
}

/* Which disk block holds block `index` of the file? 0 means "none": a
   hole, which reads as zeros. */
static uint32_t block_of(const struct inode *in, uint32_t index) {
    uint32_t per_block = block_size / 4;         /* block numbers per block */
    if (index < 12) return in->block[index];     /* direct                  */
    index -= 12;
    if (index < per_block) {                     /* singly indirect         */
        return read_pointer(in->block[12], index);
    }
    index -= per_block;
    if (index < per_block * per_block) {         /* doubly indirect         */
        uint32_t middle = read_pointer(in->block[13], index / per_block);
        return read_pointer(middle, index % per_block);
    }
    return 0;                                    /* triply indirect: not supported */
}

/* Fill in a vfs_node for inode `number`, called `name`. */
static bool make_node(uint32_t number, const char *name, size_t length, struct vfs_node *out) {
    struct inode in;
    if (!read_inode(number, &in)) return false;
    if (length >= VFS_NAME_MAX) length = VFS_NAME_MAX - 1;
    memcpy(out->name, name, length);
    out->name[length] = '\0';
    out->is_directory = (in.mode & MODE_TYPE) == MODE_DIRECTORY;
    out->size = out->is_directory ? 0 : in.size;
    out->id = number;
    out->ops = &ext2_ops;
    return true;
}

/* ---- Directories -------------------------------------------------------- */

/* Does the entry at `offset` fit inside the block? A damaged or hostile disk
   could hold any numbers here, so check them before following rec_len. */
static bool entry_ok(const struct dir_entry *e, uint32_t offset) {
    uint32_t left = block_size - offset;
    return left >= 8 && e->rec_len >= 8 && e->rec_len <= left &&
           (e->rec_len & 3) == 0 && e->name_len <= e->rec_len - 8;
}

/* Call `fn` for every used entry in directory `dir`, except "." and "..".
   Stops early if `fn` returns false. */
static void walk_directory(uint32_t dir, bool (*fn)(const struct dir_entry *, void *),
                           void *context) {
    struct inode in;
    if (!read_inode(dir, &in)) return;
    uint8_t *buffer = kmalloc(block_size);
    if (buffer == NULL) return;

    for (uint32_t i = 0; i < (in.size + block_size - 1) / block_size; i++) {
        uint32_t block = block_of(&in, i);
        if (block == 0 || !read_block(block, buffer)) break;
        for (uint32_t offset = 0; offset < block_size; ) {
            struct dir_entry *e = (struct dir_entry *)(buffer + offset);
            if (!entry_ok(e, offset)) break;                 /* damaged: stop */
            bool dot = (e->name_len == 1 && e->name[0] == '.') ||
                       (e->name_len == 2 && e->name[0] == '.' && e->name[1] == '.');
            if (e->inode != 0 && !dot && !fn(e, context)) {
                kfree(buffer);
                return;
            }
            offset += e->rec_len;
        }
    }
    kfree(buffer);
}

struct lookup { const char *name; size_t length; uint32_t found; };

static bool match(const struct dir_entry *e, void *context) {
    struct lookup *l = context;
    if (e->name_len == l->length && memcmp(e->name, l->name, l->length) == 0) {
        l->found = e->inode;
        return false;                                         /* stop */
    }
    return true;
}

struct listing { vfs_visit visit; void *context; };

static bool visit_entry(const struct dir_entry *e, void *context) {
    struct listing *l = context;
    struct vfs_node node;
    if (!make_node(e->inode, e->name, e->name_len, &node)) return true;
    return l->visit(&node, l->context);
}

/* ---- The VFS operations ------------------------------------------------- */

static void ext2_root(struct vfs_node *out) {
    if (!make_node(ROOT_INODE, "/", 1, out)) {
        *out = (struct vfs_node){ .name = "/", .is_directory = true,
                                  .id = ROOT_INODE, .ops = &ext2_ops };
    }
}

static bool ext2_lookup(const struct vfs_node *dir, const char *name, size_t length,
                        struct vfs_node *out) {
    struct lookup l = { name, length, 0 };
    walk_directory(dir->id, match, &l);       /* ext2 names are case-sensitive */
    return l.found != 0 && make_node(l.found, name, length, out);
}

static void ext2_list(const struct vfs_node *dir, vfs_visit visit, void *context) {
    struct listing l = { visit, context };
    walk_directory(dir->id, visit_entry, &l);
}

static int64_t ext2_read(const struct vfs_node *file, uint64_t offset,
                         void *buffer, uint64_t length) {
    struct inode in;
    if (!read_inode(file->id, &in)) return -1;
    uint8_t *block_data = kmalloc(block_size);
    if (block_data == NULL) return -1;

    uint8_t *out = buffer;
    uint64_t done = 0;
    while (done < length) {
        uint64_t position = offset + done;
        uint32_t block = block_of(&in, position / block_size);
        if (block == 0) {
            memset(block_data, 0, block_size);                /* a hole */
        } else if (!read_block(block, block_data)) {
            kfree(block_data);
            return -1;
        }
        uint64_t start = position % block_size;
        uint64_t chunk = block_size - start;
        if (chunk > length - done) chunk = length - done;
        memcpy(out + done, block_data + start, chunk);
        done += chunk;
    }
    kfree(block_data);
    return done;
}

const struct vfs_ops ext2_ops = {
    .type   = "ext2",
    .root   = ext2_root,
    .lookup = ext2_lookup,
    .list   = ext2_list,
    .read   = ext2_read,
};
