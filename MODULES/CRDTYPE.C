/* CRDTYPE.C -- Card type match/prefix lookup and SCard DES key check/encrypt.
 * Window 33, logical 57AC-5E10; 10 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
struct des_ks;
extern int des_key_schedule(uint8_t *key, struct des_ks *ks);
extern void des_encrypt_block();
extern int16_t card_value_decode_4b_table();

#include "TIMERREQ.H"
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
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "CRDBCD.H"
#include "CRDTYPE.H"
#include "DESSPTBL.H"
#include "KTIME.H"









struct stats_blk { uint8_t sum; struct stats_sub sub; uint16_t cnt; };

/* ---- functions this module calls ---- */

extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
uint8_t card_type_match_lookup(uint8_t *p, uint8_t *v);
uint8_t card_type_scard_des_check(uint8_t n, uint8_t *p);
uint8_t card_type_match_nibble_table(uint8_t n, uint8_t *p);
uint8_t card_type_prefix_match_e0(uint8_t n, uint8_t *p);
uint8_t card_type_prefix_match_1f(uint8_t n, uint8_t *p);
uint8_t scard_des_encrypt(uint8_t slot, struct blk7 *in);
uint8_t scard_des_key_is_ready(uint8_t i);
void scard_des_key_cache_clear(void);
uint8_t *scard_key_table_addr(uint8_t i);
void scard_des_key_setup(uint8_t slot);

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
        if (j == 0)
            mask = 0xf0;
        else
            mask = 0x0f;
        if ((p[3] & 0x0f) == k) {
            if ((t = card_type_tbl.cr_rec[n].sub.b[i] & mask) != mask) {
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

uint8_t card_type_prefix_match_e0(uint8_t n, uint8_t *p)
{
    uint8_t found;
    uint8_t i;
    i = 0;
    found = 0;
    while (found != 1 && i < 5) {
        if ((card_type_tbl.card_rec[n].sub.t[i] & 0xe0) == (p[1] & 0xe0))
            found = 1;
        i++;
    }
    if (!(card_type_tbl.card_rec[n].flags7 & 2))
        found = (found == 0);
    return found;
}

uint8_t card_type_prefix_match_1f(uint8_t n, uint8_t *p)
{
    uint8_t found;
    uint8_t i;
    i = 0;
    found = 0;
    while (i < 5 && found != 1) {
        if ((card_type_tbl.card_rec[n].sub.t[i] & 0x1f) == (p[1] & 0x1f))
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
            buf[i] ^= des_xor_tbl_31f8[i];
        des_key_schedule(buf, &des_key_c24c[slot][1]);
        des_key_c24c[slot][0] = 1;
    }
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
/* 31f8-3207 (16 B) u16[8] DES key-setup xor table */
/* des_xor_tbl_31f8: retyped to its users' type (bytes unchanged) */
#pragma SEG(DATA,CONST)
uint16_t des_xor_tbl_31f8[8] = { 0x00df, 0x00d8, 0x0076, 0x0024, 0x0056, 0x00a6, 0x0063, 0x001a };
#pragma SEG(DATA,DATA)

