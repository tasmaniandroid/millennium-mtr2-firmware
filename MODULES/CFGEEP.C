/* CFGEEP.C -- EEPROM/config block access: save, verify, range read, validate, deselect.
 * 4 C function(s).
 */
#include "TYPES.H"

#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "CFGTYPE.H"
#include "APDUFN.H"
#include "CARD.H"
#include "EEPROM.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "EEPCFGRW.H"
#include "CFGEEP.H"
#include "TMRUPTM.H"

#include <STRING.H>

struct ptab;

struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
uint8_t config_save(const void *src, uint8_t off, uint16_t len);
uint8_t config_verify_word(const uint8_t *expected, uint8_t off);
uint16_t config_read_range(uint8_t off, int16_t len);
uint8_t config_validate(void);

uint8_t config_save(const void *src, uint8_t off, uint16_t len)
{
    uint8_t rv;
    uint8_t *p;
    uint8_t cur;
    rv = 1;
    p = 0;
    if (off & 1)
        cur = off - 1;
    else
        cur = off;
    if (!src)
        rv = 0;
    if ((uint16_t)off > 0x9c)
        rv = 0;
    if (rv) {
        p = (uint8_t *)&config_image;
        p = p + off;
        memcpy(p, src, len);
        p = (uint8_t *)&config_image;
        p = p + cur;
        while ((int16_t)len > 0) {
            eeprom_write_word(0, (uint8_t *)&config_image, cur);
            eeprom_commit_delay();
            eeprom_write_word(1, 0, 0);
            if (config_verify_word(p, cur) != 1) {
                rv = 0;
                break;
            }
            len -= 2;
            cur += 2;
            if ((int16_t)len > 0)
                p += 2;
        }
    }
    return rv;
}

uint8_t config_verify_word(const uint8_t *expected, uint8_t off)
{
    uint8_t buf[156];
    uint8_t *p;
    uint8_t ok;
    p = 0;
    ok = 1;
    if (expected == 0)
        ok = 0;
    if (ok) {
        eeprom_read_words_rel(buf, off);
        p = buf;
        p += off;
        if (memcmp(expected, p, 2) != 0)
            ok = 0;
        else
            ok = 1;
    }
    return ok;
}

uint16_t config_read_range(uint8_t off, int16_t len)
{
    uint8_t *p = (uint8_t *)&config_image;
    p += off;
    if (off & 1)
        off--;
    while (len > 0) {
        eeprom_read_words_rel(&config_image, off);
        off += 2;
        len -= 2;
    }
    return (uint16_t)p;
}

uint8_t config_validate(void)
{
    uint16_t *magic, *sig1, *sig2;
    uint8_t ok;
    ok = 1;
    magic = (uint16_t *)config_read_range(0, 2);
    sig1 = (uint16_t *)config_read_range(0x90, 2);
    sig2 = (uint16_t *)config_read_range(0x18, 2);
    if (!magic || !sig1 || !sig2)
        ok = 0;
    if (ok) {
        if (*magic != 0xa5c4 || *sig1 != 0x5a3b || *sig2 != 0x1f2e)
            ok = 0;
        else
            ok = 1;
    }
    return ok;
}
