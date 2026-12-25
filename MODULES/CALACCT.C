/* CALACCT.C -- Call accounting reset, partial and full variants; call 1-second tick countdown. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 63, logical 57C8-5B39; 3 C function(s).
 */
#include "TYPES.H"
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
#include "PROMPT.H"
#include "GLOBALS.H"
#include "PERIPH.H"
#include "CALL.H"



#include "CPUZ180.H"
#include "CALACCT.H"
#include "CALCDRPF.H"
#include "CALPHNRM.H"
#include "CALTEST.H"
#include "KTIME.H"
#include "PERLINK.H"
/* prototypes from KIPC.H, LRCSTATE.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern uint8_t lrec_current_differs_prev(void);
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void tcb_or_flags4_by_id_locked(uint16_t a, uint16_t b);   /* hand asm, RESIDENT/KIPC.ASM */



/* ---- functions this module calls ---- */
extern uint8_t cardslot_tstamp_validate(int32_t v, uint8_t f);
extern void task_flags_reset_clr_slots(uint16_t a);
extern void task_or_byte6(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
void call_acct_reset_partial(void);
void call_accounting_reset_full(void);
void call_tick_1s_countdown(void);

void call_acct_reset_partial(void)
{
    ui_dial_flags = 0;
    call_acct_poll_count = 0;
    ui_prompt_mode_flags &= 0x0001;
    call_flags_952c &= 0xfe;
    ui_prompt_elapsed.l = 0;
    call_acct_countdown_secs = 0;
    call_charge_pending = 0;
    if (call_phase == 3) {
        call_charge_work = call_credit_remaining;
        if (periph_link_phase != 3)
            call_charge_work = call_charge_work + charge_delta;
        periph_phase_request_push(6);
    }
    if (call_phase == 0x10 || call_phase == 1)
        call_charge_work = 0;
}

void call_accounting_reset_full(void)
{
    ui_prompt_mode_flags = 0;
    ui_prompt_elapsed.l = 0;
    call_acct_countdown_secs = 0;
    call_charge_pending = 0;
    call_credit_remaining = 0;
    call_sub_state = 0;
    call_flags_952c = 0;
    task_flags_reset_clr_slots(0x1c);
    task_or_byte6(0x1c, 0x20);
    task_or_byte6(9, 0x20);
    tcb_or_flags4_by_id_locked(0x1c, 0x2000);
    periph_state_clear3();
    if (call_phase == 2 || call_phase == 3)
        periph_phase_request_push(1);
}

void call_tick_1s_countdown(void)
{
    uint8_t res;
    uint8_t flag;

    if (call_sub_state != 0x12 && call_sub_state != 0x23 && call_sub_state != 0x36)
        return;
    if ((ui_prompt_mode_flags & 0x10) == 0) {
        sched_lock();
        ui_prompt_elapsed.sl--;
        call_acct_countdown_secs--;
        call_msg_remaining_i16--;
        ui_prompt_elapsed_snapshot.sl--;
        sched_unlock();
        if (call_phase == 3) {
            if (((int16_t)call_acct_countdown_secs) <= 0 && stats_commit_state == 0 && (ui_prompt_mode_flags & 8) == 0) {
                if (ui_prompt_elapsed.sl > 0 || ((ui_prompt_mode_flags & 0x20) != 0 && charge_delta > 0)) {
                    periph_cmd_start_by_bits(1);
                } else if ((ui_prompt_mode_flags & 0x20) == 0) {
                    task_signal(0x1c, 0x40);
                }
            }
            if (call_msg_remaining_i16 < 0) {
                if (call_wait_event_retry_3x() == 0)
                    call_phase_epilogue();
            }
        } else if (call_phase == 0x10) {
            if (call_msg_remaining_i16 <= 0) {
                if (ui_prompt_elapsed.sl > 0 || (ui_prompt_mode_flags & 0x20) != 0) {
                    if (lrec_current_differs_prev() != 0) {
                        snapshot_save_or_restore();
                        cdr_flags_98c8 |= 8;
                    }
                    if (call_period_timer_armed != 0)
                        return;
                    if (call_mode_flags_bits4_5_any() == 1)
                        flag = 0;
                    else
                        flag = 1;
                    res = cardslot_tstamp_validate(((int32_t)call_charge_pending), flag);
                    if (res == 2) {
                        call_phase_epilogue();
                        return;
                    }
                    if (res == 1) {
                        call_period_timer_armed = 1;
                        call_msg_digit_buf.call_tick_snapshot_u32 = dl_schedule_timer_arg.sl;
                        task_set_flags(0x1c, 2, 0x2bc);
                    }
                } else {
                    task_signal(0x1c, 0x40);
                    cardslot_time_rounded = ((int32_t)cdr_call_record_buf.f.cardslot_timestamp_seconds);
                    if (cardslot_time_rounded % 60 != 0)
                        cardslot_time_rounded = (((int32_t)cdr_call_record_buf.f.cardslot_timestamp_seconds) / 60) * 60;
                    cdr_flags_98c8 |= 0x10;
                }
            }
        } else if (call_phase == 1) {
            if (call_wait_event_retry_3x() == 0)
                call_phase_epilogue();
        }
    } else {
        if ((ui_prompt_mode_flags & 8) != 0)
            ui_prompt_elapsed_snapshot.sl--;
    }
}
