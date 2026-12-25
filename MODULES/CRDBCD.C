/* CRDBCD.C -- Card BCD pack/decode, record build.
 * Window 6f, logical 5A6F-6703; 15 C function(s).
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



#include <STRING.H>







#include "CPUZ180.H"
#include "CRDBCD.H"
#include "SLE4406.H"

#define REPLY_COPY_B1(req) _asm(_HL = ((req) + 1), "\tex\tde,hl", "\tld\thl,(_card_op_reply_buf)", "\tld\ta,(de)", "\tld\t(hl),a")



#define Q_P1P2(req)  (*(uint16_t *)((req) + 5 + 1 + 1))




/* ---- functions this module calls ---- */
extern uint8_t card_type_match_lookup(const uint8_t *ctx, uint8_t *rec);
extern uint16_t  swap_byte_pair();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
void bcd_u32_to_packed(uint32_t v, uint8_t *out);
uint8_t digit_value_to_code(uint8_t v);
void card_u8_to_bcd3_5c06(uint8_t v, uint8_t *out);
uint32_t card_bcd_u32_pack_accum(uint32_t v);
int16_t card_value_decode_4b_table(const uint8_t *cells);
int32_t card_value_decode_times(const uint8_t *ctx);
void card_record_build_bcd_9x(const uint8_t *ctx, uint8_t *out);
void card_record_copy_pair_0_7(uint8_t *src, uint8_t *dst);
uint8_t card_rec_build_match_type(const uint8_t *ctx);
uint8_t card_sec_bitmap_build(const uint8_t *ctx);
uint8_t card_sec_bm_even_inv_out(uint8_t *out);
uint8_t card_sec_bm_odd_inv_out(uint8_t *out);
uint16_t card_security_next_set_idx(void);
void card_sec_verify_cmp_large(const uint8_t *ctx, long units);
uint8_t card_sec_bitmap_apply_cmp(const uint8_t *data13);

void bcd_u32_to_packed(uint32_t v, uint8_t *out)
{
    uint32_t div = 1000000000UL;
    while (div > 0) {
        uint32_t d = v / div;
        *out = (uint8_t)d << 4;
        v -= d * div;
        div /= 10;
        d = v / div;
        *out |= (uint8_t)d;
        v -= d * div;
        div /= 10;
        out++;
    }
}

uint8_t digit_value_to_code(uint8_t v)
{
    if (v > 9)
        return ((uint8_t)(v + 0xf6)) | 0x10;
    return v;
}

void card_u8_to_bcd3_5c06(uint8_t v, uint8_t *out)
{
    *out = v / 100;
    v -= *out * 100;
    out++;
    *out = v / 10;
    v -= *out * 10;
    *out = (*out << 4) | v;
}

uint32_t card_bcd_u32_pack_accum(uint32_t v)
{
    uint8_t b[5];

    bcd_u32_to_packed(v, b);
    return ((uint32_t)b[1] << 24) + ((uint32_t)b[2] << 16) + ((uint32_t)b[3] << 8) + b[4];
}

int16_t card_value_decode_4b_table(const uint8_t *cells)
{
    int i;
    int sum;
    uint8_t pad;
    int x;
    struct { uint16_t w; uint8_t b; } t[4];

    sum = 0;
    i = 0;
    for (; i < 4; i++) {
        t[i].b = popcount8(cells[i]) >> 1;
        t[i].w = card_unit_weight[i] * t[i].b;
        sum += t[i].w;
    }
    x = popcount8(cells[4]) * card_unit_weight[4];
    return sum + x;
}

int32_t card_value_decode_times(const uint8_t *ctx)
{
    return (int16_t)card_value_decode_4b_table(ctx + 8) * card_mult;
}

void card_record_build_bcd_9x(const uint8_t *ctx, uint8_t *out)
{
    uint8_t d;
    uint8_t b[4];
    const uint8_t *q;
    const uint8_t *c;

    q = ctx + 3;
    c = ctx;
    out[0] = 0x90;
    card_u8_to_bcd3_5c06(c[2], b);
    out[0] |= b[0];
    out[1] = b[1];
    d = digit_value_to_code(q[0] >> 4);
    out[2] = d;
    d = digit_value_to_code((uint8_t)(q[0] & 0x0f));
    out[3] = d;
    card_u8_to_bcd3_5c06(c[1], b);
    out[4] = (b[0] << 4) | (b[1] >> 4);
    out[5] = b[1] << 4;
    bcd_u32_to_packed(((uint32_t)q[1] << 16) + ((uint32_t)q[2] << 8) + q[3], b);
    out[5] |= b[1] >> 4;
    out[6] = (b[1] << 4) | (b[2] >> 4);
    out[7] = (b[2] << 4) | (b[3] >> 4);
    out[8] = (b[3] << 4) | (b[4] >> 4);
    out[9] = (b[4] << 4) | 0x0e;
}

