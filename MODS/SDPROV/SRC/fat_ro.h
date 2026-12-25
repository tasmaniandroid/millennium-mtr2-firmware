/* fat_ro.h — minimal FAT12/16/32 reader + in-place file writer (find/read/overwrite by 8.3 name). */
#ifndef MOD_FAT_RO_H
#define MOD_FAT_RO_H

#include <stdint.h>

#define FAT_OK          0
#define FAT_ERR_IO      1
#define FAT_ERR_NOFS    2
#define FAT_ERR_NOFILE  3
#define FAT_ERR_NOSPC   4   /* file exists but is smaller than the data to write (no grow) */

typedef struct {
    uint8_t  type;          /* 12, 16, or 32 */
    uint8_t  sec_per_clus;
    uint8_t  num_fats;
    uint16_t rsvd_sec;
    uint16_t root_entries;  /* FAT12/16 */
    uint32_t part_lba;      /* partition start LBA (0 if superfloppy) */
    uint32_t fat_start;     /* abs LBA of FAT #0 */
    uint32_t fat_sectors;   /* sectors per FAT */
    uint32_t root_start;    /* abs LBA of the FAT12/16 root dir region */
    uint32_t root_sectors;  /* FAT12/16 root dir size (sectors) */
    uint32_t data_start;    /* abs LBA of cluster 2 */
    uint32_t root_cluster;  /* FAT32 root dir start cluster */
} fat_fs_t;

/* Parse MBR (or superfloppy) + BPB of the SD card into *fs. */
uint8_t fat_mount(fat_fs_t *fs);

/* Find a file whose 8.3 directory name equals name83 (exactly 11 bytes: 8 name + 3 ext, space-padded,
 * uppercase — e.g. "MILLENNICFG" for MILLENNI.CFG) and read up to maxlen bytes into buf.
 * *outlen = bytes actually read. */
uint8_t fat_read_file(fat_fs_t *fs, const char *name83,
                      uint8_t *buf, uint32_t maxlen, uint32_t *outlen);

/* Overwrite an EXISTING file (8.3 name83) in place with len bytes from buf. The file must already
 * exist and its recorded size must be >= len (we never grow files, allocate clusters, or touch the
 * directory entry) — a bounded, safe write for same-size config images. FAT_ERR_NOFILE if absent,
 * FAT_ERR_NOSPC if len exceeds the file's size. */
uint8_t fat_write_file(fat_fs_t *fs, const char *name83, const uint8_t *buf, uint32_t len);

#endif /* MOD_FAT_RO_H */
