/* BYTECVT.C -- BCD unpack to ASCII/digit bytes, Luhn check digit, digit count; heap free-and-clear; big/little-endian 2/3/4-byte <-> u32 conversions; u32 to packed BCD and BCD digit accumulate step.
 * Window 72, logical 6F9D-7A9C; 19 C function(s).
 */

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
#include "DT6.H"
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
#include "NVSTORE.H"
#include "GLOBALS.H"
#include "BYTECVT.H"
#include "SATINC.H"




#include <STRING.H>



#undef rhw_hdr

/* ---- functions this module calls ---- */
extern void free(void *);

/* ---- functions defined in this module ---- */
void bcd_unpack_to_ascii(const uint8_t *src, uint8_t *dst, uint8_t n);
void bcd_unpack_to_digit_bytes(const uint8_t *src, uint8_t *dst, uint8_t n);
uint8_t bcd_luhn_check_digit(const uint8_t *digits, uint8_t n, uint8_t kind);
uint8_t bcd_count_digits(const uint8_t *p);
void heap_free_and_clear_ptr(void **p);
uint32_t bytes4_be_to_u32(const uint8_t *p);
uint32_t bytes3_be_to_u32(const uint8_t *p);
uint32_t bytes2_be_to_u32(const uint8_t *p);
void u32_to_bytes4_be(uint32_t v, uint8_t *p);
void u32_to_bytes3_be(uint32_t v, uint8_t *p);
void u32_to_bytes2_be(uint32_t v, uint8_t *p);
uint32_t bytes4_le_to_u32(const uint8_t *p);
uint32_t bytes3_le_to_u32(const uint8_t *p);
uint32_t bytes2_le_to_u32(const uint8_t *p);
void u32_to_bytes4_le(uint32_t v, uint8_t *p);
void u32_to_bytes3_le(uint32_t v, uint8_t *p);
void u32_to_bytes2_le(uint32_t v, uint8_t *p);
uint8_t u32_to_packed_bcd(uint32_t v, uint8_t *out, uint8_t maxlen);
uint8_t bcd_digit_accum_step(uint8_t x);

void bcd_unpack_to_ascii(const uint8_t *src, uint8_t *dst, uint8_t n)   /* 6f9d */
{
    uint8_t d;
    uint8_t i;
    memset(dst, 0, n + 1);
    i = 0;
    while (i < n) {
        d = *src >> 4;
        if (d == 10) *dst = 0x30; else *dst = d + 0x30;
        dst++;
        i++;
        if (i < n) {
            d = *src & 0x0f;
            if (d == 10) *dst = 0x30; else *dst = d + 0x30;
            dst++;
            i++;
        }
        src++;
    }
}

void bcd_unpack_to_digit_bytes(const uint8_t *src, uint8_t *dst, uint8_t n)   /* 706a */
{
    uint8_t i;
    uint8_t d;
    for (i = 0; i < n; i++) {
        d = (src[i] >> 4) & 0x0f;
        if (d >= 10) d = 0;
        dst[i] = (d << 4) & 0x0f;
        d = src[i] & 0x0f;
        if (d >= 10) d = 0;
        dst[i] |= d;
    }
}

uint8_t bcd_luhn_check_digit(const uint8_t *digits, uint8_t n, uint8_t kind)
{
    uint8_t parity, sum, t, i;

    sum = 0;
    digits = digits + (uint8_t)(n - 1);
    if (kind == 1)
        parity = 1;
    else
        parity = 0;

    for (i = 1; i <= n; i++) {
        if (((i & 1) ^ parity) == 1) {
            t = (uint8_t)((*digits-- & 0x0f) * 2);
            if (t >= 10)
                sum += t % 10 + 1;
            else
                sum += t;
        } else {
            sum += *digits-- & 0x0f;
        }
    }
    sum = 10 - sum % 10;
    if (sum == 10)
        sum = 0;
    return sum;
}

uint8_t bcd_count_digits(const uint8_t *p)   /* 71dc */
{
    const uint8_t *q;
    uint8_t n;
    uint8_t hi, lo;
    n = 0;
    q = p;
    hi = (*q & 0xf0) >> 4;
    lo = *q & 0x0f;
    while (hi || lo) {
        if (!hi) break;
        u8_inc_saturate(&n);
        if (!lo) break;
        u8_inc_saturate(&n);
        q++;
        hi = (*q & 0xf0) >> 4;
        lo = *q & 0x0f;
    }
    return n;
}

