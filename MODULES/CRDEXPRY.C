/* CRDEXPRY.C -- Card expiry compare against RTC, plus card type table find by prefix (card_type_find_by_prefix).
 * Window 30, logical 78E8-7FFF; 5 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_card_type_tbl_find_prefix
	.public	_expiry_compare_rtc
#endasm

#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern uint8_t bcd_luhn_check_digit(uint8_t *a, uint8_t b, uint8_t c);

#include "TCB.H"
#include "SLOTTAB.H"
#include "REC33.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "PCHANREC.H"
#include "NCCRING.H"
#include "NCCQUEUE.H"
#include "DESCBLK.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "PMSG.H"
#include "PCHANQ.H"
#include "NVHDR.H"
#include "NCCRECS.H"
#include "NCCPROV.H"
#include "NCCFRAME.H"
#include "DIALTYPE.H"
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "EEPROM.H"
#include "GLOBALS.H"


#include "CPUZ180.H"
#include "CRDEXPRY.H"
#include "SWPTRK2.H"

#undef Y

#undef M







/* ---- functions this module calls ---- */


/* ---- functions defined in this module ---- */
uint8_t expiry_compare_rtc(uint8_t *t, uint8_t n, uint8_t m, uint8_t *o);
uint8_t card_type_nibble_match(const uint8_t *p, uint8_t n, uint8_t x);
uint8_t expiry_vs_rtc_check(uint16_t e);
uint8_t expiry_tab_match(uint8_t *p, uint8_t t, uint8_t f);
uint8_t card_type_tbl_find_prefix(uint8_t *b, uint8_t start, uint8_t sub);

uint8_t expiry_compare_rtc(uint8_t *t, uint8_t n, uint8_t m, uint8_t *o)
{
    uint8_t res;
    uint8_t k;
    uint8_t rev;
    uint8_t type;
    uint8_t bin3[3];
    uint8_t off;
    uint8_t *pp;
    uint8_t *q;
    uint8_t *r;
    res = 1;
    pack_nibbles_to_bytes(6, t + 1, bin3);
    *o = 0;
    do {
        *o = card_type_tbl_find_prefix(bin3, *o, 0xff);
        if (*o != 0xff) {
            res = 0;
            type = card_type_tbl.card36[*o].t6;
            if (type == 1 && n < m) {
                *o = *o + 1;
                res = 2;
            } else if (type != 1 && !(n < m)) {
                *o = *o + 1;
                res = 2;
            } else {
                if (type == 1 || type == 8)
                    k = 1;
                else
                    k = 2;
                if (!card_type_nibble_match(t, n, k)) {
                    res = 3;
                    break;
                }
                off = card_type_tbl.card36[*o].b8;
                pp = t + (uint8_t)(n - 1) + off;
                if (off) {
                    if (*pp == 0) {
                        res = 2;
                        break;
                    }
                    if (expiry_vs_rtc_check((uint16_t)pp))
                        res = 4;
                } else {
                    if ((*pp & 0x0f) == 0x0d)
                        pp++;
                }
                if (line_sub == 6)
                    q = t + (uint8_t)(n - 1);
                else
                    q = pp;
                if ((*q & 0x0f) == 0x0d)
                    q++;
                else
                    q += 4;
                rev = card_type_tbl.card36[*o].f & 2;
                if (*q == 0) {
                    res = 2;
                    break;
                }
                if (!expiry_tab_match(q, *o, rev)) {
                    res = 5;
                    break;
                }
                off = card_type_tbl.card36[*o].b9;
                if (off) {
                    r = t + (uint8_t)(n - 1) + off;
                    if (*r == 0) {
                        res = 2;
                        break;
                    }
                    if (!expiry_vs_rtc_check((uint16_t)r))
                        res = 6;
                }
                break;
            }
        }
    } while (*o != 0xff);
    return res;
}

/* card_type_nibble_match: a card routine between expiry routines -- the ROM places it here (link order kept) */

uint8_t card_type_nibble_match(const uint8_t *p, uint8_t n, uint8_t x)
{
    uint8_t r;
    uint8_t nib;
    uint8_t res;
    nib = *(p + n - 2) & 0xf;
    res = bcd_luhn_check_digit(p + 1, n - 3, x);
    if (nib == res)
        r = 1;
    else
        r = 0;
    return r;
}

uint8_t expiry_vs_rtc_check(uint16_t e)
{
    uint8_t r;
    uint16_t b;
    uint16_t a;
    a = 0;
    ((uint8_t *)&a)[1] = rtc_date_time_bytes.raw[0];
    ((uint8_t *)&a)[0] = rtc_date_time_bytes.f.rtc_month;
    b = track2_parse_expiry_yymm(e);
    if (a > b)
        r = 1;
    else
        r = 0;
    return r;
}

uint8_t expiry_tab_match(uint8_t *p, uint8_t t, uint8_t f)
{
    uint16_t b;
    uint16_t a;
    uint8_t done;
    uint8_t i;
    uint8_t res;
    res = 1;
    ((uint8_t *)&a)[1] = card_type_tbl.card36[t].ent[0].a;
    ((uint8_t *)&a)[0] = card_type_tbl.card36[t].ent[0].b;
    if (a != 0 && (*p & 0x0f) != 0x0d) {
        ((uint8_t *)&b)[1] = *p++ & 0x0f;
        ((uint8_t *)&b)[1] <<= 4;
        ((uint8_t *)&b)[1] |= *p++ & 0x0f;
        ((uint8_t *)&b)[0] = *p++ & 0x0f;
        ((uint8_t *)&b)[0] <<= 4;
        ((uint8_t *)&b)[0] |= 0x0e;
        done = 0;
        i = 0;
        while (done != 1) {
            ((uint8_t *)&a)[1] = card_type_tbl.card36[t].ent[i].a;
            ((uint8_t *)&a)[0] = card_type_tbl.card36[t].ent[i].b;
            if (f) {
                if (a == b) {
                    done = 1;
                } else if (a == 0 || i >= 10) {
                    done = 1;
                    res = 0;
                }
            } else {
                if (a == b) {
                    done = 1;
                    res = 0;
                } else if (a == 0 || i >= 10) {
                    done = 1;
                }
            }
            i++;
        }
    }
    return res;
}

uint8_t card_type_tbl_find_prefix(uint8_t *b, uint8_t start, uint8_t sub)
{
    uint8_t res;
    uint8_t j;
    uint8_t i;
    uint32_t key = 0;
    uint32_t a = 0;
    uint32_t c = 0;

    ((uint8_t *)&key)[2] = b[0];
    ((uint8_t *)&key)[1] = b[1];
    ((uint8_t *)&key)[0] = b[2];
    res = 0xff;
    for (i = start; i <= 0x20; i++) {
        for (j = 0; j < 3; j++) {
            ((uint8_t *)&a)[2 - j] = card_type_tbl.card36[i].r0[j];
            ((uint8_t *)&c)[2 - j] = card_type_tbl.card36[i].r1[j];
        }
        line_sub = card_type_tbl.card36[i].t6;
        if (key <= c && key >= a) {
            if (sub == 0xff || line_sub == sub) {
                res = i;
                break;
            }
        }
    }
    return res;
}
