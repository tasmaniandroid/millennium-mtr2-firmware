/* sdcard.c — SD-card SPI block layer (read-only), bit-banged over the shared Microwire bus.
 *
 * Implements the SPI-mode init handshake (CMD0/CMD8/ACMD41/CMD58/CMD16) and single-block read
 * (CMD17), per the public SD Physical Layer Simplified Spec. Read-only: no write path.
 *
 * Bus / timing note: each transaction claims the shared bus (deselects EEPROM/modem), asserts CS,
 * and runs inside CRIT_ENTER/CRIT_EXIT so no ISR can drive the shared 0x40/0x41/0x42 shadows
 * mid-transfer. A 512-byte bit-bang read holds that section for a while, so this driver is intended
 * for BOOT / maintenance-time provisioning (not live call handling); at integration the long reads
 * must coexist with the MAX690A watchdog (kick it, run before it's armed, or chunk the section).
 */
#include "sd_hw.h"
#include "sdcard.h"

sd_card_t sd_card;

#define SD_TOKEN_START  0xFE   /* single-block read: data start token */

static uint8_t sd_rx(void)        { return sd_spi_xfer(0xFF); }
static void    sd_tx(uint8_t b)   { (void)sd_spi_xfer(b); }

/* CRC7 over the 5 command bytes (required for CMD0/CMD8; ignored by the card for others in SPI). */
static uint8_t sd_crc7(const uint8_t *p, uint8_t n)
{
    uint8_t crc = 0;
    uint8_t i, b, d;
    for (i = 0; i < n; i++) {
        d = p[i];
        for (b = 0; b < 8; b++) {
            crc = (uint8_t)(crc << 1);
            if ((d ^ crc) & 0x80) crc = (uint8_t)(crc ^ 0x09);
            d = (uint8_t)(d << 1);
        }
    }
    return (uint8_t)((crc << 1) | 1);   /* 7-bit CRC, left-aligned, with the stop bit */
}

/* Issue a command, return R1 (0xFF = no response). Caller holds the bus + CS + critical section. */
static uint8_t sd_cmd(uint8_t cmd, uint32_t arg)
{
    uint8_t f[5];
    uint8_t r;
    uint8_t tries;

    f[0] = (uint8_t)(0x40 | (cmd & 0x3F));
    f[1] = (uint8_t)(arg >> 24);
    f[2] = (uint8_t)(arg >> 16);
    f[3] = (uint8_t)(arg >> 8);
    f[4] = (uint8_t)(arg);

    sd_tx(f[0]); sd_tx(f[1]); sd_tx(f[2]); sd_tx(f[3]); sd_tx(f[4]);
    sd_tx(sd_crc7(f, 5));

    for (tries = 0; tries < 10; tries++) {     /* R1 within 0..8 bytes: first byte with bit7 clear */
        r = sd_rx();
        if ((r & 0x80) == 0) return r;
    }
    return 0xFF;
}

static void sd_read_tail4(uint8_t *t)          /* trailing 4 bytes of an R3/R7 (OCR / IF_COND) */
{
    t[0] = sd_rx(); t[1] = sd_rx(); t[2] = sd_rx(); t[3] = sd_rx();
}

uint8_t sd_init(void)
{
    uint8_t  r = 0xFF;
    uint8_t  i;
    uint8_t  tail[4];
    uint16_t spin;

    sd_card.ready = 0;
    sd_card.sdhc  = 0;

    CRIT_ENTER();
    SD_BUS_CLAIM();
    SD_CS_DEASSERT();
    for (i = 0; i < 10; i++) sd_tx(0xFF);        /* >=74 clocks, CS high, to enter SPI mode */

    SD_CS_ASSERT();
    r = sd_cmd(0, 0x00000000UL);                 /* CMD0 GO_IDLE_STATE -> 0x01 */
    if (r != 0x01) { SD_CS_DEASSERT(); CRIT_EXIT(); return SD_ERR_NOCARD; }

    r = sd_cmd(8, 0x000001AAUL);                 /* CMD8 SEND_IF_COND (v2 probe) */
    if (r == 0x01) sd_read_tail4(tail);          /* R7 echo of 0x1AA (accepted either way) */

    for (spin = 0; spin < 20000; spin++) {       /* ACMD41 init loop (HCS set for v2/SDHC) */
        WDOG_KICK();                             /* never starve the watchdog on a wedged card */
        (void)sd_cmd(55, 0x00000000UL);
        r = sd_cmd(41, 0x40000000UL);
        if (r == 0x00) break;
    }
    if (r != 0x00) { SD_CS_DEASSERT(); CRIT_EXIT(); return SD_ERR_TIMEOUT; }

    r = sd_cmd(58, 0x00000000UL);                /* READ_OCR: CCS (bit30) => block addressing */
    if (r == 0x00) {
        sd_read_tail4(tail);
        if (tail[0] & 0x40) sd_card.sdhc = 1;
    }
    if (!sd_card.sdhc) (void)sd_cmd(16, (uint32_t)SD_BLOCK_LEN);  /* SET_BLOCKLEN 512 (SDSC) */

    SD_CS_DEASSERT();
    sd_tx(0xFF);                                 /* trailing clocks release MISO */
    CRIT_EXIT();

    sd_card.ready = 1;
    return SD_OK;
}

