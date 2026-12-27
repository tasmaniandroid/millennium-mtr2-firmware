/* EEPROM.C -- from src/flash1/common/dl_eeprom.c */
#pragma SEG(CONST,CODE)
/* dl_eeprom.c -- configuration EEPROM image access shared by the FLASH1 boot loader (image A) and the
 * download agent (image B).  The 93C46-class serial EEPROM (78 words) is read and written through the
 * bit-bang primitives in the image's hand-written module (eeprom_read_words_rel, eeprom_write_word,
 * eeprom_commit_delay); a RAM copy of the image (eeprom_image_buf, 156 bytes) receives what is read.
 * Same source in both images: only the link addresses differ.
 */
#include "CC89COMP.H"

#define EEPROM_IMAGE_SIZE   0x9c        /* 78 words */
#define EEPROM_SIG_WORD_0   0xa5c4      /* signature words at byte offsets 0x00, 0x90, 0x18 */
#define EEPROM_SIG_WORD_90  0x5a3b
#define EEPROM_SIG_WORD_18  0x1f2e

extern uint8_t eeprom_image_buf[EEPROM_IMAGE_SIZE];

extern void eeprom_read_words_rel(uint8_t *buf, uint8_t off);          /* one word at byte offset off -> buf[off] */
extern void eeprom_write_word(uint8_t mode, uint8_t *buf, uint8_t off); /* mode 0: EWEN + write buf[off..off+1]; else EWDS */
extern void eeprom_commit_delay(void);
extern int memcmp(const void *a, const void *b, unsigned n);
extern void *memcpy(void *d, const void *s, unsigned n);

uint8_t eeprom_write_verify(uint8_t *src, uint8_t off, int len);
uint8_t eeprom_verify_word(uint8_t *expect, uint8_t off);
uint8_t *eeprom_read_image(uint8_t off, int len);
uint8_t eeprom_signature_valid(void);

/* Copy len bytes from src into the image buffer at off, program them word by word (even offsets) and read
 * each word back; 1 when every word verified, 0 on a bad argument or a verify failure. */
uint8_t eeprom_write_verify(uint8_t *src, uint8_t off, int len)
{
    uint8_t ok = 1;
    uint8_t *p = 0;
    uint8_t woff;

    if (off & 1)
        woff = off - 1;
    else
        woff = off;
    if (src == 0)
        ok = 0;
    if (off > sizeof(eeprom_image_buf))
        ok = 0;
    if (ok) {
        p = eeprom_image_buf;
        p += off;
        memcpy(p, src, len);
        p = eeprom_image_buf;
        p += woff;
        while (len > 0) {
            eeprom_write_word(0, eeprom_image_buf, woff);
            eeprom_commit_delay();
            eeprom_write_word(1, 0, 0);
            if (eeprom_verify_word(p, woff) != 1) {
                ok = 0;
                break;
            }
            len -= 2;
            woff += 2;
            if (len > 0)
                p += 2;
        }
    }
    return ok;
}

/* Read the word at off back from the EEPROM into a scratch image and compare it with the two bytes at expect. */
uint8_t eeprom_verify_word(uint8_t *expect, uint8_t off)
{
    uint8_t tmp[EEPROM_IMAGE_SIZE];
    uint8_t *p = 0;
    uint8_t ok = 1;

    if (expect == 0)
        ok = 0;
    if (ok) {
        eeprom_read_words_rel(tmp, off);
        p = tmp;
        p += off;
        if (memcmp(expect, p, 2))
            ok = 0;
        else
            ok = 1;
    }
    return ok;
}

/* Read len bytes (whole words) at off into the image buffer; returns the buffer address of off. */
uint8_t *eeprom_read_image(uint8_t off, int len)
{
    uint8_t *p;

    p = eeprom_image_buf;
    p += off;
    if (off & 1)
        off--;
    while (len > 0) {
        eeprom_read_words_rel(eeprom_image_buf, off);
        off += 2;
        len -= 2;
    }
    return p;
}

/* 1 when the three signature words of the EEPROM image are in place. */
uint8_t eeprom_signature_valid(void)
{
    uint16_t *sig0;
    uint16_t *sig90;
    uint16_t *sig18;
    uint8_t ok = 1;

    sig0 = (uint16_t *)eeprom_read_image(0x00, 2);
    sig90 = (uint16_t *)eeprom_read_image(0x90, 2);
    sig18 = (uint16_t *)eeprom_read_image(0x18, 2);
    if (sig0 == 0 || sig90 == 0 || sig18 == 0)
        ok = 0;
    if (ok) {
        if (*sig0 != EEPROM_SIG_WORD_0 || *sig90 != EEPROM_SIG_WORD_90 || *sig18 != EEPROM_SIG_WORD_18)
            ok = 0;
        else
            ok = 1;
    }
    return ok;
}
