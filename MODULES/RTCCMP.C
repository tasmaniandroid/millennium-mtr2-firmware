/* RTCCMP.C -- Wrap-aware u32 compare for RTC values (rtc_u32_compare_wrap).
 * 1 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

#include "RTCCAL.H"

/* ---- functions this module calls ---- */
extern uint8_t date_leap_year_offset(uint8_t year);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void desc_stamp_now(uint32_t *out);

/* ---- functions defined in this module ---- */
uint32_t rtc_u32_compare_wrap(uint32_t *stamp);

uint32_t rtc_u32_compare_wrap(uint32_t *stamp)
{
    uint32_t t;
    desc_stamp_now(&t);
    t = t - *stamp;
    return t;
}
