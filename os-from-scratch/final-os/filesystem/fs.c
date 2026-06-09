/* ============================================================
 * ch06-drivers/filesystem/fs.c
 * Simple Flat Filesystem (SFS) — a minimal FAT-inspired design
 *
 * LAYOUT ON DISK (sectors):
 *   Sector 0:     MBR / Boot sector (handled by boot code)
 *   Sector 1:     Superblock (filesystem metadata)
 *   Sectors 2-3:  Block Allocation Table (BAT) — bitmap of used blocks
 *   Sectors 4-7:  Directory (up to 32 file entries)
 *   Sectors 8+:   Data blocks (each block = 512 bytes)
 *
 * FILE ENTRY (32 bytes):
 *   name[20]      — filename (null-terminated)
 *   start_block   — first data block number
 *   size          — file size in bytes
 *   flags         — attributes (used, directory, readonly)
 *   reserved[2]
 *
 * LIMITATIONS (intentional — keep it simple):
 *   Max files:     32
 *   Max file size: 512 * 255 = 127 KB (single-level allocation)
 *   No subdirectories
 *   No timestamps
 *
 * This is enough to learn the core concepts:
 *   - Superblock, allocation bitmap, directory, data blocks
 * ============================================================ */

#include "fs.h"
#include "../drivers/disk/ata.h"
#include "../drivers/screen/screen.h"
#include "../drivers/low_level.h"

/* ---- Disk Sector Numbers ---- */
#define SUPERBLOCK_SECTOR     1
#define BAT_START_SECTOR      2
#define BAT_SECTOR_COUNT      2
#define DIR_START_SECTOR      4
#define DIR_SECTOR_COUNT      4
#define DATA_START_SECTOR     8
#define MAX_DATA_BLOCKS       240    /* Sectors 8–248 */

/* ---- On-Disk Structures ---- */

#define SFS_MAGIC  0x5346532E   /* "SFS." */

typedef struct {
    unsigned int  magic;          /* SFS_MAGIC */
    unsigned int  total_blocks;   /* Total data blocks */
    unsigned int  free_blocks;    /* Available data blocks */
    unsigned int  total_files;    /* Current file count */
    unsigned int  max_files;      /* Maximum files (32) */
    unsigned char version;        /* FS version = 1 */
    unsigned char reserved[491];  /* Pad to 512 bytes */
} __attribute__((packed)) superblock_t;

typedef struct {
    char          name[FS_NAME_LEN];  /* 20 bytes */
    unsigned char start_block;        /* First data block (0 = unused) */
    unsigned char block_count;        /* Number of blocks used */
    unsigned int  size;               /* Actual file size in bytes */
    unsigned char flags;              /* FLAG_USED, FLAG_DIR, FLAG_RO */
    unsigned char reserved[2];
} __attribute__((packed)) dir_entry_t;   /* 32 bytes total */

#define MAX_DIR_ENTRIES   (DIR_SECTOR_COUNT * SECTOR_SIZE / sizeof(dir_entry_t))

/* Flag bits */
#define FLAG_USED  0x01
#define FLAG_DIR   0x02
#define FLAG_RO    0x04

/* ---- RAM Caches ---- */
static superblock_t  superblock;
static unsigned char bat[MAX_DATA_BLOCKS];  /* 0=free, 1=used */
static dir_entry_t   directory[MAX_DIR_ENTRIES];

static int fs_mounted = 0;

/* ---- Low-level sector helpers ---- */

static int read_sector(unsigned int lba, unsigned char *buf) {
    return ata_read(lba, 1, (unsigned short*)buf);
}

static int write_sector(unsigned int lba, unsigned char *buf) {
    return ata_write(lba, 1, (unsigned short*)buf);
}

/* ---- Sync helpers ---- */

static void sync_superblock(void) {
    write_sector(SUPERBLOCK_SECTOR, (unsigned char*)&superblock);
}

static void sync_bat(void) {
    /* BAT spans 2 sectors: first 512 bytes, next 512 bytes */
    write_sector(BAT_START_SECTOR,   bat);
    write_sector(BAT_START_SECTOR+1, bat + SECTOR_SIZE);
}

