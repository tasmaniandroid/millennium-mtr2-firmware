/* EEPROMCF.C -- from src/flash1/common/dl_eeprom_cfg.c */
#pragma SEG(CONST,CODE)
/* dl_eeprom_cfg.c -- typed access to the fields of the configuration EEPROM image (dl_eeprom.c), shared by
 * the FLASH1 boot loader (image A) and the download agent (image B).  Each reader fetches the field's words
 * from the EEPROM into the image buffer and copies the field to the caller (1 = done, 0 = no buffer); each
 * writer programs and verifies the field (1 = verified).  Single bytes inside a word are merged with the
 * other byte read back from the EEPROM (eeprom_word_set_byte) and written as a whole word.
 * Field map (byte offsets in the 156-byte image): 0x18 signature word, 0x22 64-byte block (0x23 byte,
 * 0x30 4 bytes, 0x42 32 bytes inside it), 0x62 15-byte block (also read as 10 bytes), 0x70 byte,
 * 0x72 download-agent select (the boot loader boots sector D or E by it), 0x73 and 0x74 bytes, 0x76 6 bytes.
 * Same source in both images: only the link addresses differ.
 */
#include "CC89COMP.H"

extern uint8_t eeprom_write_verify(uint8_t *src, uint8_t off, int len);
extern uint8_t *eeprom_read_image(uint8_t off, int len);
extern void *memcpy(void *d, const void *s, unsigned n);

typedef struct { uint8_t b[0x40]; } eecfg_blk22_t;    /* 64-byte block at 0x22 */
typedef struct { uint8_t b[0x0f]; } eecfg_blk62_t;    /* 15-byte block at 0x62 */

uint8_t eecfg_read_blk22(eecfg_blk22_t *dst);
uint8_t eecfg_read_blk62(eecfg_blk62_t *dst);
uint8_t eecfg_read_dla_sel(uint8_t *dst);
uint8_t eecfg_read_byte73(uint8_t *dst);
uint8_t eecfg_read_blk62_10(uint8_t *dst);
uint8_t eecfg_read_byte70(uint8_t *dst);
uint8_t eecfg_read_blk42(uint8_t *dst);
uint8_t eecfg_read_byte74(uint8_t *dst);
uint8_t eecfg_read_byte23(uint8_t *dst);
uint8_t eecfg_read_blk30(uint8_t *dst);
uint8_t eecfg_read_blk76(uint8_t *dst);
uint8_t eecfg_write_dla_sel(uint8_t v);
uint8_t eecfg_write_byte73(uint8_t v);
uint8_t eecfg_write_blk62_10(uint8_t *src);
uint8_t eecfg_write_byte70(uint8_t v);
uint8_t eecfg_write_blk42(uint8_t *src);
uint8_t eecfg_write_byte74(uint8_t v);
uint8_t eecfg_write_blk22(uint8_t *src);
uint8_t eecfg_write_blk62(uint8_t *src);
uint8_t eecfg_write_byte23(uint8_t v);
uint8_t eecfg_write_blk30(uint8_t *src);
uint8_t eecfg_write_sig18(uint16_t v);
uint8_t eecfg_write_blk76(uint8_t *src);
void eeprom_word_set_byte(uint8_t v, uint8_t off, uint8_t *dst);

uint8_t eecfg_read_blk22(eecfg_blk22_t *dst)
{
    eecfg_blk22_t *p;

    p = (eecfg_blk22_t *)eeprom_read_image(0x22, 0x40);
    if (p) {
        *dst = *p;
        return 1;
    }
    return 0;
}

uint8_t eecfg_read_blk62(eecfg_blk62_t *dst)
{
    eecfg_blk62_t *p;

    p = (eecfg_blk62_t *)eeprom_read_image(0x62, 0x0f);
    if (p) {
        *dst = *p;
        return 1;
    }
    return 0;
}

uint8_t eecfg_read_dla_sel(uint8_t *dst)
{
    uint8_t *p;

    p = eeprom_read_image(0x72, 1);
    if (p) {
        *dst = *p;
        return 1;
    }
    return 0;
}

uint8_t eecfg_read_byte73(uint8_t *dst)
{
    uint8_t *p;

    p = eeprom_read_image(0x73, 1);
    if (p) {
        *dst = *p;
        return 1;
    }
    return 0;
}

uint8_t eecfg_read_blk62_10(uint8_t *dst)
{
    uint8_t *p;

    p = eeprom_read_image(0x62, 10);
    if (p) {
        memcpy(dst, p, 10);
        return 1;
    }
    return 0;
}

