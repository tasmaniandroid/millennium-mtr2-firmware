/* TARSTEP.C -- Tariff step charges: band normalize, charge at step, rate element, scale charge/amount.
 * 8 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CRAFT.H"
#include "TARSTEP.H"

#include <STRING.H>

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void tariff_blk1_bands_normalize(void);
long tariff_blk2_charge_at_step(int n);
long rate_elt_charge_at_step(int n);
long tariff_next_step_charge(uint8_t sel);
long tariff_ctx_rate_amount(uint8_t sel);
long tariff_scale_charge_per_amt(long x);
long tariff_scale_amt_per_charge(long x);
long tariff_step_charge_delta(uint8_t sel);

void tariff_blk1_bands_normalize(void)
{
    struct tar_band buf[3];
    int k;
    uint8_t i;
    int rem;
    struct tar6 *e;
    uint8_t flag;
    struct tar_band *d;

    k = 1;
    flag = 0;
    d = buf;
    memset(buf, 0, 0x18);
    tariff_blk1.tar6.tbl[2].c = -1;
    if (tariff_blk1.tar6.tbl[2].a == 0)
        tariff_blk1.tar6.tbl[2].a = -1;
    for (i = 0, e = tariff_blk1.tar6.tbl; i < 2; i++, e++) {
        if (e->c != -1 && e->a != 0 && e->a != -1) {
            e->c /= e->a;
            e->c *= e->a;
        }
        if (e->a == 0)
            e->c = 0;
        else if (e->a == -1)
            e->c = -1;
        else if (e->c == 0)
            e->c = e->a;
    }
    for (i = 0, e = tariff_blk1.tar6.tbl; i < 3; i++, e++) {
        rem = e->c;
        if (i == 1 && e->b == 0 && e->c == 0 && e->a == 0)
            continue;
        if (e->a == 0) {
            d->charge += e->b;
            flag = 1;
            continue;
        }
        if (e->a == -1) {
            d->charge += e->b;
            d->first_step = k;
            d->period = -1;
            d->len = -1;
            break;
        }
        d->charge += e->b;
        d->period = e->a;
        d->first_step = k;
        if (flag) {
            d->len = e->a;
            k++;
            d++;
            if (rem != -1)
                rem -= e->a;
            if (rem > 0 || rem == -1) {
                d->charge = e->b;
                d->first_step = k;
                d->period = e->a;
                d->len = rem;
                if (rem == -1)
                    break;
                k += rem / e->a;
                d++;
            }
        } else {
            d->len = e->c;
            if (rem == -1)
                break;
            k += e->c / e->a;
            d++;
        }
        flag = 0;
    }
    for (i = 0, d = buf, e = tariff_blk1.tar6.tbl; i < 3; i++, e++, d++) {
        e->b = d->charge;
        e->a = d->period;
        e->c = d->len;
    }
    tariff_blk1.tar6.tbl[2].c = -1;
}

long tariff_blk2_charge_at_step(int n)
{
    int k;

    if (tariff_blk2.tar6.tbl[0].c == -1)
        return tariff_blk2.tar6.tbl[0].b;
    k = tariff_blk2.tar6.tbl[0].c / tariff_blk2.tar6.tbl[0].a;
    if (n <= k)
        return tariff_blk2.tar6.tbl[0].b;
    if (tariff_blk2.tar6.tbl[1].c == -1)
        return tariff_blk2.tar6.tbl[1].b;
    k += tariff_blk2.tar6.tbl[1].c / tariff_blk2.tar6.tbl[1].a;
    if (n <= k)
        return tariff_blk2.tar6.tbl[1].b;
    return tariff_blk2.tar6.tbl[2].b;
}

/* rate_elt_charge_at_step: a rate routine between tariff routines -- the ROM places it here (link order kept) */

long rate_elt_charge_at_step(int n)
{
    if (tariff_blk2.w.init_period == 0xffff)
        return tariff_blk2.w.init_charge;
    if (n <= 1)
        return tariff_blk2.w.init_charge;
    return tariff_blk2.w.addl_charge;
}

long tariff_next_step_charge(uint8_t sel)
{
    int n;

    if (sel)
        n = rate_midcall_word_982d;
    else
        n = rate_midcall_work_word;
    if (ui_prompt_mode_flags & 2)
        return tariff_blk2_charge_at_step(n);
    return rate_elt_charge_at_step(n);
}

long tariff_ctx_rate_amount(uint8_t sel)
{
    if (sel)
        return call_tariff_rate_amount;
    return call_timing_word_b;
}

long tariff_scale_charge_per_amt(long x)
{
    long chg;
    long amt;
    long t;

    chg = tariff_next_step_charge(0);
    amt = tariff_ctx_rate_amount(0);
    t = x * chg / amt;
    return t;
}

long tariff_scale_amt_per_charge(long x)
{
    long chg;
    long amt;
    long t;

    chg = tariff_next_step_charge(0);
    amt = tariff_ctx_rate_amount(0);
    t = x * amt / chg;
    return t;
}

long tariff_step_charge_delta(uint8_t sel)
{
    long chg;
    long amt;

    chg = tariff_next_step_charge(sel);
    amt = tariff_ctx_rate_amount(sel);
    return amt - chg;
}
