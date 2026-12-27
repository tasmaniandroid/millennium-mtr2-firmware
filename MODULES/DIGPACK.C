/* DIGPACK.C -- Packed-digit and nibble helpers: unpack/append/copy/count/convert.
 * 10 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CALL.H"
#include "CARD.H"
#include "GLOBALS.H"

struct sm_rec {                     /* *sm_cba5 */
    uint8_t  reply_task;    /* +0 */
    uint16_t reply_mask;    /* +1 */
    uint8_t  unk_03[3];
    uint8_t  mode;          /* +6 */
    uint8_t  unk_07;
    uint8_t  asci_cfg;      /* +8 */
    struct sm_cfg *prof;    /* +9 */
    uint16_t pause_ticks;   /* +0xb */
    uint8_t  seq_0d[3];     /* +0d  [1],[2] -> 926a/926b */
    uint8_t  tx_10[3];      /* +10  [1],[2] -> 9262/9263 */
};

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "DIGPACK.H"

/* ---- functions this module calls ---- */
extern uint8_t timer_slot_start(uint8_t, uint16_t, uint16_t, uint16_t, uint16_t, uint32_t *);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
uint8_t nibble_unpack(const uint8_t *src, uint8_t *dst, uint8_t n);
uint8_t nibbles_unpack_count(uint8_t *src, uint8_t *dst, uint8_t a, uint8_t b);
void packed_digits_append_keyed(uint8_t *d, uint8_t *s, uint8_t n, uint8_t key);
void ctrl_code_translate_copy(uint8_t *dst, uint8_t *src, char count);
uint8_t packed_digits_append_bcd(uint8_t *d, uint8_t *s, uint8_t n);
void nibble_copy_range(uint8_t *dst, uint8_t dstidx, uint8_t *src, uint8_t srcidx, uint8_t count);
uint8_t nibble_count_to_terminator(uint8_t *p, uint8_t max, uint8_t term);
uint8_t nibble_append_bounded(uint8_t *dst, uint8_t dmax, uint8_t *src, uint8_t smax, uint8_t term);
uint8_t nibble_insert_bounded(uint8_t *dst, uint8_t dmax, uint8_t *src, uint8_t smax, uint8_t at, uint8_t term);
void packed_digit_code_convert(uint8_t *dst, uint8_t *src, uint8_t cnt, uint8_t val);

uint8_t nibble_unpack(const uint8_t *src, uint8_t *dst, uint8_t n)
{
    uint8_t cnt = 0;

    while (n > 0) {
        if ((*dst++ = (uint8_t)((*src & 0xf0) >> 4)) == 0)
            return cnt;                 /* the stored 0 is the terminator */
        if ((*dst++ = *src++ & 0x0f) == 0 || --n == 0) {
            *dst = 0;
            return ++cnt;           /* pre-inc returns the new cnt in A (no reload), matching ROM */
        }
        cnt += 2;
        n--;
    }
    *dst = 0;
    return cnt;
}

uint8_t nibbles_unpack_count(uint8_t *src, uint8_t *dst, uint8_t a, uint8_t b)
{
    uint8_t i, end, v, cnt;
    v = 0xff;
    cnt = 0;
    end = a + b - 1;
    src += b >> 1;
    for (i = b; i <= end && v != 0; i++) {
        v = (i & 1) ? (*src++ & 0x0f) : (*src >> 4);
        *dst++ = v;
        if (v != 0)
            cnt++;
    }
    return cnt;
}

void packed_digits_append_keyed(uint8_t *d, uint8_t *s, uint8_t n, uint8_t key)
{
    uint8_t i, t;
    i = 0;
    while (n > 0) {
        if (*s == key)
            break;
        if (i & 1) {
            t = *d & 0xf;
            if (t == key) {
                *d = *d & 0xf0;
                *d++ |= *s;
                s++;
                n--;
            } else {
                d++;
            }
        } else {
            t = (*d & 0xf0) >> 4;
            if (t == key) {
                *d = *d & 0xf;
                t = *s << 4;
                *d |= t;
                s++;
                n--;
            }
        }
        i++;
    }
}

/* ctrl_code_translate_copy: a ctrl routine between packed routines -- the ROM places it here (link order kept) */

void ctrl_code_translate_copy(uint8_t *dst, uint8_t *src, char count)
{
    while (count-- > 0) {
        switch (*src) {
        case 0x00: *dst++ = 0x0e; break;
        case 0x0a: *dst++ = 0x00; break;
        default:   *dst++ = *src; break;
        }
        src++;
    }
}

