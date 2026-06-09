# Chapter 6 (Supplement) — Filesystem

## Key Concepts

### What is a Filesystem?
A filesystem gives structure to raw disk sectors:
- Tracks which blocks are in use (allocation table)
- Maps filenames to disk locations (directory)
- Manages metadata (size, flags, timestamps)

Without a filesystem, disk = a flat array of 512-byte sectors. No names, no structure.

### Our Simple Filesystem (SFS) Layout

```
Sector 0:     Boot sector (managed by bootloader)
Sector 1:     Superblock  ← FS metadata
Sectors 2-3:  Block Allocation Table (BAT) — bitmap
Sectors 4-7:  Directory — 32 file entries × 32 bytes each
Sectors 8+:   Data blocks — actual file content
```

### Superblock
The superblock is the "identity card" of the filesystem:
```c
typedef struct {
    unsigned int magic;          // 0x5346532E = "SFS."
    unsigned int total_blocks;   // Total available data blocks
    unsigned int free_blocks;    // Remaining free blocks
    unsigned int total_files;    // Current file count
    unsigned int max_files;      // Maximum files supported
    unsigned char version;       // Filesystem version
} superblock_t;
```
Always sector 1. Check the `magic` number to detect a formatted disk.

### Block Allocation Table (BAT)
A bitmap: each byte represents one data block.
```
bat[0] = 0  → block 0 is FREE
bat[0] = 1  → block 0 is IN USE
bat[5] = 1  → block 5 is IN USE
```

To allocate a block: scan `bat[]` for first `0`, set it to `1`.
To free a block: set `bat[block] = 0`.

### Directory Entry (32 bytes)
```c
typedef struct {
    char          name[20];       // Filename
    unsigned char start_block;    // First data block number
    unsigned char block_count;    // Blocks used
    unsigned int  size;           // File size in bytes
    unsigned char flags;          // 0x01=used, 0x02=dir, 0x04=readonly
    unsigned char reserved[2];
} dir_entry_t;
```

To find a file: scan directory for matching `name` with `FLAG_USED` set.

### Read/Write Flow

#### Writing a file:
```
1. Find or create directory entry for the filename
2. Allocate a data block from the BAT
3. Write data to: sector (DATA_START + block_number)
4. Update directory entry (size, start_block)
5. Sync directory, BAT, superblock to disk
```

#### Reading a file:
```
1. Find directory entry by filename
2. Get start_block from entry
3. Read sector (DATA_START + start_block)
4. Return data (up to entry.size bytes)
```

### Comparison: Real Filesystems

| Feature | SFS (ours) | FAT32 | ext4 |
|---------|-----------|-------|------|
| Max files | 32 | Millions | Billions |
| Max file size | 512 B | 4 GB | 16 TB |
| Directories | No | Yes | Yes |
| Fragmentation handling | No | Chained clusters | Extents |
| Journaling | No | No | Yes |
| Timestamps | No | Yes | Yes |

### FAT (File Allocation Table) — Real World Analogy
Our BAT is a simplified version of FAT. In FAT32:
- Each cluster (group of sectors) has an entry in the FAT
- Entry = index of the NEXT cluster (chain) or 0xFFFFFFFF (end)
- Files are stored in linked chains of clusters

```
File "hello.txt" uses clusters: 5 → 8 → 12 → EOF
FAT[5]  = 8
FAT[8]  = 12
FAT[12] = 0xFFFFFFFF  (end of file)
```

Our SFS is simpler: each file uses one contiguous block. No chaining needed.

### ext4 Inode Structure — Real World Analogy
Linux ext4 uses **inodes** — separate from directory entries:
```
Directory: name → inode number
Inode: size, timestamps, permissions, block pointers
Data blocks: actual file content
```
Separating metadata from directory enables hard links (multiple names → same inode).

## Files
| File | Purpose |
|------|---------|
| `fs.c` | SFS implementation |
| `fs.h` | Public API |

## Usage
```c
fs_format();                          // Wipe and create fresh FS
// or
fs_mount();                           // Load existing FS from disk

fs_write("hello.txt", "Hello!", 6);  // Create + write
char buf[512];
int n = fs_read("hello.txt", buf, 512);  // Read back

fs_list();                            // Show all files
fs_delete("hello.txt");               // Remove file
```

## Common Mistakes
1. **Not syncing to disk** — changes in RAM cache are lost on reboot unless written.
2. **Off-by-one in sector math** — data at `DATA_START_SECTOR + block`, not just `block`.
3. **Magic number endianness** — `0x5346532E` stored little-endian on x86.
4. **No error checking on `ata_read/write`** — disk errors silently corrupt the FS.
5. **Forgetting to update superblock.free_blocks** — counters drift from reality.
