/* fat_ro.c — minimal FAT12/16/32 reader + in-place file writer.
 *
 * Enough to mount an SD card (MBR partition 0 or superfloppy), locate a config file by 8.3 name in
 * the root directory, and stream its cluster chain for read; plus overwrite an existing file in
 * place (same-size, no cluster allocation or directory changes) for the SD write path. Assumes
 * 512-byte sectors. Public MS FAT spec. Single static sector buffer; no caching (config is tiny).
 */
#include "sdcard.h"
#include "fat_ro.h"
#include "fw_iface.h"

static uint8_t secbuf[SD_BLOCK_LEN];

static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static uint32_t rd32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static uint8_t read_sec(uint32_t lba)  { return sd_read_block(lba, secbuf); }
static uint8_t write_sec(uint32_t lba) { return sd_write_block(lba, secbuf); }

uint8_t fat_mount(fat_fs_t *fs)
{
    uint32_t bps, tot, fatsz, rootsec, datasec, nclus, vbr;

    if (read_sec(0) != SD_OK) return FAT_ERR_IO;
    fs->part_lba = 0;

    bps = rd16(secbuf + 11);                 /* BPB bytes/sector at sector 0? */
    if (bps != SD_BLOCK_LEN) {               /* no -> treat sector 0 as an MBR, use partition 0 */
        if (secbuf[510] != 0x55 || secbuf[511] != 0xAA) return FAT_ERR_NOFS;
        fs->part_lba = rd32(secbuf + 446 + 8);
        if (read_sec(fs->part_lba) != SD_OK) return FAT_ERR_IO;
        bps = rd16(secbuf + 11);
        if (bps != SD_BLOCK_LEN) return FAT_ERR_NOFS;
    }
    vbr = fs->part_lba;

    fs->sec_per_clus = secbuf[13];
    fs->rsvd_sec     = rd16(secbuf + 14);
    fs->num_fats     = secbuf[16];
    fs->root_entries = rd16(secbuf + 17);
    tot              = rd16(secbuf + 19);
    if (tot == 0) tot = rd32(secbuf + 32);
    fatsz            = rd16(secbuf + 22);
    if (fatsz == 0) fatsz = rd32(secbuf + 36);          /* FAT32 */
    fs->root_cluster = rd32(secbuf + 44);               /* FAT32 only */

    fs->fat_sectors  = fatsz;
    fs->fat_start    = vbr + fs->rsvd_sec;
    rootsec          = ((uint32_t)fs->root_entries * 32 + (SD_BLOCK_LEN - 1)) / SD_BLOCK_LEN;
    fs->root_sectors = rootsec;
    fs->root_start   = fs->fat_start + (uint32_t)fs->num_fats * fatsz;
    fs->data_start   = fs->root_start + rootsec;

    if (fs->sec_per_clus == 0) return FAT_ERR_NOFS;
    datasec = tot - (fs->rsvd_sec + (uint32_t)fs->num_fats * fatsz + rootsec);
    nclus   = datasec / fs->sec_per_clus;
    if (nclus < 4085UL)        fs->type = 12;
    else if (nclus < 65525UL)  fs->type = 16;
    else                       fs->type = 32;
    return FAT_OK;
}

static uint32_t clus_lba(fat_fs_t *fs, uint32_t c)
{
    return fs->data_start + (c - 2) * (uint32_t)fs->sec_per_clus;
}

static uint8_t is_eoc(fat_fs_t *fs, uint32_t c)
{
    if (fs->type == 16) return (uint8_t)(c >= 0xFFF8UL);
    if (fs->type == 32) return (uint8_t)(c >= 0x0FFFFFF8UL);
    return (uint8_t)(c >= 0xFF8UL);                     /* FAT12 */
}

static uint32_t fat_next(fat_fs_t *fs, uint32_t c)
{
    uint32_t off, sec, idx;
    uint8_t  b0, b1;

    if (fs->type == 16) {
        off = c * 2UL; sec = fs->fat_start + off / SD_BLOCK_LEN; idx = off % SD_BLOCK_LEN;
        if (read_sec(sec) != SD_OK) return 0x0FFFFFFFUL;
        return (uint32_t)rd16(secbuf + idx);
    }
    if (fs->type == 32) {
        off = c * 4UL; sec = fs->fat_start + off / SD_BLOCK_LEN; idx = off % SD_BLOCK_LEN;
        if (read_sec(sec) != SD_OK) return 0x0FFFFFFFUL;
        return rd32(secbuf + idx) & 0x0FFFFFFFUL;
    }
    /* FAT12: 12-bit packed; an entry can straddle a sector boundary */
    off = c + (c / 2UL); sec = fs->fat_start + off / SD_BLOCK_LEN; idx = off % SD_BLOCK_LEN;
    if (read_sec(sec) != SD_OK) return 0xFFFUL;
    b0 = secbuf[idx];
    if (idx == SD_BLOCK_LEN - 1) { if (read_sec(sec + 1) != SD_OK) return 0xFFFUL; b1 = secbuf[0]; }
    else                         { b1 = secbuf[idx + 1]; }
    if (c & 1UL) return ((uint32_t)b0 >> 4) | ((uint32_t)b1 << 4);
    return (uint32_t)b0 | (((uint32_t)b1 & 0x0FUL) << 8);
}