uint8_t eecfg_read_byte70(uint8_t *dst)
{
    uint8_t *p;

    p = eeprom_read_image(0x70, 1);
    if (p) {
        *dst = *p;
        return 1;
    }
    return 0;
}

uint8_t eecfg_read_blk42(uint8_t *dst)
{
    uint8_t *p;

    p = eeprom_read_image(0x42, 0x20);
    if (p) {
        memcpy(dst, p, 0x20);
        return 1;
    }
    return 0;
}

uint8_t eecfg_read_byte74(uint8_t *dst)
{
    uint8_t *p;

    p = eeprom_read_image(0x74, 1);
    if (p) {
        *dst = *p;
        return 1;
    }
    return 0;
}

uint8_t eecfg_read_byte23(uint8_t *dst)
{
    uint8_t *p;

    p = eeprom_read_image(0x23, 1);
    if (p) {
        *dst = *p;
        return 1;
    }
    return 0;
}

uint8_t eecfg_read_blk30(uint8_t *dst)
{
    uint8_t *p;

    p = eeprom_read_image(0x30, 4);
    if (p) {
        memcpy(dst, p, 4);
        return 1;
    }
    return 0;
}

uint8_t eecfg_read_blk76(uint8_t *dst)
{
    uint8_t *p;

    p = eeprom_read_image(0x76, 6);
    if (p) {
        memcpy(dst, p, 6);
        return 1;
    }
    return 0;
}

uint8_t eecfg_write_dla_sel(uint8_t v)
{
    uint8_t w[2];

    eeprom_word_set_byte(v, 0x72, w);
    if (eeprom_write_verify(w, 0x72, 2))
        return 1;
    return 0;
}

uint8_t eecfg_write_byte73(uint8_t v)
{
    uint8_t w[2];

    eeprom_word_set_byte(v, 0x73, w);
    if (eeprom_write_verify(w, 0x72, 2))
        return 1;
    return 0;
}

uint8_t eecfg_write_blk62_10(uint8_t *src)
{
    if (eeprom_write_verify(src, 0x62, 10))
        return 1;
    return 0;
}

uint8_t eecfg_write_byte70(uint8_t v)
{
    uint8_t w[2];

    eeprom_word_set_byte(v, 0x70, w);
    if (eeprom_write_verify(w, 0x70, 2))
        return 1;
    return 0;
}

uint8_t eecfg_write_blk42(uint8_t *src)
{
    if (eeprom_write_verify(src, 0x42, 0x20))
        return 1;
    return 0;
}

uint8_t eecfg_write_byte74(uint8_t v)
{
    uint8_t w[2];

    eeprom_word_set_byte(v, 0x74, w);
    if (eeprom_write_verify(w, 0x74, 2))
        return 1;
    return 0;
}

uint8_t eecfg_write_blk22(uint8_t *src)
{
    if (eeprom_write_verify(src, 0x22, 0x40))
        return 1;
    return 0;
}

uint8_t eecfg_write_blk62(uint8_t *src)
{
    if (eeprom_write_verify(src, 0x62, 0x0f))
        return 1;
    return 0;
}

uint8_t eecfg_write_byte23(uint8_t v)
{
    uint8_t w[2];

    eeprom_word_set_byte(v, 0x23, w);
    if (eeprom_write_verify(w, 0x22, 2))
        return 1;
    return 0;
}

uint8_t eecfg_write_blk30(uint8_t *src)
{
    if (eeprom_write_verify(src, 0x30, 4))
        return 1;
    return 0;
}

/* The signature word at 0x18 (by value: its address is what is programmed). */
uint8_t eecfg_write_sig18(uint16_t v)
{
    if (eeprom_write_verify((uint8_t *)&v, 0x18, 2))
        return 1;
    return 0;
}

uint8_t eecfg_write_blk76(uint8_t *src)
{
    if (eeprom_write_verify(src, 0x76, 6))
        return 1;
    return 0;
}

/* Build in dst the EEPROM word that holds byte offset off with that byte replaced by v; the other byte of
 * the word is read back from the EEPROM. */
void eeprom_word_set_byte(uint8_t v, uint8_t off, uint8_t *dst)
{
    uint8_t w[2];
    uint8_t *p;

    if ((off & 1) == 0) {
        w[0] = v;
        p = eeprom_read_image(off, 2);
        p++;
        w[1] = *p;
    } else {
        w[1] = v;
        w[0] = *eeprom_read_image(--off, 2);
    }
    memcpy(dst, w, 2);
}
