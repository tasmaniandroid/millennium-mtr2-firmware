/* test_eeprom.c — host harness for the SD-backed EEPROM shadow (sd_eeprom.c).
 * Mounts EEPROM.BIN into the shadow, writes words, flushes, re-mounts (fresh load), and verifies
 * the words persisted + range checks. Build:
 *   gcc -std=c89 -DSD_HOST_TEST -I../src ../src/fat_ro.c ../src/sd_eeprom.c test_eeprom.c -o test_eeprom
 * Run in a dir containing test.img with a 1 KB EEPROM.BIN (see build_img.sh). NB: modifies test.img.
 */
#include <stdio.h>
#include "sdcard.h"
#include "fat_ro.h"
#include "sd_eeprom.h"

static FILE *img;

/* host SD block device (read + write) + a trivial sd_init, so this test needs neither sdcard.c
 * nor the port-I/O layer */
sd_card_t sd_card;
uint8_t sd_init(void) { sd_card.ready = 1; sd_card.sdhc = 0; return SD_OK; }
uint8_t sd_read_block(uint32_t lba, uint8_t *buf)
{
    size_t n;
    if (fseek(img, (long)lba * SD_BLOCK_LEN, SEEK_SET) != 0) return SD_ERR_CMD;
    n = fread(buf, 1, SD_BLOCK_LEN, img);
    return (n == (size_t)SD_BLOCK_LEN) ? SD_OK : SD_ERR_DATA;
}
uint8_t sd_write_block(uint32_t lba, const uint8_t *buf)
{
    if (fseek(img, (long)lba * SD_BLOCK_LEN, SEEK_SET) != 0) return SD_ERR_CMD;
    if (fwrite(buf, 1, SD_BLOCK_LEN, img) != (size_t)SD_BLOCK_LEN) return SD_ERR_DATA;
    fflush(img);
    return SD_OK;
}

static int rdword(uint16_t wa, uint16_t *out)
{
    uint8_t b[2];
    if (sd_eeprom_read_words(wa, b, 1) != SDE_OK) return 0;
    *out = (uint16_t)((b[0] << 8) | b[1]);
    return 1;
}

int main(void)
{
    uint16_t v;
    int bad = 0;

    img = fopen("test.img", "r+b");
    if (!img) { printf("no test.img\n"); return 2; }

    if (sd_eeprom_mount() != SDE_OK) { printf("mount FAIL\n"); return 1; }

    /* EEPROM.BIN is pattern byte[i] = i & 0xFF, so word 3 = bytes 6,7 = 0x0607 */
    if (!rdword(3, &v) || v != 0x0607) { printf("initial word3 = %04x (exp 0607)\n", v); bad = 1; }

    /* range checks */
    if (sd_eeprom_write_word(EEPROM_WORDS, 0) != SDE_RANGE) { printf("range write not caught\n"); bad = 1; }
    if (sd_eeprom_read_words((uint16_t)(EEPROM_WORDS - 1), (uint8_t *)&v, 2) != SDE_RANGE) {
        printf("range read not caught\n"); bad = 1; }

    /* write two words, flush to the card */
    if (sd_eeprom_write_word(3, 0xBEEF) != SDE_OK)   { printf("write w3 FAIL\n"); bad = 1; }
    if (sd_eeprom_write_word(100, 0x1234) != SDE_OK) { printf("write w100 FAIL\n"); bad = 1; }
    if (!sd_eeprom_dirty()) { printf("dirty not set\n"); bad = 1; }
    if (sd_eeprom_flush() != SDE_OK) { printf("flush FAIL\n"); return 1; }
    if (sd_eeprom_dirty()) { printf("dirty still set after flush\n"); bad = 1; }

    /* re-mount: fresh load from EEPROM.BIN -> the writes must have persisted */
    if (sd_eeprom_mount() != SDE_OK) { printf("remount FAIL\n"); return 1; }
    if (!rdword(3, &v)   || v != 0xBEEF) { printf("persist word3 = %04x (exp BEEF)\n", v); bad = 1; }
    if (!rdword(100, &v) || v != 0x1234) { printf("persist word100 = %04x (exp 1234)\n", v); bad = 1; }
    if (!rdword(0, &v)   || v != 0x0001) { printf("untouched word0 = %04x (exp 0001)\n", v); bad = 1; }

    printf("%s\n", bad ? "RESULT: FAIL"
                       : "RESULT: PASS — EEPROM shadow mount/write/flush/persist byte-exact");
    return bad;
}