static void sync_directory(void) {
    int i;
    for (i = 0; i < DIR_SECTOR_COUNT; i++) {
        write_sector(DIR_START_SECTOR + i,
                     (unsigned char*)directory + i * SECTOR_SIZE);
    }
}

/* ---- Block Allocation ---- */

static int alloc_block(void) {
    int i;
    for (i = 0; i < MAX_DATA_BLOCKS; i++) {
        if (!bat[i]) {
            bat[i] = 1;
            superblock.free_blocks--;
            return i;
        }
    }
    return -1;  /* Disk full */
}

static void free_block(int block) {
    if (block >= 0 && block < MAX_DATA_BLOCKS) {
        bat[block] = 0;
        superblock.free_blocks++;
    }
}

/* ---- Directory helpers ---- */

static int find_entry(const char *name) {
    int i;
    for (i = 0; i < (int)MAX_DIR_ENTRIES; i++) {
        if (!(directory[i].flags & FLAG_USED)) continue;
        /* Compare names */
        int j;
        for (j = 0; j < FS_NAME_LEN; j++) {
            if (directory[i].name[j] != name[j]) goto next;
            if (name[j] == '\0') return i;
        }
        return i;
        next:;
    }
    return -1;
}

static int find_free_entry(void) {
    int i;
    for (i = 0; i < (int)MAX_DIR_ENTRIES; i++) {
        if (!(directory[i].flags & FLAG_USED)) return i;
    }
    return -1;
}

/* ---- Public API ---- */

/* Format: wipe and create a fresh filesystem */
int fs_format(void) {
    print("[FS] Formatting disk...\n");

    /* Zero all caches */
    memory_set((char*)&superblock, 0, sizeof(superblock));
    memory_set((char*)bat,         0, sizeof(bat));
    memory_set((char*)directory,   0, sizeof(directory));

    /* Initialise superblock */
    superblock.magic        = SFS_MAGIC;
    superblock.total_blocks = MAX_DATA_BLOCKS;
    superblock.free_blocks  = MAX_DATA_BLOCKS;
    superblock.total_files  = 0;
    superblock.max_files    = MAX_DIR_ENTRIES;
    superblock.version      = 1;

    /* Write to disk */
    sync_superblock();
    sync_bat();
    sync_directory();

    fs_mounted = 1;
    print("[FS] Format complete.\n");
    return 0;
}

/* Mount: load filesystem from disk */
int fs_mount(void) {
    unsigned char buf[SECTOR_SIZE];

    /* Read superblock */
    if (read_sector(SUPERBLOCK_SECTOR, buf) < 0) {
        print("[FS] Cannot read superblock!\n");
        return -1;
    }
    memory_copy((char*)buf, (char*)&superblock, sizeof(superblock));

    if (superblock.magic != SFS_MAGIC) {
        print("[FS] Invalid magic — not an SFS filesystem.\n");
        print("[FS] Run fs_format() first.\n");
        return -1;
    }

    /* Read BAT */
    read_sector(BAT_START_SECTOR,   bat);
    read_sector(BAT_START_SECTOR+1, bat + SECTOR_SIZE);

    /* Read directory */
    int i;
    for (i = 0; i < DIR_SECTOR_COUNT; i++) {
        read_sector(DIR_START_SECTOR + i,
                    (unsigned char*)directory + i * SECTOR_SIZE);
    }

    fs_mounted = 1;
    print("[FS] Filesystem mounted. Files: ");
    kprint_int(superblock.total_files);
    print(", Free blocks: ");
    kprint_int(superblock.free_blocks);
    print("\n");
    return 0;
}

/* Create a new empty file */
int fs_create(const char *name) {
    if (!fs_mounted) { print("[FS] Not mounted!\n"); return -1; }

    if (find_entry(name) >= 0) {
        print("[FS] File already exists: ");
        print((char*)name);
        print("\n");
        return -1;
    }

    int slot = find_free_entry();
    if (slot < 0) { print("[FS] Directory full!\n"); return -1; }

    int block = alloc_block();
    if (block < 0) { print("[FS] Disk full!\n"); return -1; }

    /* Fill in directory entry */
    int i;
    for (i = 0; i < FS_NAME_LEN - 1 && name[i]; i++)
        directory[slot].name[i] = name[i];
    directory[slot].name[i] = '\0';
    directory[slot].start_block = (unsigned char)block;
    directory[slot].block_count = 1;
    directory[slot].size        = 0;
    directory[slot].flags       = FLAG_USED;

    superblock.total_files++;

    sync_superblock();
    sync_bat();
    sync_directory();

    print("[FS] Created: ");
    print((char*)name);
    print("\n");
    return 0;
}

