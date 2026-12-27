/* CMDRANGE.C -- Cardslot-allowed flag, rec6 table init, command range table append/insert/pop and length check.
 * 5 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "PERMSG.H"

#include <STRING.H>

/* ---- functions this module calls ---- */
extern void event_log_post(uint8_t subsys, uint8_t code, uint8_t a, void *b);

/* ---- functions defined in this module ---- */
void rec6_table_init(uint8_t mode, void *tbl, int n, uint16_t *p);
uint8_t cmd_range_table_append_unique(uint16_t a, uint16_t b, uint16_t c, struct rng_ent *tbl, uint16_t e, uint16_t *cnt);
uint16_t cmd_range_table_insert_checked(uint16_t a, uint16_t b, uint16_t c, uint16_t d, struct rng_ent *tbl, uint16_t e, uint16_t *cnt);
uint8_t cmd_range_table_pop_last(uint8_t *m, struct rng_ent *tbl, int x, int *cnt, uint16_t *out);
uint8_t cmd_len_bounds_check(int len, int max);

void rec6_table_init(uint8_t mode, void *tbl, int n, uint16_t *p)
{
    switch (mode) {
    default: event_log_post(0x14, 1, 0, 0);
    case 0: case 1: case 2:
        *p = 0xffff;
        memset(tbl, 0, n * 6);
        break;
    }
}

uint8_t cmd_range_table_append_unique(uint16_t a, uint16_t b, uint16_t c, struct rng_ent *tbl,
                                      uint16_t e, uint16_t *cnt)
{
    uint8_t ret = 0;
    uint16_t w0 = 0;
    uint16_t w4 = 0;
    if ((int)*cnt >= 0) {
        w0 = tbl[*cnt].w0;
        w4 = tbl[*cnt].w2;
    }
    if (a != w0 || c != w4) {
        if (cmd_len_bounds_check(e, *cnt) == 0) {
            (*cnt)++;
            tbl[*cnt].w0 = a;
            tbl[*cnt].w1 = b;
            tbl[*cnt].w2 = c;
            ret = 1;
        }
    } else {
        ret = 1;
    }
    return ret;
}

uint16_t cmd_range_table_insert_checked(uint16_t a, uint16_t b, uint16_t c, uint16_t d,
                                        struct rng_ent *tbl, uint16_t e, uint16_t *cnt)
{
    uint16_t ret = 0xFF03;
    uint16_t prev = 0;
    if ((int)*cnt >= 0)
        prev = tbl[*cnt].w0;
    if (a != 0 && (b == prev || cmd_len_bounds_check(e, *cnt) == 0)) {
        ret = periph_msg_transmit(a);
        if (ret == 0xFF00)
            cmd_range_table_append_unique(b, c, d, tbl, e, cnt);
    }
    return ret;
}

uint8_t cmd_range_table_pop_last(uint8_t *m, struct rng_ent *tbl, int x, int *cnt, uint16_t *out)
{
    uint8_t ret = 0;
    uint16_t v;
    if (*cnt >= x) {
        event_log_post(0x14, 2, 0, 0);
    } else {
        *out = tbl[*cnt].w2;
        v = tbl[*cnt].w1;
        memset(&tbl[*cnt], 0, 6);
        (*cnt)--;
        if (*cnt >= 0) {
            ret = 1;
            if (m != 0 && tbl[*cnt].w0 != 0) {
                _asm(_HL = ((uint16_t)(*(m + 5 + *(uint16_t *)(m + 3) - 2) << 8) + *(m + 5 + *(uint16_t *)(m + 3) - 1)),
                     "\tld\tde,0x9000", "\tor\ta", "\tsbc\thl,de", "\tjr\tnz,$+85",
                     "\tld\tl,(ix+4)", "\tld\th,(ix+5)", "\tex\tde,hl", "\tld\tl,(ix+4)", "\tld\th,(ix+5)", "\tld\ta,(de)", "\tld\t(hl),a",
                     "\tld\tl,(ix+4)", "\tld\th,(ix+5)", "\tinc\thl", "\tld\te,(ix+4)", "\tld\td,(ix+5)", "\tinc\tde", "\tld\ta,(hl)", "\tld\t(de),a",
                     "\tld\tl,(ix+4)", "\tld\th,(ix+5)", "\tinc\thl", "\tinc\thl", "\tld\ta,1", "\tld\t(hl),a",
                     "\tld\tl,(ix+4)", "\tld\th,(ix+5)", "\tinc\thl", "\tinc\thl", "\tinc\thl", "\tld\tde,2", "\tld\t(hl),e", "\tinc\thl", "\tld\t(hl),d",
                     "\tld\tl,(ix-3)", "\tld\th,(ix-2)", "\tpush\thl", "\tcall\t_swap_byte_pair##", "\tpop\tde",
                     "\tld\te,(ix+4)", "\tld\td,(ix+5)", "\tld\tc,l", "\tld\tb,h", "\tld\thl,5", "\tadd\thl,de", "\tld\t(hl),c", "\tinc\thl", "\tld\t(hl),b");
            }
        }
    }
    return ret;
}

uint8_t cmd_len_bounds_check(int len, int max)
{
    uint8_t r = 1;
    if (len == 0)
        event_log_post(0x14, 3, 0, 0);
    else if (max >= len - 1)
        event_log_post(0x14, 4, 0, 0);
    else
        r = 0;
    return r;
}
