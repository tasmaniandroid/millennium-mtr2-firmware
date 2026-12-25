/* sdcard.h — SD-card SPI block layer (read-only). Public SD Physical Layer Simplified Spec. */
#ifndef MOD_SDCARD_H
#define MOD_SDCARD_H

#include <stdint.h>

uint8_t sd_spi_xfer(uint8_t out);      /* sd_spi.c — one byte out/in */

#define SD_OK            0
#define SD_ERR_NOCARD    1
#define SD_ERR_TIMEOUT   2
#define SD_ERR_CMD       3
#define SD_ERR_DATA      4

#define SD_BLOCK_LEN     512

typedef struct {
    uint8_t ready;   /* 1 after a successful sd_init() */
    uint8_t sdhc;    /* 1 = block-addressed (SDHC/SDXC); 0 = byte-addressed (SDSC) */
} sd_card_t;

extern sd_card_t sd_card;

/* Power up the card into SPI mode, take it out of idle, learn addressing. SD_OK on success. */
uint8_t sd_init(void);

/* Read one 512-byte block (lba is a BLOCK index; byte/block addressing handled internally). */
uint8_t sd_read_block(uint32_t lba, uint8_t *buf);

/* Write one 512-byte block (lba is a BLOCK index; byte/block addressing handled internally).
 * CMD24 WRITE_BLOCK; waits out the card's programming-busy phase. SD_OK on success. */
uint8_t sd_write_block(uint32_t lba, const uint8_t *buf);

#endif /* MOD_SDCARD_H */
