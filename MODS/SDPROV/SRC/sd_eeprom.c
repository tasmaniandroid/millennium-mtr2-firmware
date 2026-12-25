/* sd_eeprom.c — SD-backed serial-EEPROM replacement (RAM shadow + EEPROM.BIN on the card).
 *
 * Makes the SD the primary NVRAM store: the whole Microwire EEPROM device is mirrored as a flat,
 * word-addressed RAM shadow loaded from EEPROM.BIN at boot. The firmware's eeprom_read_words /
 * eeprom_write_word primitives (bank_06:78f6 / 797e) trampoline here (next step). Reads serve
 * from the shadow (fast, no SD); writes update the shadow and mark it dirty; a batched flush
 * writes it back to the card. See EEPROM_REPLACEMENT.md.
 *
 * Word byte-order in the shadow matches the firmware's eeprom_read_words store order: HIGH byte
 * first (big-endian per word), so EEPROM.BIN is a faithful image of the device and a word read is
 * a straight byte copy.
 *
 * Non-destructive fallback: if EEPROM.BIN is absent or the wrong size, sd_eeprom_mount() fails and
 * the caller must leave the stock EEPROM path installed (do not trampoline). In-place flush only
 * (EEPROM.BIN must pre-exist at the device size) — no cluster allocation / directory changes.
 */
#include "sdcard.h"
#include "fat_ro.h"
#include "sd_eeprom.h"

#define SD_EEPROM_NAME  "EEPROM  BIN"   /* 8.3 packed: EEPROM.BIN */

static uint8_t shadow[EEPROM_BYTES];
static uint8_t ready;
static uint8_t dirty;

uint8_t sd_eeprom_ready(void) { return ready; }
uint8_t sd_eeprom_dirty(void) { return dirty; }

uint8_t sd_eeprom_mount(void)
{
    fat_fs_t fs;
    uint32_t got = 0;

    ready = 0;
    dirty = 0;

    if (sd_init() != SD_OK)        return SDE_NO_CARD;
    if (fat_mount(&fs) != FAT_OK)  return SDE_NO_FS;

    if (fat_read_file(&fs, SD_EEPROM_NAME, shadow, (uint32_t)EEPROM_BYTES, &got) != FAT_OK)
        return SDE_NO_FILE;
    if (got < (uint32_t)EEPROM_BYTES)   /* image smaller than the device -> refuse (fallback) */
        return SDE_NO_FILE;

    ready = 1;
    return SDE_OK;
}

uint8_t sd_eeprom_read_words(uint16_t word_addr, uint8_t *dest, uint16_t count)
{
    uint16_t i, n;

    if (!ready) return SDE_NOT_READY;
    if ((uint32_t)word_addr + (uint32_t)count > (uint32_t)EEPROM_WORDS) return SDE_RANGE;

    n = (uint16_t)(count * 2u);
    for (i = 0; i < n; i++) dest[i] = shadow[(uint16_t)(word_addr * 2u) + i];
    return SDE_OK;
}

uint8_t sd_eeprom_write_word(uint16_t word_addr, uint16_t value)
{
    uint16_t o;

    if (!ready) return SDE_NOT_READY;
    if (word_addr >= EEPROM_WORDS) return SDE_RANGE;

    o = (uint16_t)(word_addr * 2u);
    shadow[o]            = (uint8_t)(value >> 8);   /* high byte first (device order) */
    shadow[(uint16_t)(o + 1u)] = (uint8_t)(value & 0xFFu);
    dirty = 1;
    return SDE_OK;
}

uint8_t sd_eeprom_flush(void)
{
    fat_fs_t fs;
    uint8_t  r;

    if (!ready)  return SDE_NOT_READY;
    if (!dirty)  return SDE_OK;              /* nothing to write */

    if (fat_mount(&fs) != FAT_OK)  return SDE_NO_FS;

    r = fat_write_file(&fs, SD_EEPROM_NAME, shadow, (uint32_t)EEPROM_BYTES);
    if (r == FAT_ERR_NOFILE) return SDE_NO_FILE;
    if (r != FAT_OK)         return SDE_IO;

    dirty = 0;
    return SDE_OK;
}