uint8_t packed_digits_append_bcd(uint8_t *d, uint8_t *s, uint8_t n)
{
    uint8_t i = 0;
    for (i = 0; n > 0 && *s; i++) {
        if (i & 1) {
            if ((*d & 0xf) == 0xe) {
                *d = *d & 0xf0;
                if (*s != 10)
                    *d = *d | *s;
                s++;
                n--;
            }
            d++;
        } else {
            if ((*d & 0xf0) == 0xe0) {   /* 2.12: byte compare (2.11 widened to 16 bits) */
                *d = *d & 0xf;
                if (*s != 10)
                    *d = (*s << 4) | *d;
                s++;
                n--;
            }
        }
    }
    return i;
}

void nibble_copy_range(uint8_t *dst, uint8_t dstidx, uint8_t *src, uint8_t srcidx, uint8_t count)
{
    uint8_t nib;

    if ((uint32_t)(uint16_t)dst == (uint32_t)(uint16_t)src && dstidx > srcidx) {
        srcidx = count - 1 + srcidx;
        dstidx = count - 1 + dstidx;
        src += srcidx >> 1;
        dst += dstidx >> 1;
        while (count--) {
            nib = (srcidx-- & 1) ? (*src & 0x0f) : (*src-- >> 4);
            if (dstidx-- & 1) {
                *dst = *dst & 0xf0;
                *dst = *dst | nib;
            } else {
                *dst = *dst & 0x0f;
                *dst-- |= nib << 4;
            }
        }
    } else {
        src += srcidx >> 1;
        dst += dstidx >> 1;
        while (count--) {
            nib = (srcidx++ & 1) ? (*src++ & 0x0f) : (*src >> 4);
            if (dstidx++ & 1) {
                *dst = *dst & 0xf0;
                *dst++ |= nib;
            } else {
                *dst = *dst & 0x0f;
                *dst |= nib << 4;
            }
        }
    }
}

uint8_t nibble_count_to_terminator(uint8_t *p, uint8_t max, uint8_t term)
{
    uint8_t cur;
    uint8_t cnt;
    cnt = 0;
    cur = ~term;
    while (cnt < max && cur != term) {
        cur = (cnt & 1) ? (*p++ & 0x0f) : (*p >> 4);
        if (cur != term)
            cnt++;
    }
    return cnt;
}

uint8_t nibble_append_bounded(uint8_t *dst, uint8_t dmax, uint8_t *src, uint8_t smax, uint8_t term)
{
    uint8_t dn;
    uint8_t sn;

    dn = nibble_count_to_terminator(dst, dmax, term);   /* 0x55cd; in-window literal = portable across the 52/53/54 overlap */
    sn = nibble_count_to_terminator(src, smax, term);
    if (dn + sn <= dmax) {
        nibble_copy_range(dst, dn, src, 0, sn);   /* 0x53cc */
        return 1;
    }
    return 0;
}

uint8_t nibble_insert_bounded(uint8_t *dst, uint8_t dmax, uint8_t *src, uint8_t smax, uint8_t at, uint8_t term)
{
    uint8_t dn;
    uint8_t sn;

    dn = nibble_count_to_terminator(dst, dmax, term);
    sn = nibble_count_to_terminator(src, smax, term);
    if (dn + sn <= dmax) {
        if (dn > at) {
            nibble_copy_range(dst, at + sn, dst, at, dn - at);
            nibble_copy_range(dst, at, src, 0, sn);
        } else {
            nibble_copy_range(dst, dn, src, 0, sn);
        }
        return 1;
    }
    return 0;
}

void packed_digit_code_convert(uint8_t *dst, uint8_t *src, uint8_t cnt, uint8_t val)
{
    uint8_t x1;
    uint8_t x2;
    uint8_t x3;
    uint8_t i;
    uint8_t n;

    if (val == 0x0e) {
        x1 = 0;
        x2 = 0x0a;
        x3 = 0;
    } else {
        x1 = 0;
        x2 = 0;
        x3 = 0x0a;
    }
    x1 = (val == 0x0e) ? 0 : 0x0e;
    i = 0;
    while (i < cnt) {
        if (i & 1) {
            n = *src & 0x0f;
            if (n == x1)
                n = val;
            else if (n == x2)
                n = x3;
            *dst = *dst & 0xf0;
            *dst = *dst | n;
            dst++;
            src++;
        } else {
            n = *src & 0xf0;
            if ((x1 << 4) == n)
                n = val << 4;
            else if ((x2 << 4) == n)
                n = x3 << 4;
            *dst = *dst & 0x0f;
            *dst = *dst | n;
        }
        i++;
    }
}
