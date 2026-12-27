/* STACLOSE.C -- Stats close-time calc and refresh scheduling.
 * 4 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#define W5_U8(a)   (*(volatile uint8_t *)(a))

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

#include "CDRSUM.H"
#include "CFGPOLL.H"
#include "CFGW2DC.H"
#include "RNGREC.H"
#include "STACLOSE.H"
#include "TMRSLOT.H"
/* prototypes from RTCCAL.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void rtc_field_to_epoch_2(const uint8_t *f, uint32_t *out);
extern void rtc_field_to_epoch_3(const uint8_t *f, uint32_t *out);

/* ---- functions this module calls ---- */
extern uint8_t cdr_pending_bank_busy(uint8_t bank);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void rtc_round_down_to_unit_u32(uint32_t *dst, const uint32_t *src);

/* ---- functions defined in this module ---- */
void stats_close_time_calc(uint16_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t e, uint16_t f);
void call_stats_close_time_calc(uint16_t x, uint8_t y);
void stats_close_time_fixed_args(uint16_t x, uint8_t y);
void call_stats_sched_refresh(void);

void stats_close_time_calc(uint16_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t e, uint16_t f)
{
    int32_t cur;
    int32_t cand;
    uint32_t best;
    int32_t arr[5];
    uint8_t i;

    if (*(uint32_t *)e == 0)
        rtc_round_down_to_unit_u32((uint32_t *)e, 0);
    if ((uint8_t)a) {
        rtc_field_to_epoch_3((uint8_t *)b, &arr[0]);
        for (i = 0; i < 4; i++)
            rtc_field_to_epoch_3((uint8_t *)((uint16_t *)c + i), &arr[i + 1]);
        timer_now.sl = dl_schedule_timer_arg.l;
        if (!(uint8_t)f)
            timer_now.sl++;
        if (arr[0] < arr[1])
            best = secs_per_day;
        else
            best = (uint32_t)((int32_t)(uint8_t)a * (int32_t)secs_per_day);
        if (best != secs_per_day)
            cur = *(int32_t *)e;
        else
            rtc_round_down_to_unit_u32((uint32_t *)&cur, 0);
        for (;;) {
            for (i = 0; i < 5; i++) {
                if (!((cand = arr[i] + cur) < timer_now.sl)) {
                    *(int32_t *)d = cand;
                    return;
                }
            }
            cur = cur + best;
        }
    }
}

/* call_stats_close_time_calc: a call routine between stats routines -- the ROM places it here (link order kept) */

void call_stats_close_time_calc(uint16_t x, uint8_t y)
{
    stats_close_time_calc((uint16_t)W5_U8(0xa81f), 0xa81d, 0xa821, x, 0xa82f, (uint16_t)y);
}

/* stats_close_time_fixed_args: a stats routine between call routines -- the ROM places it here (link order kept) */

void stats_close_time_fixed_args(uint16_t x, uint8_t y)
{
    stats_close_time_calc((uint16_t)W5_U8(0xa84e), 0xa84c, 0xa84f, x, 0xa857, (uint16_t)y);
}

void call_stats_sched_refresh(void)
{
    int32_t A;
    int32_t B;
    struct tent_t *p;

    call_stats_close_time_calc((uint16_t)&A, 1);
    if (call_stats_record_ptr.w == 0) {
        timer_cancel(TASK_UPTIME, 0x10, 0xc000);
        if (route_entry_pool.f.call_stats_refresh_state == 0)
            return;
        index_image_valid = 0;
        config_blk_b340_init_cksum();
        timer_slot_start(TASK_UPTIME, 0x10, 0x10, (uint32_t *)&A, 0, 0);
    } else if (route_entry_pool.f.call_stats_refresh_state == 0) {
        ring_post_pend_c38_idx_img(1);
        timer_cancel(TASK_UPTIME, 0x10, 0xc000);
    } else {
        p = timer_cancel_by_key(TASK_UPTIME, 0x10, 0xc000);
        if (p) {
            if (p->dl != A) {
                if (p == 0 || p->dl > (int32_t)dl_schedule_timer_arg.l)
                    timer_slot_start(TASK_UPTIME, 0x10, 0x10, (uint32_t *)&A, 0, 0);
                else
                    config_blk_b340_wr_flagged(1);
            }
        }
    }
    if (!(ring_flags_a829 & 0x1d)) {
        ui_cardslot_flags.b.lo &= 0xdf;
        timer_cancel(TASK_UPTIME, 0x40, 0xc000);
        timer_cancel(TASK_UPTIME, 0x80, 0xc000);
    } else {
        rtc_field_to_epoch_3(route_entry_pool.f.call_stats_sched_time_a, &A);
        A = A + ((int32_t)route_entry_pool.f.provision_cleared_a82f);
        rtc_field_to_epoch_2(route_entry_pool.f.call_stats_sched_time_b, &B);
        if (B == 0)
            B = secs_per_day;
        B = B + A;
        if ((int32_t)dl_schedule_timer_arg.l < B) {
            timer_slot_start(TASK_UPTIME, 0x80, 0, (uint32_t *)&B, 0, 0);
            if ((int32_t)dl_schedule_timer_arg.l < A)
                timer_slot_start(TASK_UPTIME, 0x40, 0, (uint32_t *)&A, 0, 0);
            else {
                ui_cardslot_flags.b.lo |= 0x20;
                return;
            }
        }
        ui_cardslot_flags.b.lo &= 0xdf;
    }
}
