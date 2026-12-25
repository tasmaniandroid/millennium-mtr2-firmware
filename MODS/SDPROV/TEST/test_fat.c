/* test_fat.c — host harness for fat_ro.c. Feeds sectors from a FAT image file to the reader and
 * verifies byte-exact readback of MILLENNI.CFG. Build:
 *   gcc -std=c89 -DSD_HOST_TEST -I../src ../src/fat_ro.c test_fat.c -o test_fat
 * Run in a dir containing test.img (see test/README or build_img.sh).
 */
#include <stdio.h>
#include "sdcard.h"
#include "fat_ro.h"

static FILE *img;

/* fake SD block device: pull a 512-byte sector straight out of the image file */
uint8_t sd_read_block(uint32_t lba, uint8_t *buf)
{
    size_t n;
    if (fseek(img, (long)lba * SD_BLOCK_LEN, SEEK_SET) != 0) return SD_ERR_CMD;
    n = fread(buf, 1, SD_BLOCK_LEN, img);
    return (n == (size_t)SD_BLOCK_LEN) ? SD_OK : SD_ERR_DATA;
}

/* read-only test: fat_ro.c references sd_write_block via write_sec but this harness never writes */
uint8_t sd_write_block(uint32_t lba, const uint8_t *buf)
{
    (void)lba; (void)buf;
    return SD_ERR_DATA;
}

int main(void)
{
    fat_fs_t fs;
    unsigned char buf[256], exp[256];
    uint32_t got = 0;
    int i, bad;

    img = fopen("test.img", "rb");
    if (!img) { printf("no test.img\n"); return 2; }

    if (fat_mount(&fs) != FAT_OK) { printf("mount FAIL\n"); return 1; }
    printf("mounted FAT%u  spc=%u  fat_start=%lu root_start=%lu data_start=%lu rootcl=%lu\n",
           (unsigned)fs.type, (unsigned)fs.sec_per_clus,
           (unsigned long)fs.fat_start, (unsigned long)fs.root_start,
           (unsigned long)fs.data_start, (unsigned long)fs.root_cluster);

    if (fat_read_file(&fs, "MILLENNICFG", buf, 256UL, &got) != FAT_OK) { printf("read FAIL\n"); return 1; }
    printf("read %lu bytes\n", (unsigned long)got);

    for (i = 0; i < 256; i++) exp[i] = (unsigned char)i;
    exp[0] = 0xC4; exp[1] = 0xA5; exp[0x18] = 0x2E; exp[0x19] = 0x1F; exp[0x90] = 0x3B; exp[0x91] = 0x5A;

    bad = 0;
    if (got != 256) { printf("len mismatch: %lu\n", (unsigned long)got); bad = 1; }
    else for (i = 0; i < 256; i++)
        if (buf[i] != exp[i]) { printf("byte %d: got %02x exp %02x\n", i, buf[i], exp[i]); bad = 1; break; }

    printf("%s (FAT%u)\n", bad ? "RESULT: FAIL" : "RESULT: PASS — MILLENNI.CFG read byte-exact",
           (unsigned)fs.type);
    return bad;
}
