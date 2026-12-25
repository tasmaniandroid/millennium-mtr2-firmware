/* CALWINDW.C -- Call state input-flag dispatch, task-20 signal window, time-window clipping.
 * Window 33, logical 60D3-6534; 6 C function(s).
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
#include "HW.H"
#include "UI.H"
#include "CALWINDW.H"
#include "HWBOOT.H"
#include "TMRSLOT.H"
#include "UISTATE.H"
/* prototypes from KIPC.H, RTCCAL.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void rtc_round_down_to_unit_u32(uint32_t *out, uint32_t *in);








struct stats_blk { uint8_t sum; struct stats_sub sub; uint16_t cnt; };

/* ---- functions this module calls ---- */
extern void rtc_field_to_epoch_3(uint8_t *p, uint32_t *out);
extern void task_signal(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
int call_state_input_flags_dispatch(int unused);
void timer20_window_arm_wrapper(void);
void task20_signal_window_ok(void);
void task20_signal_window_fail(void);
uint8_t time_window_clip_u32_pairs(uint8_t *p1, uint8_t *p2, uint32_t *out1, uint32_t *out2);
void clear_90f5_if_c00b_bit2(void);

int call_state_input_flags_dispatch(int unused)
{
    if (event_grp0.b.ctl_events & 1) {
        if (call_state != 0x0d && call_state != 0x12) {
            ui_swipe_stat_screen_sel();
            return 0;
        }
    }
    if ((event_grp23.w & 1) && (event_grp23.w & 2)) {
        timer20_window_arm_wrapper();
    } else if ((event_grp23.w & 1) && !hw_input_sense(0)) {
        if (craft_session_active) {
            call_input_flag_987d = 1;
        } else {
            call_input_mode = call_input_mode_src;
            call_input_flag_987d = 0;
            if (call_input_mode > 4) call_input_mode = 0;
            if (call_state != 0x12) ui_mode_start_dispatch(0x40);
        }
    } else if (event_grp23.w & 2) {
        call_input_mode = 0;
        call_input_flag_987d = 0;
        if (!craft_session_active) {
            if (call_state != 0x12) ui_mode_start_dispatch(0x40);
        }
    } else if (event_grp23.w & 4) {
        if (!hw_input_sense(0)) timer20_window_arm_wrapper();
        else { call_input_mode = 0; call_input_flag_987d = 0; }
    }
    clear_90f5_if_c00b_bit2();
    return 0;
}

void timer20_window_arm_wrapper(void)
{
    uint8_t r;
    uint32_t b;
    uint32_t a;
    uint32_t day;
    struct wrap20_rec *p;
    p = (struct wrap20_rec *)&tariff_cmd_table_buf[407];
    timer_cancel(0x20, 1, 0xc000);
    timer_cancel(0x20, 2, 0xc000);
    if (p->b1 == 0) {
        task20_signal_window_fail();
    } else {
        r = time_window_clip_u32_pairs(p->x2, p->x4, &a, &b);
        day = secs_per_day_s;
        timer_slot_start(0x20, 1, TREQ_COPY_AUX, &a, 0, &day);
        timer_slot_start(0x20, 2, TREQ_COPY_AUX, &b, 0, &day);
        if (r == 1)
            task20_signal_window_ok();
        else
            task20_signal_window_fail();
    }
}

void task20_signal_window_ok(void)
{
    task_signal(0x20, 1);
}

void task20_signal_window_fail(void)
{
    task_signal(0x20, 2);
}

uint8_t time_window_clip_u32_pairs(uint8_t *p1, uint8_t *p2, uint32_t *out1, uint32_t *out2)
{
    int32_t L3;
    int32_t L2;
    int32_t L1;
    int32_t L0;
    uint8_t i;
    uint8_t r;
    rtc_field_to_epoch_3(p1, &L3);
    rtc_field_to_epoch_3(p2, &L2);
    if (L2 >= secs_per_day_s)
        L2 = secs_per_day_s - 1;
    rtc_round_down_to_unit_u32(&L0, 0);
    L3 += L0;
    L2 += L3;
    L1 = dl_schedule_timer_arg.sl;
    *out1 = L3;
    if (L1 > L3)
        *out1 += secs_per_day_s;
    *out2 = L2;
    if (L1 > L2)
        *out2 += secs_per_day_s;
    else {
        if (L1 <= L2 - secs_per_day_s)
            *out2 = L2 - secs_per_day_s;
    }
    r = 0;
    for (i = 0; i < 2; i++) {
        if (L1 >= L3 && L1 < L2) {
            r = 1;
            break;
        }
        L1 += secs_per_day_s;
    }
    return r;
}

void clear_90f5_if_c00b_bit2(void)
{
    if (event_grp0.b.ctl_events & 4)
        call_event_hold_flag = 0;
}
