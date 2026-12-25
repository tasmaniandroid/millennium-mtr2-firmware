/* RTCCAL.C -- RTC calendar maths: leap-year bits, epoch<->datetime, round-down to unit.
 * Window 00, logical 5AC1-6390; 21 C function(s).
 */
#include "TYPES.H"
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
#include "DT6.H"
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
#include "GLOBALS.H"
#include "CALL.H"
#include "Z180.H"











#include "CPUZ180.H"
#include "RTCCAL.H"












/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
uint32_t rtc_year_leap_bits(uint8_t year);
uint8_t date_leap_year_offset(uint8_t year);
uint8_t rtc_days_mul_helper(int32_t days);
void rtc_round_down_to_unit_u32(uint32_t *out, uint32_t *in);
uint8_t rtc_epoch_to_datetime(const uint32_t *epoch, struct dt6 *dt);
uint8_t rtc_datetime_to_epoch(const uint8_t *dt, uint32_t *out);
void rtc_epoch_to_field_core(const uint32_t *epoch, uint8_t *dst, uint8_t mode);
void rtc_field_to_epoch_core(const uint8_t *fields, uint32_t *out, uint8_t mode);
void rtc_epoch_to_field_0(const uint32_t *secs, uint8_t *d);
void rtc_epoch_to_field_1(const uint32_t *secs, uint8_t *d);
void rtc_epoch_to_field_2(const uint32_t *secs, uint8_t *d);
void rtc_epoch_to_field_4(const uint32_t *secs, uint8_t *d3);
void seconds_to_duration3(const uint32_t *secs, uint8_t *d3);
void rtc_epoch_to_field_3(const uint32_t *secs, uint8_t *d);
void rtc_epoch_to_field_5(const uint32_t *secs, uint8_t *d);
void rtc_field_to_epoch_0(const uint8_t *f, uint32_t *out);
void rtc_field_to_epoch_1(const uint8_t *f, uint32_t *out);
void rtc_field_to_epoch_2(const uint8_t *f, uint32_t *out);
void duration3_to_seconds(const uint8_t *d3, uint32_t *out);
void rtc_field_to_epoch_3(const uint8_t *f, uint32_t *out);
void rtc_field_to_epoch_5(const uint8_t *f, uint32_t *out);

uint32_t rtc_year_leap_bits(uint8_t year)     /* 5ac1 (returns 365/366 as u32) */
{
    return (year & 3) ? 365UL : 366UL;
}

/* date_leap_year_offset: a date routine between rtc routines -- the ROM places it here (link order kept) */

uint8_t date_leap_year_offset(uint8_t year)   /* 5ae2 */
{
    return (year & 3) ? 0 : 12;
}

uint8_t rtc_days_mul_helper(int32_t days)
{
    return (uint8_t)((int32_t)(days + 0x700004L) % 7);
}

void rtc_round_down_to_unit_u32(uint32_t *out, uint32_t *in)
{
    int32_t q;
    if (in == 0)
        in = (uint32_t *)&dl_schedule_timer_arg;
    q = (int32_t)*in / secs_per_day_s;
    *out = (uint32_t)(q * (int32_t)secs_per_day_s);
}

uint8_t rtc_epoch_to_datetime(const uint32_t *epoch, struct dt6 *dt)
{
    uint8_t wd;
    const uint8_t *tab;
    int16_t d16;
    uint8_t i;
    int32_t secs;
    int32_t days;

    secs = (int32_t)*epoch % secs_per_day_s;
    days = (int32_t)*epoch / secs_per_day_s;
    wd = rtc_days_mul_helper(days);
    dt->s = (uint8_t)(secs % k_long60_001b);
    d16 = (int16_t)(secs / k_long60_001b);
    dt->mi = (uint8_t)(d16 % 60);
    dt->h = (uint8_t)(d16 / 60);
    i = 0x46;
    while (days >= (int32_t)rtc_year_leap_bits(i)) {
        days -= (int32_t)rtc_year_leap_bits(i);
        i++;
    }
    dt->y = i;
    tab = rtc_month_len_2473 + date_leap_year_offset(dt->y);
    i = 1;
    d16 = (int16_t)days;
    while (d16 >= (int16_t)*tab) {
        d16 -= *tab;
        i++;
        tab++;
    }
    dt->d = (uint8_t)(d16 + 1);
    dt->mo = i;
    return wd;
}

