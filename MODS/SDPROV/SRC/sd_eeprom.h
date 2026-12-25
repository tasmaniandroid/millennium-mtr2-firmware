/* sd_eeprom.h — SD-backed serial-EEPROM replacement: a RAM shadow of the whole device, loaded from
 * and flushed to EEPROM.BIN on the SD card. The firmware's eeprom_read_words / eeprom_write_word
 * primitives (bank_06:78f6 / 797e) trampoline into these. See EEPROM_REPLACEMENT.md. */
#ifndef MOD_SD_EEPROM_H
#define MOD_SD_EEPROM_H

#include <stdint.h>

/* Device geometry — PIN WHEN BUILT (max word address across all call sites; see §3).
 * Default: 512 words = 1 KB (93C66-class). One knob. */
#ifndef EEPROM_WORDS
#define EEPROM_WORDS   512u
#endif
#define EEPROM_BYTES   (EEPROM_WORDS * 2u)

#define SDE_OK         0   /* operation succeeded */
#define SDE_NO_CARD    1   /* no SD card / init failed */
#define SDE_NO_FS      2   /* card present but no readable FAT */
#define SDE_NO_FILE    3   /* EEPROM.BIN absent / wrong size — stock EEPROM path must stay installed */
#define SDE_RANGE      4   /* word address out of range */
#define SDE_IO         5   /* SD read/write failed */
#define SDE_NOT_READY  6   /* sd_eeprom_mount() has not succeeded */

/* Load EEPROM.BIN from the SD root into the RAM shadow. Must succeed before the trampolines are
 * installed; on any non-OK result the caller leaves the stock EEPROM path in place (fallback). */
uint8_t sd_eeprom_mount(void);

/* 1 once sd_eeprom_mount() has succeeded (safe to serve reads/writes from the shadow). */
uint8_t sd_eeprom_ready(void);

/* Read `count` 16-bit words starting at word address `word_addr` from the shadow into dest
 * (big-endian per word, matching the firmware's eeprom_read_words store order). */
uint8_t sd_eeprom_read_words(uint16_t word_addr, uint8_t *dest, uint16_t count);

/* Write one 16-bit word to the shadow and mark it dirty (no SD traffic until a flush). */
uint8_t sd_eeprom_write_word(uint16_t word_addr, uint16_t value);

/* 1 if any word is dirty (unflushed). */
uint8_t sd_eeprom_dirty(void);

/* Write the shadow back to EEPROM.BIN if dirty (in-place, same size). Clears the dirty state on
 * success. Call on the flush cadence (never mid-call); watchdog-kicked inside the SD layer. */
uint8_t sd_eeprom_flush(void);

#endif /* MOD_SD_EEPROM_H */