/* Write data to a file (overwrites existing content) */
int fs_write(const char *name, const char *data, unsigned int len) {
    if (!fs_mounted) { print("[FS] Not mounted!\n"); return -1; }
    if (len > SECTOR_SIZE) {
        print("[FS] Write too large (max 512 bytes for now).\n");
        return -1;
    }

    int slot = find_entry(name);
    if (slot < 0) {
        /* Auto-create if doesn't exist */
        if (fs_create(name) < 0) return -1;
        slot = find_entry(name);
    }

    unsigned int lba = DATA_START_SECTOR + directory[slot].start_block;
    unsigned char buf[SECTOR_SIZE];
    memory_set((char*)buf, 0, SECTOR_SIZE);
    memory_copy((char*)data, (char*)buf, len);

    if (write_sector(lba, buf) < 0) {
        print("[FS] Write failed!\n");
        return -1;
    }

    directory[slot].size = len;
    sync_directory();
    return (int)len;
}

/* Read data from a file into buf (up to buf_len bytes) */
int fs_read(const char *name, char *buf, unsigned int buf_len) {
    if (!fs_mounted) { print("[FS] Not mounted!\n"); return -1; }

    int slot = find_entry(name);
    if (slot < 0) {
        print("[FS] File not found: ");
        print((char*)name);
        print("\n");
        return -1;
    }

    unsigned int to_read = directory[slot].size;
    if (to_read > buf_len) to_read = buf_len;
    if (to_read > SECTOR_SIZE) to_read = SECTOR_SIZE;

    unsigned char sector_buf[SECTOR_SIZE];
    unsigned int lba = DATA_START_SECTOR + directory[slot].start_block;

    if (read_sector(lba, sector_buf) < 0) {
        print("[FS] Read failed!\n");
        return -1;
    }

    memory_copy((char*)sector_buf, buf, to_read);
    return (int)to_read;
}

/* Delete a file */
int fs_delete(const char *name) {
    if (!fs_mounted) { print("[FS] Not mounted!\n"); return -1; }

    int slot = find_entry(name);
    if (slot < 0) {
        print("[FS] File not found: ");
        print((char*)name);
        print("\n");
        return -1;
    }

    free_block(directory[slot].start_block);
    memory_set((char*)&directory[slot], 0, sizeof(dir_entry_t));
    superblock.total_files--;

    sync_superblock();
    sync_bat();
    sync_directory();

    print("[FS] Deleted: ");
    print((char*)name);
    print("\n");
    return 0;
}

/* List all files in the directory */
void fs_list(void) {
    if (!fs_mounted) { print("[FS] Not mounted!\n"); return; }

    print("\n Filename             Size   Block\n");
    print(" --------             ----   -----\n");

    int i, found = 0;
    for (i = 0; i < (int)MAX_DIR_ENTRIES; i++) {
        if (!(directory[i].flags & FLAG_USED)) continue;
        print("  ");
        print(directory[i].name);
        /* Pad name to 20 chars */
        int len = string_length(directory[i].name);
        int j;
        for (j = len; j < 20; j++) print(" ");
        kprint_int(directory[i].size);
        print(" B   ");
        kprint_int(directory[i].start_block);
        print("\n");
        found++;
    }
    if (!found) print("  (empty)\n");
    print("\nTotal: ");
    kprint_int(superblock.total_files);
    print(" files, ");
    kprint_int(superblock.free_blocks);
    print(" blocks free\n");
}

/* Get size of a file (-1 if not found) */
int fs_size(const char *name) {
    int slot = find_entry(name);
    if (slot < 0) return -1;
    return (int)directory[slot].size;
}

/* Check if file exists */
int fs_exists(const char *name) {
    return find_entry(name) >= 0;
}