void card_record_copy_pair_0_7(uint8_t *src, uint8_t *dst)
{
    uint8_t *q = src + 3;
    uint8_t *p = src;
    *dst = *p;
    *(dst + 1) = *(q + 4);
}

uint8_t card_rec_build_match_type(const uint8_t *ctx)
{
    uint8_t r;
    card_record_build_bcd_9x(ctx, card_status_record_buf);
    r = card_type_match_lookup(ctx, card_status_record_buf);
    return r;
}

uint8_t card_sec_bitmap_build(const uint8_t *ctx)
{
    int i;
    uint8_t d;
    const uint8_t *q;
    uint8_t ok;

    ok = 1;
    q = ctx + 8;
    memset(card_sec_bm.raw, 0, 10);
    if ((d = (q[0] >> 2 ^ q[0]) & 0x18) != 0) {
        card_sec_bm.raw[0] = d | d << 2;
        card_sec_bm.raw[1] = card_sec_bm.raw[0] & q[0];
        ok = 0;
    }
    for (i = 1; i < 4; i++) {
        if ((d = (*++q >> 4 ^ *q) & 0x0f) != 0) {
            card_sec_bm.raw[2 * i] = d | d << 4;
            ((card_sec_bm.raw + 2 * i))[1] = card_sec_bm.raw[2 * i] & q[0];
            ok = 0;
        }
    }
    return ok;
}

uint8_t card_sec_bm_even_inv_out(uint8_t *out)
{
    uint8_t any = 0;
    uint8_t i;
    for (i = 0; i < 5; i++) {
        any |= card_sec_bm.raw[2 * i];
        *out++ = (uint8_t)~card_sec_bm.raw[2 * i];
    }
    return any;
}

uint8_t card_sec_bm_odd_inv_out(uint8_t *out)
{
    uint8_t any = 0;
    uint8_t i;
    for (i = 0; i < 5; i++) {
        any |= ((card_sec_bm.raw + 2 * i))[1];
        *out++ = (uint8_t)~((card_sec_bm.raw + 2 * i))[1];
    }
    return any;
}

uint16_t card_security_next_set_idx(void)
{
    while (card_sec_idx < 5) {
        if (((card_sec_bm.raw + 2 * card_sec_idx))[1] != 0)   /* base+2*idx then +1 (ROM addr order) */
            return (uint16_t)((card_sec_idx++) + 8);   /* frameless: inc (8806) in place, old+8 */
        card_sec_idx++;
    }
    return 0;
}

void card_sec_verify_cmp_large(const uint8_t *ctx, long units)
{
    int i;
    int t;
    uint8_t avail;
    uint8_t k;
    uint8_t b[5];

    i = 0;
    memcpy(card_sec_ref.raw, ctx, 13);
    memset(card_sec_bm.raw, 0, 10);
    memcpy(b, ctx + 8, 5);
    units = (card_mult + units - 1) / card_mult;
    while (units > 0) {
        if (i < 4) {
            t = popcount8(b[i + 1]) * card_unit_weight[i + 1];
            if (i < 3)
                t >>= 1;
            if (b[i] != 0) {
                if (t <= units) {
                    k = (card_unit_weight[i] - t + units) / card_unit_weight[i];
                    if (!i)
                        avail = popcount8(b[i] & 0x78) >> 1;
                    else
                        avail = popcount8(b[i]) >> 1;
                    if (k > avail)
                        k = avail;
                    if (!i) {
                        card_sec_bm.raw[2 * i] = b[i] & __bitmask_n(k, b[i]) & 0x60;
                        card_sec_bm.raw[2 * i] |= card_sec_bm.raw[2 * i] >> 2;
                    } else {
                        card_sec_bm.raw[2 * i] = b[i] & __bitmask_n(k, b[i]) & 0xf0;
                        card_sec_bm.raw[2 * i] |= card_sec_bm.raw[2 * i] >> 4;
                    }
                    units -= card_unit_weight[i] * k;
                    if (units < 0) {
                        ((card_sec_bm.raw + 2 * i))[1] = card_sec_bm.raw[2 * i];
                        units += card_unit_weight[i] - t;
                        b[i + 1] = 0xff;
                    }
                }
            }
            i++;
        } else {
            card_sec_bm.f.card_sec_last_cell_bits = __bitmask_n((uint8_t)(units / card_unit_weight[4]), b[4]) & b[4];
            units = 0;
        }
    }
}

uint8_t card_sec_bitmap_apply_cmp(const uint8_t *data13)
{
    int i;
    for (i = 0; i < 5; i++) {
        card_sec_ref.f.card_sec_ref_cells[i] &= ~card_sec_bm.raw[2 * i];
        if (((card_sec_bm.raw + 2 * i))[1] != 0)
            card_sec_ref.f.card_sec_ref_cells[i + 1] |= 0xff;
    }
    if (memcmp(data13, card_sec_ref.raw, 13) == 0)
        return 1;
    return 0;
}
