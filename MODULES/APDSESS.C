/* APDSESS.C -- APDU session state clear aliases, ctl dispatch and ret stubs.
 * 18 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
/* prototypes from APDSESS.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern uint16_t apdu_op_ret_0_stub_a(uint16_t arg);
extern uint8_t apdu_op_ret_0_stub_c(void);
extern void periph_ep4_init_mode0_noop(void);
extern void periph_ep4_init_mode1_noop(void);
extern void periph_ep4_init_mode2_noop(void);

#include <STRING.H>

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
uint16_t apdu_op_return_sw_ok_stub(uint16_t arg);
void apdu_session_state_clear(void);
void apdu_sess_state_clear_alias_a(void);
void apdu_sess_state_clear_alias_b(void);
uint16_t apdu_session_ctl_dispatch(uint8_t ctl);
void bcd20_add_digit(uint8_t *bcd, uint8_t digit, uint8_t pos);
void dec125_step_first(uint8_t *mant, uint8_t *pos, uint8_t *step);
uint8_t dec125_step_next(uint8_t *mant, uint8_t *pos, uint8_t *step);
uint8_t u64_be_sub(uint8_t *a, uint8_t *b);
uint8_t u64_be_cmp(uint8_t *a, uint8_t *b);
void bcd20_rotate_digits(uint8_t *bcd, uint8_t n, uint8_t right);
void bcd20_blank_lead_zeros(uint8_t *bcd);
void u64_be_to_bcd20(uint8_t *in8, uint8_t *out, uint8_t justify);
uint8_t apdu_op_ret_0_stub_c(void);
uint16_t apdu_op_ret_0_stub_a(uint16_t arg);
void periph_ep4_init_mode0_noop(void);
void periph_ep4_init_mode1_noop(void);
void periph_ep4_init_mode2_noop(void);

uint16_t apdu_op_return_sw_ok_stub(uint16_t arg) { return SW_OK; }

void apdu_session_state_clear(void)       { apdu_sess_state = 0; }        /* 60e7 */

void apdu_sess_state_clear_alias_a(void) { apdu_session_state_clear(); }

void apdu_sess_state_clear_alias_b(void) { apdu_session_state_clear(); }

uint16_t apdu_session_ctl_dispatch(uint8_t ctl)
{
    switch (ctl) {
    case 0: apdu_sess_state_clear_alias_a(); break;
    case 1: apdu_session_state_clear(); break;
    case 2: apdu_sess_state_clear_alias_b(); break;
    }
    return SW_OK;
}

void bcd20_add_digit(uint8_t *bcd, uint8_t digit, uint8_t pos)
{
    uint8_t i;
    uint8_t v;
    i = 9 - (pos >> 1);
    if ((pos & 1) == 0)
        v = digit;
    else
        v = digit << 4;
    bcd[i] += v;
}

void dec125_step_first(uint8_t *mant, uint8_t *pos, uint8_t *step)
{
    uint8_t n;
    uint8_t r;
    n = 58;
    r = (n - 1) % 3;
    switch (r) {
    case 0: *mant = 1; break;
    case 1: *mant = 2; break;
    case 2: *mant = 5; break;
    }
    *pos = n / 3;
    memcpy(step, u64_dec125_tbl[n - 1], 8);
}

uint8_t dec125_step_next(uint8_t *mant, uint8_t *pos, uint8_t *step)
{
    uint8_t m;
    uint8_t p;
    uint8_t k;
    m = *mant;
    p = *pos;
    switch (m) {
    case 1:
        if (p > 0) {
            m = 5;
            k = 2;
            p--;
            break;
        }
        return 1;
    case 2:
        m = 1;
        k = 0;
        break;
    case 5:
        m = 2;
        k = 1;
        break;
    }
    memcpy(step, u64_dec125_tbl[p * 3 + k], 8);
    *pos = p;
    *mant = m;
    return 0;
}

uint8_t u64_be_sub(uint8_t *a, uint8_t *b)
{
    uint8_t borrow;
    uint8_t i;
    uint8_t x;
    uint8_t y;
    borrow = 0;
    a += 7;
    b += 7;
    for (i = 0; i < 8; i++, a--, b--) {
        x = *a;
        y = *b;
        x -= borrow;
        if (x < y || (borrow == 1 && x == 0xff))
            borrow = 1;
        else
            borrow = 0;
        x -= y;
        *a = x;
    }
    return borrow;
}

uint8_t u64_be_cmp(uint8_t *a, uint8_t *b)
{
    uint8_t r;
    uint8_t n;
    r = 0;
    n = 8;
    do {
        if (*a > *b)
            r = 2;
        else if (*a < *b)
            r = 1;
        a++;
        b++;
    } while (--n != 0 && r == 0);
    return r;
}

void bcd20_rotate_digits(uint8_t *bcd, uint8_t n, uint8_t right)
{
    uint8_t tmp[10];
    uint8_t nb;
    uint8_t hi;
    uint8_t carry;
    uint8_t i;
    uint8_t *p;
    n %= 20;
    if (right == 1)
        n = 20 - n;
    nb = n >> 1;
    if (nb >= 1) {
        memcpy(tmp, bcd, nb);
        memmove(bcd, bcd + nb, 10 - nb);
        memcpy(bcd + (10 - nb), tmp, nb);
    }
    if (n & 1) {
        carry = bcd[0] >> 4;
        p = bcd + 9;
        for (i = 0; i < 10; i++, p--) {
            hi = *p >> 4;
            *p = *p << 4;
            *p |= carry;
            carry = hi;
        }
    }
}

void bcd20_blank_lead_zeros(uint8_t *bcd)
{
    uint8_t n;
    uint8_t cnt;
    uint8_t *p;
    uint8_t done;
    n = 10;
    cnt = 0;
    done = 0;
    p = bcd;
    do {
        if (*p == 0) {
            *p = 0xee;
            p++;
            cnt += 2;
        } else if ((*p & 0xf0) == 0) {
            *p |= 0xe0;
            cnt++;
            done = 1;
        } else
            done = 1;
    } while (--n > 0 && done == 0);
    bcd20_rotate_digits(bcd, cnt, 0);
}

void u64_be_to_bcd20(uint8_t *in8, uint8_t *out, uint8_t justify)
{
    uint8_t step[8];
    uint8_t val[8];
    uint8_t pos;
    uint8_t mant;
    uint8_t c;
    uint8_t d;
    memcpy(val, in8, 8);
    memset(out, 0, 10);
    dec125_step_first(&mant, &pos, step);
    for (;;) {
        if ((c = u64_be_cmp(val, step)) == 2 || c == 0) {
            u64_be_sub(val, step);
            bcd20_add_digit(out, mant, pos);
        } else {
            d = dec125_step_next(&mant, &pos, step);
            if (d != 0)
                break;
        }
    }
    if (justify)
        bcd20_blank_lead_zeros(out);
}

uint8_t  apdu_op_ret_0_stub_c(void)         { return 0; }        /* 6121: xor a / ret (byte ret, no frame) */

uint16_t apdu_op_ret_0_stub_a(uint16_t arg) { return 0; }        /* 6123 */

void     periph_ep4_init_mode0_noop(void)       { }

void periph_ep4_init_mode1_noop(void) { }

void periph_ep4_init_mode2_noop(void) { }
