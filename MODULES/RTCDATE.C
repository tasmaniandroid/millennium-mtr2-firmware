/* RTCDATE.C -- Warm-jump DLA, gap, RTC date compare and date-to-struct read.
 * 3 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "DT6.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CALL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "LRCSTATE.H"

#include <STRING.H>

/* ---- functions this module calls ---- */
extern void lrec_state_reset(uint8_t unused);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern uint8_t rtc_epoch_to_datetime(const uint32_t *epoch, struct dt6 *dt);

/* ---- functions defined in this module ---- */
uint8_t date_compare_vs_rtc_a(const uint16_t *d);
uint8_t date_compare_vs_rtc_b(const uint16_t *d);
uint8_t rtc_read_date_to_struct(struct w72_date *p);

uint8_t date_compare_vs_rtc_a(const uint16_t *d)   /* 6c35 */
{
    uint8_t r = 1;
    uint16_t y = rtc_date_time_bytes.raw[0] + 1900;
    if (*d > y
        || (*d == y && ((const uint8_t *)d)[2] > rtc_date_time_bytes.raw[1])
        || (*d == y && ((const uint8_t *)d)[2] == rtc_date_time_bytes.raw[1] && ((const uint8_t *)d)[3] >= rtc_date_time_bytes.raw[2]))
        r = 0;
    return r;
}

uint8_t date_compare_vs_rtc_b(const uint16_t *d)
{
    uint8_t r = 1;
    uint16_t y = rtc_date_time_bytes.raw[0] + 1900;
    if (*d > y
        || (*d == y && ((const uint8_t *)d)[2] > rtc_date_time_bytes.raw[1])
        || (*d == y && ((const uint8_t *)d)[2] == rtc_date_time_bytes.raw[1] && ((const uint8_t *)d)[3] > rtc_date_time_bytes.raw[2]))
        r = 0;
    return r;
}

uint8_t rtc_read_date_to_struct(struct w72_date *p)
{
    uint8_t buf[6];
    uint8_t st;
    st = rtc_epoch_to_datetime((uint32_t *)&dl_schedule_timer_arg, (struct dt6 *)buf);
    p->year = buf[0] + 0x076c;
    memcpy(p->f, &buf[1], 5);
    return st;
}
