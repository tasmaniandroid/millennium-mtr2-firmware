/* UTLCONV.C -- Config flush-if-stale, fixed-width ultoa, strtoul translate, nibble-code converters.
 * Window 57, logical 5202-5659; 5 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_nibble_codes_to_chars
	.public	_str_translate_strtoul
	.public	_config_blk_flush_if_stale
#endasm

#include "TYPES.H"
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
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "EEPROM.H"
#include "CDR.H"
#include "UI.H"
#include "CFGPOLL.H"
#include "CFGW2DC.H"
#include "RNGREC.H"
#include "STACLOSE.H"
#include "TMRSLOT.H"
#include "UTLCONV.H"






/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void config_blk_flush_if_stale(void);
int str_ultoa_fixed_width(uint8_t *buf, uint32_t v, int pos, uint8_t radix);
uint32_t str_translate_strtoul(uint8_t *s, uint8_t n);
void nibble_codes_to_digit_codes(uint8_t *d, uint8_t *s, uint8_t n);
uint8_t nibble_codes_to_chars(uint8_t *dst, const uint8_t *src);

void config_blk_flush_if_stale(void)
{
    uint32_t t;
    struct r57_rec *p;
    stats_close_time_fixed_args((uint8_t *)&t, 1);
    if (!rec_b2d2_hdr.w) {
        timer_cancel(1, 0x20, 0xc000);
        if (route_entry_pool.f.config_blk_stale_flag) {
            config_blk_b2dc_init_cksum();
            timer_slot_start(1, 0x20, 0x10, (uint8_t *)&t, 0, 0);
        }
    } else if (!route_entry_pool.f.config_blk_stale_flag) {
        ring_post_pending_class25(1);
        timer_cancel(1, 0x20, 0xc000);
    } else {
        p = timer_cancel_by_key(1, 0x20, 0xc000);
        if (!(p && p->x == t)) {
            if (!p || p->x > dl_schedule_timer_arg.sl)
                timer_slot_start(1, 0x20, 0x10, (uint8_t *)&t, 0, 0);
            else
                config_blk_b2dc_wr_flagged(1);
        }
    }
}

int str_ultoa_fixed_width(uint8_t *buf, uint32_t v, int pos, uint8_t radix)
{
    uint32_t div, q;
    int count;
    count = 0;
    div = 1;
    do {
        count++;
        q = v % (div * radix);
        buf[--pos] = digit_tab_00e6[(uint8_t)(q / div)];
        v -= q;
        div *= radix;
    } while (v);
    if (radix == 16) {
        buf[--pos] = 'x';
        buf[pos] = '0';
        count += 2;
    }
    return count;
}

uint32_t str_translate_strtoul(uint8_t *s, uint8_t n)
{
    uint8_t buf[32];
    uint8_t i;
    i = 0;
    while (i < n) {
        if (!*s)
            break;
        buf[i] = vfd_glyph_tab[*s++];
        i++;
    }
    buf[i] = 0;
    return strtoul(buf, 0, 10);
}

void nibble_codes_to_digit_codes(uint8_t *d, uint8_t *s, uint8_t n)
{
    while (n-- > 0) {
        if (((*s >> 4) & 0xf) == 0xe) {
            *d = 0;
            break;
        }
        if (*s & 0xf0)
            *d++ = (*s >> 4) & 0xf;
        else
            *d++ = 10;
        if ((*s & 0xf) == 0xe) {
            *d = 0;
            break;
        }
        if (*s & 0xf)
            *d++ = *s & 0xf;
        else
            *d++ = 10;
        s++;
    }
}

uint8_t nibble_codes_to_chars(uint8_t *dst, const uint8_t *src)
{
    uint8_t hi, lo;
    uint8_t n = 0;
    for (;;) {
        hi = (uint16_t)*src >> 4;
        lo = *src & 0xf;
        if (hi <= 9) {
            *dst++ = nib_char_tab_3212[hi];
            n++;
            if (lo <= 9) {
                *dst++ = nib_char_tab_3212[lo];
                n++;
                src++;
                continue;
            }
        }
        break;
    }
    *dst = 0;
    return n;
}

/* ---- CONST-pool tables owned by this module (CONSTPL plan B, step4_link.md): segment CONST, pool order =
 * link order of the owners' CONST contributions */
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)
#ifndef W16
#define W16(v) ((v) & 0xff), (((v) >> 8) & 0xff)
#endif
#ifndef W32
#define W32(v) ((v) & 0xff), (((v) >> 8) & 0xff), (((v) >> 16) & 0xff), (((v) >> 24) & 0xff)
#endif
/* 3212-321b (10 B) nibble code -> digit index */
#pragma SEG(DATA,CONST)
const uint8_t nib_char_tab_3212[10] = {
    0x0a, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09   /* 3212 .......... */
};
#pragma SEG(DATA,DATA)

