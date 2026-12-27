/* CRDTYPE.C -- Card type match/prefix lookup and SCard DES key check/encrypt.
 * 10 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
struct des_ks;
extern int des_key_schedule(uint8_t *key, struct des_ks *ks);
extern void des_encrypt_block();
extern int16_t card_value_decode_4b_table();
extern void card_async_task27_notify();

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

struct stats_blk { uint8_t sum; struct stats_sub sub; uint16_t cnt; };

#include "CRDBCD.H"
#include "CRDTYPE.H"
#include "DESSPTBL.H"
#include "HWPORTC3.H"
#include "KTIME.H"
#include "LRCSTATE.H"
#include "UIDISP.H"

#include <STRING.H>

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
uint8_t card_type_match_lookup(uint8_t *p, uint8_t *v);
uint8_t card_type_scard_des_check(uint8_t n, uint8_t *p);
uint8_t card_type_match_nibble_table(uint8_t n, uint8_t *p);
uint8_t card_type_prefix_match_1f(uint8_t n, uint8_t *p);
uint8_t scard_des_encrypt(uint8_t slot, struct blk7 *in);
uint8_t scard_des_key_is_ready(uint8_t i);
void scard_des_key_cache_clear(void);
uint8_t *scard_key_table_addr(uint8_t i);
void scard_des_key_setup(uint8_t slot);
void ui_credit_snapshot_reset(void);

uint8_t card_type_match_lookup(uint8_t *p, uint8_t *v)
{
    uint8_t n;
    uint8_t i;
    uint8_t found;
    uint32_t A;
    uint32_t B;
    uint32_t C;
    n = 0;
    A = 0;
    B = 0;
    C = 0;
    found = 0;
    for (i = 0; i < 3; i++)
        ((uint8_t *)&C)[2 - i] = v[i];
    while (n != 0x20 && found != 1) {
        for (i = 0; i < 3; i++) {
            ((uint8_t *)&A)[2 - i] = card_type_tbl.cr_rec[n].lo[i];
            ((uint8_t *)&B)[2 - i] = card_type_tbl.cr_rec[n].hi[i];
        }
        if (C >= A && C <= B) {
            if (card_type_scard_des_check(n, p))
                if (card_type_match_nibble_table(n, p))
                    if (card_type_prefix_match_1f(n, p))
                        found = 1;
        }
        n++;
    }
    return found;
}

uint8_t card_type_scard_des_check(uint8_t n, uint8_t *p)
{
    uint8_t found;
    uint8_t i;
    uint8_t t;
    uint8_t r;
    i = 0;
    found = 0;
    while (i < 6 && found != 1) {
        t = card_type_tbl.cr_rec[n].sub.a[i];
        if (t != 0x0f) {
            if ((t & 0xf0) == (p[3] & 0xf0)) {
                r = scard_des_encrypt(card_type_tbl.cr_rec[n].sub.a[i] & 0x0f, (struct blk7 *)p);
                if (r == (&p[3])[4])
                    found = 1;
            }
        }
        i++;
    }
    return found;
}

uint8_t card_type_match_nibble_table(uint8_t n, uint8_t *p)
{
    uint8_t found;
    uint8_t t;
    uint8_t bits;
    uint8_t buf[2];
    uint8_t j;
    uint8_t mask;
    uint8_t i;
    uint8_t k;
    int16_t w;
    int16_t val;
    j = 0;
    k = 0;
    w = 0;
    i = 0;
    found = 0;
    while (i < 8 && found != 1) {
        if ((p[3] & 0x0f) == k) {
            if (j == 0)
                mask = 0xf0;
            else
                mask = 0x0f;
            t = card_type_tbl.cr_rec[n].sub.b[i];
            if ((t & mask) != mask) {
                if (j == 0)
                    t = (t >> 4) & 0x0f;
                memcpy(buf, &card_type_nibble_tbl[t], 2);
                val = buf[0];
                val = (val << 8) | buf[1];
                bits = val & 3;
                w = (val >> 2) & 0x3fff;
                card_type_match_word = w;
                if (card_value_decode_4b_table(p + 8) <= w) {
                    found = 1;
                    card_mult = card_mult_lut[bits];
                }
            }
        }
        if (++j >= 2) {
            j = 0;
            i++;
        }
        k++;
    }
    return found;
}

uint8_t card_type_prefix_match_1f(uint8_t n, uint8_t *p)
{
    uint8_t found;
    uint8_t i;
    uint8_t cur;
    uint8_t want;
    i = 0;
    found = 0;
    want = p[1] & 0x1f;
    while (i < 5 && found != 1) {
        cur = card_type_tbl.card_rec[n].sub.t[i] & 0x1f;
        if (cur == want)
            found = 1;
        i++;
    }
    if (!(card_type_tbl.card_rec[n].flags7 & 2))
        found = (found == 0);
    return found;
}

uint8_t scard_des_encrypt(uint8_t slot, struct blk7 *in)
{
    uint8_t out[8];
    uint8_t blk[8];
    wdog_strobe();
    if (!scard_des_key_is_ready(slot))
        scard_des_key_setup(slot);
    blk[0] = in->f0;
    blk[1] = in->f1;
    blk[2] = in->f2;
    blk[3] = in->f3;
    blk[4] = (&in->f3)[1];
    blk[5] = (&in->f3)[1+1];
    blk[6] = (&in->f3)[1+1+1];
    blk[7] = 0xff;
    des_encrypt_block(&des_key_c24c[slot][1], blk, out);
    return out[0];
}

uint8_t scard_des_key_is_ready(uint8_t i)
{
    return des_key_c24c[i][0];
}

void scard_des_key_cache_clear(void)
{
    uint8_t i;
    for (i = 0; i < 8; i++)
        des_key_c24c[i][0] = 0;
}

uint8_t *scard_key_table_addr(uint8_t i)
{
    return key_tab_ad3b[i];
}

void scard_des_key_setup(uint8_t slot)
{
    uint8_t buf[8];
    uint8_t i;
    if (slot < 8) {
        memcpy(buf, scard_key_table_addr(slot), 8);
        for (i = 0; i < 8; i++)
            buf[i] ^= des_key_xor_tbl[i];
        des_key_schedule(buf, &des_key_c24c[slot][1]);
        des_key_c24c[slot][0] = 1;
    }
}

void ui_credit_snapshot_reset(void)
{
    call_credit_snapshot.l = cardslot_time_ref_get();
    ui_task_start_reset();
    portc3_release_signal_task();
    lrec_cur_id_if_source_is_1();
    ui_state_set_ex(0x42, 0x11);
    card_async_task27_notify();
    call_input_wait_flag = 0;
}

/* ---- CONST-pool tables owned by this module (resident CONST segment; pool order = link order of the owners) */
#pragma SEG(DATA,CONST)
#pragma SEG(CONST,CONST)
/* ==================================================================================================================
 * @section TAIL 33  2ebd-2ec4  tail table(s) of the module holding scard_des_key_setup (window 33); 2.11 owner CRDTYPE
 * ================================================================================================================== */
/* 2ebd-2ec4 (8 B) bytes XORed into the DES key copy (33 scard_des_key_setup; 2.11 held the same values as words); 2.11 31f8 */
const uint8_t des_key_xor_tbl[8] = {
    0xdf, 0xd8, 0x76, 0x24, 0x56, 0xa6, 0x63, 0x1a    /* 2ebd ..v$V.c. */
};
#pragma SEG(DATA,DATA)
