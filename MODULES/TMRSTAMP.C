/* TMRSTAMP.C -- Timestamp advance-next-window and pair resolve default.
 * 3 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "OPCBUF.H"
/* prototypes from RTCCAL.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void rtc_round_down_to_unit_u32(uint32_t *out, uint32_t *in);

extern uint32_t k_long5;                                           /* 0014 */

/* ---- functions this module calls ---- */
extern void duration3_to_seconds(uint8_t *id, uint32_t *out);
extern void rtc_field_to_epoch_1(uint8_t *id, uint32_t *out);
extern void rtc_field_to_epoch_3(uint8_t *p, uint32_t *out);
extern void rtc_field_to_epoch_5(uint8_t *k, uint32_t *out6);

/* ---- functions defined in this module ---- */
int32_t timestamp_advance_next_window(void *p);
uint32_t timestamp_pair_resolve_default(uint16_t sel);
uint8_t cardslot_allowed_flag(uint8_t arg);

int32_t timestamp_advance_next_window(void *p)
{
    int32_t L5, L4, L3, L2, L1, L6;

    rtc_field_to_epoch_3(p, &L1);
    if (L1 >= secs_per_day)
        L1 = 0;
    rtc_round_down_to_unit_u32(&L2, 0);
    duration3_to_seconds((route_entry_pool.raw + 593), &L5);
    L3 = (L2 + L5) - L1;
    if (L3 <= dl_schedule_timer_arg.sl) {
        rtc_field_to_epoch_1((route_entry_pool.raw + 596), &L4);
        if (L4 == 0)
            L4 = secs_per_day;
        L6 = dl_schedule_timer_arg.sl - L3;
        L3 += (L6 / L4 + 1) * L4;
        while (L3 <= dl_schedule_timer_arg.sl)
            L3 += L4;
    }
    return L3;
}

uint32_t timestamp_pair_resolve_default(uint16_t sel)
{
    long a, b;
    rtc_field_to_epoch_1((route_entry_pool.raw + 596), &a);
    if (a == 0)
        a = secs_per_day;
    rtc_field_to_epoch_5(sel, &b);
    if (b == 0 || b > a)
        b = k_long5;
    return b;
}

uint8_t cardslot_allowed_flag(uint8_t arg)
{
    uint8_t t;
    uint8_t r;
    r = 0;
    t = (ctl_table_scan_hij_flags(0) & 1) ? 0 : 1;   /* 2.12: scan mode argument */
    if (t == 1 && cardslot_block_flag == 0 && (dla_handoff_flags & 7) == 0 && (arg == 1 || (ui_cardslot_flags.b.lo & 8) == 0))
        r = 1;
    return r;
}