void heap_free_and_clear_ptr(void **p)
{
    if (*p) {
        free(*p);
        *p = 0;
    }
}

uint32_t bytes4_be_to_u32(const uint8_t *p)   /* 72a7 */
{
    uint32_t v = 0;
    v = p[0];
    v = (v << 8) | p[1];
    v = (v << 8) | p[2];
    v = (v << 8) | p[3];
    return v;
}

uint32_t bytes3_be_to_u32(const uint8_t *p)   /* 7377 */
{
    uint32_t v = 0;
    v = p[0];
    v = (v << 8) | p[1];
    v = (v << 8) | p[2];
    return v;
}

uint32_t bytes2_be_to_u32(const uint8_t *p)
{
    uint32_t v = 0;
    v = p[0];
    v = (v << 8) | p[1];
    return v;
}

void u32_to_bytes4_be(uint32_t v, uint8_t *p)   /* 7485 */
{
    p[0] = (v & 0xff000000UL) >> 24;
    p[1] = (v & 0xff0000UL) >> 16;
    p[2] = (v & 0xff00UL) >> 8;
    p[3] = v & 0xffUL;
}

void u32_to_bytes3_be(uint32_t v, uint8_t *p)
{
    p[0] = (v & 0xff0000UL) >> 16;
    p[1] = (v & 0xff00UL) >> 8;
    p[2] = v & 0xffUL;
}

void u32_to_bytes2_be(uint32_t v, uint8_t *p)
{
    p[0] = (v & 0xff00UL) >> 8;
    p[1] = v & 0xffUL;
}

uint32_t bytes4_le_to_u32(const uint8_t *p)   /* 75d9 */
{
    uint32_t v = 0;
    v = p[3];
    v = (v << 8) | p[2];
    v = (v << 8) | p[1];
    v = (v << 8) | p[0];
    return v;
}

uint32_t bytes3_le_to_u32(const uint8_t *p)   /* 76a9 */
{
    uint32_t v = 0;
    v = p[2];
    v = (v << 8) | p[1];
    v = (v << 8) | p[0];
    return v;
}

uint32_t bytes2_le_to_u32(const uint8_t *p)
{
    uint32_t v = 0;
    v = p[1];
    v = (v << 8) | p[0];
    return v;
}

void u32_to_bytes4_le(uint32_t v, uint8_t *p)   /* 77b7 */
{
    p[0] = v & 0xffUL;
    p[1] = (v & 0xff00UL) >> 8;
    p[2] = (v & 0xff0000UL) >> 16;
    p[3] = (v & 0xff000000UL) >> 24;
}

void u32_to_bytes3_le(uint32_t v, uint8_t *p)
{
    p[0] = (v & 0xff00UL) >> 8;
    p[1] = (v & 0xff0000UL) >> 16;
    p[2] = (v & 0xff000000UL) >> 24;
}

void u32_to_bytes2_le(uint32_t v, uint8_t *p)
{
    p[0] = (v & 0xff0000UL) >> 16;
    p[1] = (v & 0xff000000UL) >> 24;
}

uint8_t u32_to_packed_bcd(uint32_t v, uint8_t *out, uint8_t maxlen)   /* 7917 */
{
    uint8_t i;
    uint8_t d;
    uint8_t len;
    uint8_t half;
    i = 0;
    do {
        d = v % 10;
        half = i >> 1;
        if (i & 1)
            out[half] = (out[half] & 0x0f) | (d << 4);
        else
            out[half] = d;
        v /= 10;
        i++;
    } while (v != 0);
    len = (i + 1) >> 1;
    while (len < maxlen)
        out[len++] = 0;
    half = len;
    i = 0;
    while ((len >> 1) != i) {
        d = out[i];
        out[i] = out[len - i - 1];
        out[len - i - 1] = d;
        i++;
    }
    return half;
}

uint8_t bcd_digit_accum_step(uint8_t x)
{
    return (uint16_t)((uint16_t)x >> 4) * (uint16_t)10 + (x & 0xf);
}