uint8_t sd_read_block(uint32_t lba, uint8_t *buf)
{
    uint8_t  r, tok;
    uint16_t n;
    uint16_t spin;
    uint32_t addr;

    if (!sd_card.ready) return SD_ERR_NOCARD;
    addr = sd_card.sdhc ? lba : (lba * (uint32_t)SD_BLOCK_LEN);

    CRIT_ENTER();
    SD_BUS_CLAIM();
    SD_CS_ASSERT();

    r = sd_cmd(17, addr);                        /* READ_SINGLE_BLOCK */
    if (r != 0x00) { SD_CS_DEASSERT(); CRIT_EXIT(); return SD_ERR_CMD; }

    tok = 0xFF;                                  /* wait for the 0xFE data token */
    for (spin = 0; spin < 20000; spin++) {
        WDOG_KICK();
        tok = sd_rx();
        if (tok != 0xFF) break;
    }
    if (tok != SD_TOKEN_START) { SD_CS_DEASSERT(); CRIT_EXIT(); return SD_ERR_DATA; }

    for (n = 0; n < SD_BLOCK_LEN; n++) buf[n] = sd_rx();
    (void)sd_rx(); (void)sd_rx();                /* discard the 16-bit data CRC */

    SD_CS_DEASSERT();
    sd_tx(0xFF);
    CRIT_EXIT();
    return SD_OK;
}

uint8_t sd_write_block(uint32_t lba, const uint8_t *buf)
{
    uint8_t  r, done;
    uint16_t n;
    uint16_t spin;
    uint32_t addr;

    if (!sd_card.ready) return SD_ERR_NOCARD;
    addr = sd_card.sdhc ? lba : (lba * (uint32_t)SD_BLOCK_LEN);

    CRIT_ENTER();
    SD_BUS_CLAIM();
    SD_CS_ASSERT();

    r = sd_cmd(24, addr);                        /* WRITE_BLOCK */
    if (r != 0x00) { SD_CS_DEASSERT(); CRIT_EXIT(); return SD_ERR_CMD; }

    sd_tx(0xFF);                                 /* >=1 byte gap before the data packet */
    sd_tx(SD_TOKEN_START);                       /* single-block write start token 0xFE */
    for (n = 0; n < SD_BLOCK_LEN; n++) sd_tx(buf[n]);
    sd_tx(0xFF); sd_tx(0xFF);                    /* dummy 16-bit CRC (ignored in SPI mode) */

    r = sd_rx();                                 /* data-response token: xxx0 0101 = accepted */
    if ((r & 0x1F) != 0x05) { SD_CS_DEASSERT(); sd_tx(0xFF); CRIT_EXIT(); return SD_ERR_DATA; }

    done = 0;                                    /* busy: card holds MISO low while it programs */
    for (spin = 0; spin < 40000; spin++) {
        WDOG_KICK();                             /* never starve the watchdog on a slow program */
        if (sd_rx() != 0x00) { done = 1; break; }
    }
    if (!done) { SD_CS_DEASSERT(); sd_tx(0xFF); CRIT_EXIT(); return SD_ERR_TIMEOUT; }

    SD_CS_DEASSERT();
    sd_tx(0xFF);                                 /* trailing clocks let the card finish internally */
    CRIT_EXIT();
    return SD_OK;
}