/* Scan a 512-byte directory sector (in secbuf) for name83. 1=found, 0=not here, 2=end-of-dir. */
static uint8_t scan_dir_sector(const char *name83, uint32_t *clus, uint32_t *size)
{
    uint16_t e;
    const uint8_t *d;
    uint8_t k, ok;

    for (e = 0; e < SD_BLOCK_LEN; e += 32) {
        d = secbuf + e;
        if (d[0] == 0x00) return 2;                     /* no more entries */
        if (d[0] == 0xE5) continue;                     /* deleted */
        if ((d[11] & 0x0F) == 0x0F) continue;           /* long-filename entry */
        if (d[11] & 0x08) continue;                     /* volume label */
        ok = 1;
        for (k = 0; k < 11; k++) { if (d[k] != (uint8_t)name83[k]) { ok = 0; break; } }
        if (ok) {
            *clus = ((uint32_t)rd16(d + 20) << 16) | (uint32_t)rd16(d + 26);
            *size = rd32(d + 28);
            return 1;
        }
    }
    return 0;
}

/* Locate name83 in the root directory. On success *clus = start cluster, *size = file size.
 * FAT_OK / FAT_ERR_NOFILE / FAT_ERR_IO. Clobbers secbuf. */
static uint8_t fat_locate(fat_fs_t *fs, const char *name83, uint32_t *clus, uint32_t *size)
{
    uint8_t found = 0;

    if (fs->type == 32) {
        uint32_t c = fs->root_cluster;
        while (!is_eoc(fs, c) && !found) {
            uint8_t s, r;
            for (s = 0; s < fs->sec_per_clus && !found; s++) {
                if (read_sec(clus_lba(fs, c) + s) != SD_OK) return FAT_ERR_IO;
                r = scan_dir_sector(name83, clus, size);
                if (r == 1) { found = 1; }
                else if (r == 2) { c = 0x0FFFFFFFUL; break; }
            }
            if (!found && !is_eoc(fs, c)) c = fat_next(fs, c);
        }
    } else {
        uint32_t s;
        for (s = 0; s < fs->root_sectors && !found; s++) {
            uint8_t r;
            if (read_sec(fs->root_start + s) != SD_OK) return FAT_ERR_IO;
            r = scan_dir_sector(name83, clus, size);
            if (r == 1) { found = 1; }
            else if (r == 2) break;
        }
    }
    return found ? FAT_OK : FAT_ERR_NOFILE;
}

uint8_t fat_read_file(fat_fs_t *fs, const char *name83,
                      uint8_t *buf, uint32_t maxlen, uint32_t *outlen)
{
    uint32_t clus = 0, size = 0, got;
    uint8_t  r;

    /* 1) locate the entry in the root directory */
    r = fat_locate(fs, name83, &clus, &size);
    if (r != FAT_OK) return r;

    /* 2) read the cluster chain into buf, clamped to maxlen */
    if (size > maxlen) size = maxlen;
    got = 0;
    while (!is_eoc(fs, clus) && got < size) {
        uint8_t s;
        for (s = 0; s < fs->sec_per_clus && got < size; s++) {
            uint32_t n, i;
            if (read_sec(clus_lba(fs, clus) + s) != SD_OK) return FAT_ERR_IO;
            n = size - got; if (n > SD_BLOCK_LEN) n = SD_BLOCK_LEN;
            for (i = 0; i < n; i++) buf[got + i] = secbuf[i];
            got += n;
        }
        clus = fat_next(fs, clus);
    }
    *outlen = got;
    return FAT_OK;
}

uint8_t fat_write_file(fat_fs_t *fs, const char *name83, const uint8_t *buf, uint32_t len)
{
    uint32_t clus = 0, size = 0, done;
    uint8_t  r;

    /* 1) locate the existing entry; in-place overwrite only — never grow or allocate */
    r = fat_locate(fs, name83, &clus, &size);
    if (r != FAT_OK) return r;
    if (len > size) return FAT_ERR_NOSPC;

    /* 2) walk the cluster chain, writing len bytes; the final partial sector is read-modify-write
     *    so bytes of the file past len (within that sector) are preserved. */
    done = 0;
    while (!is_eoc(fs, clus) && done < len) {
        uint8_t s;
        for (s = 0; s < fs->sec_per_clus && done < len; s++) {
            uint32_t lba = clus_lba(fs, clus) + s;
            uint32_t n   = len - done;
            uint32_t i;
            if (n >= SD_BLOCK_LEN) {
                n = SD_BLOCK_LEN;
                for (i = 0; i < SD_BLOCK_LEN; i++) secbuf[i] = buf[done + i];
            } else {
                if (read_sec(lba) != SD_OK) return FAT_ERR_IO;     /* preserve the sector tail */
                for (i = 0; i < n; i++) secbuf[i] = buf[done + i];
            }
            if (write_sec(lba) != SD_OK) return FAT_ERR_IO;
            done += n;
        }
        clus = fat_next(fs, clus);          /* clobbers secbuf — safe, re-filled per sector above */
    }
    if (done < len) return FAT_ERR_IO;      /* chain ended before len (shouldn't: len <= size) */
    return FAT_OK;
}