uint8_t rtc_datetime_to_epoch(const uint8_t *dt, uint32_t *out)
{
    uint8_t wd;
    const uint8_t *tab;
    int16_t d16;
    uint8_t i;
    int32_t t;
    int32_t days;

    tab = rtc_month_len_2473 + date_leap_year_offset(dt[0]);
    d16 = (int16_t)(dt[2] - 1);
    i = 0;
    while (i < (uint8_t)(dt[1] - 1)) {
        d16 += *tab;
        i++;
        tab++;
    }
    i = (uint8_t)(dt[0] - 1);
    days = (int32_t)d16;
    while (i >= 0x46) {
        days += (int32_t)rtc_year_leap_bits(i);
        i--;
    }
    wd = rtc_days_mul_helper(days);
    t = (int16_t)((int16_t)((int16_t)dt[3] * 60) + dt[4]);
    t = k_long60_001b * t + dt[5];
    *out = (uint32_t)(t + days * secs_per_day_s);
    return wd;
}

void rtc_epoch_to_field_core(const uint32_t *epoch, uint8_t *dst, uint8_t mode)
{
    int32_t x;
    int16_t mins;
    uint8_t *o;

    if (mode > 2) dst--;
    if (mode == 5) dst--;
    o = dst;
    if (mode <= 2)
        o[0] = (uint8_t)((int32_t)*epoch / secs_per_day_s);
    if (mode != 6)
        x = (int32_t)*epoch % secs_per_day_s;
    else
    {
        if ((int32_t)*epoch <= 0x57e3fL) x = (int32_t)*epoch;
        else x = 0x57e3fL;
    }
    mins = (int16_t)(x / k_long60_001b);                       /* ix-6 */
    if (mode != 5) o[1] = (uint8_t)(mins / 60);
    if (mode != 2) o[2] = (uint8_t)(mins % 60);
    if (mode == 0 || mode >= 4) o[3] = (uint8_t)(x % k_long60_001b);
}

void rtc_field_to_epoch_core(const uint8_t *fields, uint32_t *out, uint8_t mode)
{
    int32_t acc;
    const uint8_t *f;

    if (mode > 2) fields--;
    if (mode == 5) fields--;
    f = fields;
    if (mode != 5)
        acc = (int16_t)((int16_t)f[1] * 60);
    else
        acc = ram_0024_s;
    if (mode != 2) acc += f[2];
    acc *= k_long60_001b;
    if (mode == 0 || mode >= 4) acc += f[3];
    if (mode <= 2) acc += (int32_t)f[0] * secs_per_day_s;
    *out = (uint32_t)acc;
}

void rtc_epoch_to_field_0(const uint32_t *secs, uint8_t *d)  { rtc_epoch_to_field_core(secs, d, 0); }  /* 61ca */

void rtc_epoch_to_field_1(const uint32_t *secs, uint8_t *d)  { rtc_epoch_to_field_core(secs, d, 1); }  /* 61ed */

void rtc_epoch_to_field_2(const uint32_t *secs, uint8_t *d)  { rtc_epoch_to_field_core(secs, d, 2); }  /* 6210 */

void rtc_epoch_to_field_4(const uint32_t *secs, uint8_t *d3)  { rtc_epoch_to_field_core(secs, d3, 4); }

/* seconds_to_duration3: a seconds routine between rtc routines -- the ROM places it here (link order kept) */

void seconds_to_duration3(const uint32_t *secs, uint8_t *d3)  { rtc_epoch_to_field_core(secs, d3, 6); }

void rtc_epoch_to_field_3(const uint32_t *secs, uint8_t *d)  { rtc_epoch_to_field_core(secs, d, 3); }  /* 6279 */

void rtc_epoch_to_field_5(const uint32_t *secs, uint8_t *d)  { rtc_epoch_to_field_core(secs, d, 5); }  /* 629c */

void rtc_field_to_epoch_0(const uint8_t *f, uint32_t *out)   { rtc_field_to_epoch_core(f, out, 0); }  /* 62bf */

void rtc_field_to_epoch_1(const uint8_t *f, uint32_t *out)   { rtc_field_to_epoch_core(f, out, 1); }  /* 62e2 */

void rtc_field_to_epoch_2(const uint8_t *f, uint32_t *out)   { rtc_field_to_epoch_core(f, out, 2); }  /* 6305 */

/* duration3_to_seconds: a duration3 routine between rtc routines -- the ROM places it here (link order kept) */

void duration3_to_seconds(const uint8_t *d3, uint32_t *out)   { rtc_field_to_epoch_core(d3, out, 4); }

void rtc_field_to_epoch_3(const uint8_t *f, uint32_t *out)   { rtc_field_to_epoch_core(f, out, 3); }  /* 634b */

void rtc_field_to_epoch_5(const uint8_t *f, uint32_t *out)   { rtc_field_to_epoch_core(f, out, 5); }  /* 636e */
