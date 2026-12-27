/* CALPHNRM.C -- Call phase 9462 downgrade/normalise, wait timer, end-request post, timing begin, state 9462 handler.
 * 26 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern uint8_t call_mode_flags_bits4_5_any();
extern uint8_t cdr_ring_has_room_for_two();
extern uint8_t call_ring_flush_allow_chk();
extern void call_gate_tail();
extern void cdr_call_record_build(uint32_t t);
extern void call_wait_in_substate_23();
extern void rate_adj_card_or_cls_apply();
extern uint8_t cardslot_tstamp_validate(uint32_t t, uint8_t f);
extern uint8_t lrec_current_differs_prev(void);
extern uint8_t lrec_current_equals_prev(void);
extern void card_digits_snapshot_save(void);

#include "TIMERREQ.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCPROV.H"
#include "DIALTYPE.H"
#include "CDRRECT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CALCLTBL.H"
#include "CALEV44.H"
#include "CALGATE.H"
#include "CALPHNRM.H"
#include "CMDTAB.H"
#include "KTIME.H"
#include "LINEND.H"
#include "PERLINK.H"
#include "PERTXQ.H"
#include "RATADJ.H"
#include "RATTARIF.H"
#include "RNGCHK.H"
#include "TMRSLOT.H"
#include "UISTATE.H"
#include "VFDDRV.H"

#include <STRING.H>

/* prototypes from CALPHVAL.H, CDRREC.H, CDRRESET.H, KIPC.H, KUTIL.H, LRCSTATE.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern uint32_t cardslot_time_ref_get(void);
extern void cur_tcb_clear_flags6(uint16_t a);   /* hand asm, RESIDENT/KIPC.ASM */
extern void lrec_clear(void);
extern uint8_t lrec_cur_id_if_source_is_1(void);
extern uint8_t lrec_get(void);
extern void sched_locked_snapshot4(void *dst, void *src);   /* hand asm, RESIDENT/KUTIL.ASM */
extern uint8_t slot_find_first_active(void);
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal_grp(uint8_t task, uint16_t flags);   /* hand asm, RESIDENT/KIPC.ASM */

/* ---- functions this module calls ---- */

extern void call_phase_nibble_validate(uint16_t a, uint16_t b);
extern void  cdr_accum_fields_reset();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void  cdr_close_record_commit();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint8_t sum8_buf(uint8_t *p, uint16_t n);
extern void task_block(uint8_t t);
extern void task_or_byte6();

/* ---- functions defined in this module ---- */
void call_sub_state_demote_34_35(void);
void call_sub_state_norm_group(void);
uint8_t call_wait_event_retry_3x(void);
uint8_t call_end_request_post(void);
uint8_t call_tariff_prime_remaining(uint8_t flag);
uint8_t call_timing_begin(void);
void call_substate_timing_begin(void);
void call_credit_remain_clock(void);
void call_charge_load_record(void);
void call_card_substate20_charge_upd(void);
void call_card_period_debit(void);
void call_charge_pending_commit(void);
void call_card_state23_enter(void);
void call_card_state22_hdlr(void);
void call_card_period_finish_commit(void);
void call_card_state23_hdlr(void);
void call_card_substate_20_hdlr(void);
void call_substate_event_sw(void);
void call_substate_00_hdlr(void);
uint16_t call_ui_events_disp_substate(void);
void call_phase_update_by_event(uint8_t *p, uint8_t *q, uint8_t fl);
void snapshot_save_or_restore(void);
void call_record_snapshot_save(void);
void call_slot_busy_check(void);
void call_timers_sub_rec_seconds(void);
void cdr_active_rec_ts_capture(void);

void call_sub_state_demote_34_35(void)
{
    switch (call_sub_state) {
    case 0x35: call_sub_state = 0x33; break;
    case 0x34: call_sub_state = 0x32; break;
    }
}

void call_sub_state_norm_group(void)
{
    uint8_t n = call_sub_state & 0xf0;

    switch (n) {
    case 0x10:
        call_sub_state = 0x10;
        break;
    case 0x20:
        call_sub_state = 0x20;
        break;
    case 0x30:
        call_sub_state = (ui_call_screen_state == 3) ? 0x34 : 0x30;
        break;
    default:
        call_sub_state = 0;
        task_or_byte6(TASK_CALL_STATE, 0x20);
        break;
    }
}

uint8_t call_wait_event_retry_3x(void)
{
    uint8_t i = 0;

    while ((int16_t)call_msg_remaining_i16 <= 0 && !(ui_prompt_mode_flags & 0x10) && i < 3) {
        tariff_table_fsm_step(0x83);
        i++;
    }
    if (i == 3 && (int16_t)call_msg_remaining_i16 <= 0)
        return 0;
    return 1;
}

uint8_t call_end_request_post(void)
{
    task_signal(TASK_CALL_STATE, 8);
    task_signal(TASK_UI_INPUT, 8);
    return 1;
}

uint8_t call_tariff_prime_remaining(uint8_t flag)
{
    uint32_t save;

    if (flag)
        save = call_charge_work;
    tariff_table_fsm_step(4);
    tariff_table_fsm_step(0x87);
    tariff_table_fsm_step(3);
    if (call_phase == 3 && call_tariff_rate_amount > call_rate_threshold) {
        task_signal(TASK_UI_CALL_EVENT, 0x800);
        call_state = 0x11;
        ui_prompt_mode_flags &= ~2;
        return 0;
    }
    if (!flag && call_phase == 3)
        call_charge_work = call_charge_work + call_charge_adjust_u32;
    call_charge_step_acc.l = (uint32_t)call_tariff_rate_amount - call_charge_work;
    if (call_tariff_prime_flag == 0xff)
        ui_prompt_mode_flags |= 0x30;
    else
        call_msg_remaining_i16 = rate_midcall_word_9822;
    while (tariff_ctx.a < 10 && (ui_prompt_mode_flags & 0x30) == 0) {
        tariff_table_fsm_step(0x84);
        tariff_table_fsm_step(0x87);
    }
    if (flag)
        call_charge_adjust_u32 = save - call_charge_work;
    return 1;
}

uint8_t call_timing_begin(void)
{
    uint8_t old;

    ui_prompt_mode_flags |= 0x1000;
    ui_prompt_mode_flags &= ~0x4000;
    task_clear_flags(TASK_CALL_UI_EVENTS, 1);
    line_event_notify(9);
    if (ui_prompt_mode_flags & 2) {
        switch (tariff_load_by_mode(2, 0)) {
        case 0:
            old = dial_class_variant;
            switch (tariff_mode) {
            case 1:
            case 2:
                dial_class_variant = 0;
                break;
            case 5:
                dial_class_variant = 1;
                break;
            case 6:
                dial_class_variant = 2;
                break;
            case 9:
                dial_class_variant = 2;
                call_mode_flags_9464 |= 2;
                break;
            }
            if (call_phase == 0x10 && (old != dial_class_variant || tariff_mode == 9))
                call_charge_update_pending_flag = 0;
            break;
        default:
            task_signal_grp(TASK_UI_CALL_SCREEN, 0x1000);
            task_signal(TASK_UI_CALL_EVENT, 0x800);
            task_signal(TASK_UI_INPUT, 0x800);
            ui_event_handler(4, 0);
            call_state = 0x11;
            ui_prompt_mode_flags &= ~2;
            ui_prompt_mode_flags |= 0x4000;
            task_block(TASK_CALL_UI_EVENTS);
            return 0;
        }
        if (call_class_a.type == 0x2f)
            call_class_a.type = call_mode_value_tbl[tariff_call_mode_idx[tariff_mode & 0xf]];
        if (call_route_hdr.call_state_9445 == 0x2f)
            call_route_hdr.call_state_9445 = call_mode_value_tbl[tariff_call_mode_idx[tariff_mode & 0xf]];
    }
    task_signal(TASK_UI_CALL_INPUT, 0x400);
    task_signal(TASK_UI_INPUT, 0x400);
    if (tariff_mode == 5) {
        dial_class_variant = 1;
        if (!tariff_table_sum_zero_check())
            call_flags_a |= 2;
        else
            call_flags_a &= ~2;
    }
    if (tariff_mode == 6) {
        dial_class_variant = 2;
        if (!tariff_table_sum_zero_check())
            call_flags_a |= 2;
        else
            call_flags_a &= ~2;
    }
    if (tariff_mode == 9) {
        dial_class_variant = 2;
        call_flags_a |= 2;
        if (!tariff_table_sum_zero_check())
            call_flags_a |= 2;
        else
            call_flags_a &= ~2;
    }
    task_signal(TASK_UI_CALL_SCREEN, 0x40);
    if (!call_tariff_prime_remaining(1)) {
        ui_prompt_mode_flags |= 0x4000;
        return 0;
    }
    return 1;
}

void call_substate_timing_begin(void)
{
    if (event_grp23.w & 1) {
        if (call_timing_begin()) {
            if (tariff_table_sum_zero_check()) {
                call_flags_a |= 1;
                call_flags_a &= ~2;
                call_end_request_post();
                return;
            }
            call_sub_state = 0x11;
        }
    }
    if (event_grp23.w & 1) {
        task_signal(TASK_UI_CALL_EVENT, 0x400);
        task_or_byte6(TASK_CALL_UI_EVENTS, 0x20);
        event_grp0.b.line_call_status_flags |= 0x20;
    }
    if (event_grp23.w & 8) {
        if (call_sub_state != 0x13) {
            call_phase_epilogue();
            periph_phase_request_push(3);
            task_signal(TASK_UI_CALL_EVENT, 0x100);
            task_signal(TASK_CALL_STATE, 0x1000);
        } else {
            if (!(ui_prompt_mode_flags & 0x80)) {
                task_signal(TASK_UI_CALL_EVENT, 0x100);
                periph_phase_request_push(3);
            } else {
                periph_phase_request_push(7);
            }
        }
        cur_tcb_clear_flags6(0x20);
        ui_prompt_mode_flags |= 0x40;
    }
    switch (call_sub_state) {
    case 0x10:
        if (event_grp0.b.line_call_status_flags & 0x20)
            cur_tcb_clear_flags6(0x20);
        break;
    case 0x11:
        coin_acct_update_if_enabled();
        if (event_grp0.b.line_call_status_flags & 0x20) {
            if (call_charge_step_acc.sl <= 0) {
                task_signal(TASK_CALL_STATE, 8);
                cur_tcb_clear_flags6(0x20);
                if (ui_prompt_mode_flags & 0x10) {
                    if (call_charge_step_acc.sl != 0)
                        periph_phase_request_push(7);
                }
            }
        }
        if (event_grp23.w & 4) {
            while (call_charge_work >= (uint16_t)tariff_ctx.b && !(ui_prompt_mode_flags & 0x20)) {
                tariff_table_fsm_step(0x84);
                if (call_charge_work >= charge_delta)
                    call_acct_countdown_secs = ui_prompt_elapsed.w.lo;
            }
            if (ui_prompt_mode_flags & 0x20)
                periph_phase_request_push(7);
            if (call_credit_remaining >= call_tariff_rate_amount) {
                call_sub_state = 0x13;
                task_signal(TASK_CALL_UI_EVENTS, 0x10);
            } else {
                periph_cmd_start_by_bits(5);
            }
            task_signal(TASK_UI_CALL_EVENT, 0x80);
        }
        break;
    case 0x13:
        if (event_grp0.b.line_call_status_flags & 0x20)
            ui_prompt_mode_flags |= 1;
        if (event_grp23.w & 0x10) {
            ui_prompt_mode_flags &= ~0xc0;
            if (!(ui_prompt_mode_flags & 0x20) && !(provision_table_checksum.periph_validator_status_flags & 4))
                periph_phase_request_push(6);
            task_or_byte6(TASK_CALL_UI_EVENTS, 0x20);
        }
        if (event_grp0.b.line_call_status_flags & 0x20) {
            if (ui_prompt_mode_flags & 8) {
                if (ui_prompt_elapsed.sl > 0 || ((ui_prompt_mode_flags & 0x20) && charge_delta > 0)) {
                    timer_cancel(TASK_CALL_UI_EVENTS, 0x80, 0xc000);
                    periph_cmd_start_by_bits(1);
                    cur_tcb_clear_flags6(0x20);
                }
            }
        }
        if (event_grp23.w & 0x40) {
            if ((prompt_option_flags_aacd & 1) && !(provision_table_checksum.periph_validator_status_flags & 4) && !(ui_prompt_mode_flags & 0x40) && (ui_prompt_mode_flags & 1)) {
                ui_prompt_mode_flags |= 8;
                timer_slot_start(TASK_CALL_UI_EVENTS, 0x80, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, call_prompt_timer_value, 0, 0);
                task_signal(TASK_UI_CALL_EVENT, 0x40);
            } else {
                task_signal(TASK_CALL_UI_EVENTS, 0x80);
            }
        }
        break;
    }
}

void call_credit_remain_clock(void)
{
    if (event_grp0.b.line_call_status_flags & 0x40)
        call_credit_remaining = cardslot_time_ref_get();
}

void call_charge_load_record(void)
{
    if (lrec_cur_id_if_source_is_1()) {
        call_charge_work = cardslot_time_ref_get();
        call_credit_remaining = cardslot_time_ref_get();
    }
}

void call_card_substate20_charge_upd(void)
{
    if (call_charge_update_pending_flag == 0) {
        if (lrec_cur_id_if_source_is_1()) {
            if ((ui_prompt_mode_flags & 0x2000) == 0)
                call_gate_dispatch_check(2);
        }
    }
    call_charge_load_record();
    if ((call_mode_9465 & 0xf) == 0xb)
        return;
    if (call_charge_update_pending_flag == 1) {
        if (!call_event_flag_gate())
            goto L57b5;
        if (!coin_vend_threshold_check())
            goto L57b5;
    }
    if (call_event_flag_gate()) {
        if (event_grp23.w & 0x400)
            goto L57b5;
    }
    if ((event_grp23.w & 0x800) == 0)
        return;
L57b5:
    if (!lrec_cur_id_if_source_is_1())
        return;
    rate_adj_card_or_cls_apply();
    if (tariff_table_sum_zero_check()) {
        call_flags_a |= 1;
        call_end_request_post();
        return;
    }
    if (lrec_get()) {
        call_card_charge_substate = 1;
        task_signal(TASK_UI_CALL_INPUT, 4);
        return;
    }
    if (call_charge_step_acc.l > call_charge_work) {
        call_card_charge_substate = 2;
        task_signal(TASK_UI_CALL_INPUT, 4);
        call_charge_update_pending_flag = 0;
        ui_prompt_mode_flags |= 0x2000;
    } else {
        task_signal(TASK_CALL_STATE, 8);
        task_signal(TASK_UI_CALL_INPUT, 8);
        call_sub_state = 0x22;
    }
}

void call_card_period_debit(void)
{
    uint8_t  f;
    uint8_t  r;

    if (call_mode_flags_bits4_5_any() == 1)
        f = 0;
    else
        f = 1;
    r = cardslot_tstamp_validate(call_charge_step_acc.l, f);
    if (r != 1) {
        call_phase_epilogue();
    } else {
        call_period_timer_armed = 1;
        task_set_flags(TASK_CALL_UI_EVENTS, 2, 0x2bc);
    }
    tariff_amount_to_time_accum(call_charge_step_acc.l);
}

void call_charge_pending_commit(void)
{
    sched_lock();
    call_charge_accum_a = call_charge_accum_a + call_charge_pending;
    call_msg_pending_w = 0;
    call_charge_pending = 0;
    ui_prompt_mode_flags &= ~8;
    sched_unlock();
    call_wait_in_substate_23();
    sched_lock();
    ui_prompt_mode_flags &= ~0x200;
    sched_unlock();
}

void call_card_state23_enter(void)
{
    call_period_timer_armed = 0;
    call_timers_sub_rec_seconds();
    ui_prompt_mode_flags |= 0x400;
    task_clear_flags(TASK_CALL_UI_EVENTS, 2);
    call_sub_state = 0x24;
    while ((int16_t)call_msg_remaining_i16 <= 0 && !(ui_prompt_mode_flags & 0x10))
        tariff_table_fsm_step(0x83);
    call_charge_pending_commit();
    card_digits_snapshot_save();
    task10_clear_evt_and_flags();
    task_signal(TASK_UI_CALL_INPUT, 0x80);
    task_signal(TASK_RATE_MSG, 0x10);
}

void call_card_state22_hdlr(void)
{
    cdr_flags_98c8 = 0;
    if (event_grp23.w & 4)
        call_card_period_debit();
    if (event_grp23.w & 0x10)
        call_card_state23_enter();
    if ((event_grp0.b.ctl_events & 2) || (event_grp23.w & 0x100))
        call_phase_epilogue();
    if (event_grp0.b.line_call_status_flags & 0x40) {
        if (!lrec_cur_id_if_source_is_1())
            call_phase_epilogue();
    }
}

void call_card_period_finish_commit(void)
{
    task_clear_flags(TASK_CALL_UI_EVENTS, 2);   /* 2.12: the stop is done twice, in both orders */
    call_period_timer_armed = 0;
    call_period_timer_armed = 0;
    task_clear_flags(TASK_CALL_UI_EVENTS, 2);
    while ((int16_t)call_msg_remaining_i16 <= 0 && !(ui_prompt_mode_flags & 0x10))
        tariff_table_fsm_step(0x83);
    if ((cdr_flags_98c8 & 2) && (cdr_flags_98c8 & 8)) {
        cdr_flags_98c8 |= 0x10;
        call_record_snapshot_save();
        cdr_flags_98c8 &= 0xf7;
        cdr_flags_98c8 &= 0xef;
    }
    call_charge_pending_commit();
    card_digits_snapshot_save();
    task10_clear_evt_and_flags();
}

void call_card_state23_hdlr(void)
{
    if (event_grp23.w & 0x10)
        call_card_period_finish_commit();
    if ((event_grp0.b.ctl_events & 2) || (event_grp23.w & 0x100))
        call_phase_epilogue();
    if (event_grp0.b.line_call_status_flags & 0x40) {
        if (!lrec_cur_id_if_source_is_1()) {
            ui_prompt_elapsed.sl = (int16_t)call_msg_remaining_i16;
            ui_prompt_mode_flags &= ~0x20;
            call_credit_remaining = call_tariff_rate_amount;
            ui_prompt_mode_flags &= ~0x400;
            task_signal(TASK_UI_CALL_INPUT, 0x80);
        }
    }
    if ((event_grp0.b.line_call_status_flags & 0x40) && !(ui_prompt_mode_flags & 0x400) && lrec_cur_id_if_source_is_1()) {
        if (!lrec_current_differs_prev() || cdr_ring_has_room_for_two() || !call_ring_flush_allow_chk()) {
            if (!(ui_prompt_mode_flags & 0x10)) {
                call_wait_in_substate_23();
                sched_lock();
                ui_prompt_mode_flags &= ~0x200;
                sched_unlock();
                call_charge_work = cardslot_time_ref_get();
                call_credit_remaining = (uint32_t)call_tariff_rate_amount + call_charge_work;
                memcpy((void *)RA_tariff_ctx, call_timing_block, 14);
                tariff_amount_to_time_accum((uint32_t)(uint16_t)tariff_ctx.b);
                ui_prompt_mode_flags |= 0x400;
                task_signal(TASK_UI_CALL_INPUT, 0x80);
            } else {
                call_credit_remaining = cardslot_time_ref_get() + (uint32_t)call_tariff_rate_amount;
                task_signal(TASK_UI_CALL_INPUT, 0x80);
            }
        } else {
            timer_cancel(TASK_UI_CALL_INPUT, 0x10, 0xc000);
            timer_cancel(TASK_UI_CALL_INPUT, 0x20, 0xc000);
            lrec_clear();
            cur_tcb_clear_flags6(0x40);
            vfd_clear_line(1);
        }
    }
    if (event_grp23.w & 0x40)
        task_signal(TASK_CALL_UI_EVENTS, 0x80);
}

void call_card_substate_20_hdlr(void)
{
    if (event_grp23.w & 1) {
        if (!call_timing_begin())
            return;
        if (tariff_table_sum_zero_check()) {
            call_flags_a |= 1;
            call_end_request_post();
            return;
        }
        call_sub_state = 0x21;
    }
    if (ui_prompt_mode_flags & 0x800) {
        if ((event_grp0.b.line_call_status_flags & 0x40) || (event_grp23.w & 0x200)) {
            ui_prompt_mode_flags &= ~0x800;
            if (call_sub_state == 0x24) {
                if (!(ui_prompt_mode_flags & 0x10)) {
                    if (lrec_cur_id_if_source_is_1() || !lrec_current_equals_prev() || !(ui_prompt_mode_flags & 0x400)) {
                        ui_prompt_mode_flags &= ~0x400;
                        ui_prompt_elapsed.sl = (int16_t)call_msg_remaining_i16;
                        ui_prompt_mode_flags &= ~0x20;
                        call_credit_remaining = call_tariff_rate_amount;
                    }
                }
                task_signal(TASK_UI_CALL_INPUT, 0x80);
            } else {
                call_phase_epilogue();
            }
        }
    }
    if (event_grp0.b.line_call_status_flags & 0x40) {
        if (!lrec_cur_id_if_source_is_1() && call_sub_state != 0x24) {
            call_gate_tail();
            ui_prompt_mode_flags &= ~0x2000;
            call_charge_update_pending_flag = 0;
        }
    }
    switch (call_sub_state) {
    case 0x20:
        call_credit_remain_clock();
        break;
    case 0x21:
        call_card_substate20_charge_upd();
        break;
    case 0x22:
        call_card_state22_hdlr();
        break;
    case 0x24:
        call_card_state23_hdlr();
        break;
    }
}

void call_substate_event_sw(void)
{
    switch (call_sub_state) {
    case 0:
        if (event_grp23.w & 0x400) {
            call_sub_state = 0x34;
            call_credit_remaining = 0;
        } else if (event_grp23.w & 0x1000) {
            call_sub_state = (ui_call_screen_state == 1) ? 0x32 : 0x30;
            call_credit_remaining = 0;
        }
        break;
    case 1:
        if (event_grp23.w & 0x1000) {
            call_phase_update_by_event(&call_class_a.type, &call_class_a.status, 3);
            rate_adj_card_or_cls_apply();
            if (tariff_table_sum_zero_check()) {
                call_flags_a |= 1;
                call_flags_a &= ~2;
                call_end_request_post();
                break;
            }
        }
        if (event_grp23.w & 0x400) {
            call_sub_state = 0x35;
            call_credit_remaining = 0;
            if (call_end_request_post())
                call_sub_state = 0x35;
        } else if (event_grp23.w & 0x1000) {
            call_credit_remaining = 0;
            if (ui_call_screen_state == 1)
                call_sub_state = 0x33;
            else if (call_end_request_post())
                call_sub_state = 0x31;
        }
        break;
    case 0x30:
        if (event_grp23.w & 1) {
            if (!call_timing_begin())
                break;
            if (tariff_table_sum_zero_check()) {
                call_flags_a |= 1;
                call_flags_a &= ~2;
                call_end_request_post();
                break;
            }
            call_phase_update_by_event(&call_class_a.type, &call_class_a.status, 3);
            rate_adj_card_or_cls_apply();
            if (tariff_table_sum_zero_check()) {
                call_flags_a |= 1;
                call_flags_a &= ~2;
                call_end_request_post();
                break;
            }
            if (event_grp23.w & 0x400) {
                if (call_end_request_post())
                    call_sub_state = 0x35;
            } else if (ui_call_screen_state == 1) {
                call_sub_state = 0x33;
            } else if (call_end_request_post()) {
                call_sub_state = 0x31;
            }
        } else if (event_grp23.w & 0x400) {
            call_sub_state = 0x34;
        }
        break;
    case 0x31:
        if (event_grp23.w & 4) {
            call_sub_state = 0x36;
            if (!call_wait_event_retry_3x())
                call_phase_epilogue();
        }
        if (event_grp23.w & 0x400) {
            if (call_end_request_post())
                call_sub_state = 0x35;
        }
        break;
    case 0x32:
        if (event_grp23.w & 1) {
            call_sub_state = 0x33;
            call_timing_begin();
            if (tariff_table_sum_zero_check()) {
                call_flags_a |= 1;
                call_flags_a &= ~2;
                call_end_request_post();
                break;
            }
            call_phase_update_by_event(&call_class_a.type, &call_class_a.status, 3);
            rate_adj_card_or_cls_apply();
            if (tariff_table_sum_zero_check()) {
                call_flags_a |= 1;
                call_flags_a &= ~2;
                call_end_request_post();
                break;
            }
            if (event_grp23.w & 0x400) {
                if (call_end_request_post())
                    call_sub_state = 0x35;
            }
        } else if (event_grp23.w & 0x400) {
            call_sub_state = 0x34;
        }
        break;
    case 0x33:
        if (event_grp23.w & 0x400) {
            if (call_end_request_post())
                call_sub_state = 0x35;
        }
        break;
    case 0x34:
        if (event_grp23.w & 1) {
            if (call_timing_begin() == 1) {
                if (tariff_table_sum_zero_check()) {
                    call_flags_a |= 1;
                    call_flags_a &= ~2;
                    call_end_request_post();
                    break;
                }
                call_phase_update_by_event(&call_class_a.type, &call_class_a.status, 3);
                rate_adj_card_or_cls_apply();
                if (tariff_table_sum_zero_check()) {
                    call_flags_a |= 1;
                    call_flags_a &= ~2;
                    call_end_request_post();
                    break;
                }
                call_sub_state = 0x35;
                if (call_end_request_post())
                    call_sub_state = 0x35;
            }
        }
        break;
    case 0x35:
        if (event_grp23.w & 4) {
            call_sub_state = 0x36;
            if (!call_wait_event_retry_3x())
                call_phase_epilogue();
        }
        break;
    case 0x36:
        if (event_grp23.w & 0x200) {
        }
        break;
    }
}

void call_substate_00_hdlr(void)
{
    if (event_grp23.w & 1) {
        if (!call_timing_begin())
            return;
        if (tariff_table_sum_zero_check()) {
            call_flags_a |= 1;
            call_flags_a &= ~2;
            call_end_request_post();
            return;
        }
        call_sub_state = 1;
        task_signal(TASK_UI_CALL_EVENT, 0x400);
    }
    if (event_grp23.w & 0x1000) {
        switch (call_phase) {
        case 3:
            call_sub_state = (call_sub_state == 0) ? 0x10 : 0x11;
            event_grp23.w &= ~1;
            ui_prompt_mode_flags |= 1;
            cur_tcb_clear_flags6(0x40);
            call_substate_timing_begin();
            break;
        case 1:
            cur_tcb_clear_flags6(0x40);
            cur_tcb_clear_flags6(0x20);
            call_substate_event_sw();
            break;
        case 0x10:
            call_sub_state = (call_sub_state == 0) ? 0x20 : 0x21;
            event_grp23.w &= ~1;
            cur_tcb_clear_flags6(0x20);
            call_card_substate_20_hdlr();
            break;
        }
    }
}

uint16_t call_ui_events_disp_substate(void)
{
    uint8_t n;

    if (event_grp23.w & 2) {
        ui_event_handler(4, 0);
        task_block(TASK_CALL_UI_EVENTS);
    }
    if (event_grp0.b.ctl_events & 1) {
        line_event_notify(0xb);
        ui_event_handler(4, 0);
        task_block(TASK_CALL_UI_EVENTS);
    }
    if (event_grp23.w & 0x80)
        call_phase_epilogue();
    n = call_sub_state & 0xf0;
    switch (n) {
    case 0:
        call_substate_00_hdlr();
        break;
    case 0x10:
        call_substate_timing_begin();
        break;
    case 0x20:
        call_card_substate_20_hdlr();
        break;
    case 0x30:
        call_substate_event_sw();
        break;
    }
    return 0;
}

void call_phase_update_by_event(uint8_t *p, uint8_t *q, uint8_t fl)
{
    uint8_t hi;
    uint8_t r;
    uint8_t ok;

    if (fl & 1) {
        if ((call_flags_a & 1) || (call_flags_9466 & 0x40) || (*p & 0xf) == 7 || (*p & 0xf) == 8) {
            hi = 0x20;
        } else {
            switch (call_phase) {
            case 3:
                hi = 0x30;
                break;
            case 1:
                if (dial_pack_state_9582 != 2) {
                    hi = (uint8_t)(call_phase_flags_aad3 << 4);
                } else {
                    hi = 0x40;
                    if (!(dial_pack_flags_9586 & 8) || (cdr_accum_state_flags & 0x10))
                        hi = 0x50;
                }
                break;
            case 0x10:
                r = slot_find_first_active();
                hi = line_cfg_b2_get(r);
                break;
            default:
                hi = (uint8_t)(call_phase_flags_aad3 << 4);
                break;
            }
        }
        *p = (*p & 0xf) | hi;
    }
    if (fl & 2) {
        if ((*p & 0xf) == 8 || (*p & 0xf) == 7)
            return;
        switch (dial_class_variant) {
        case 0:
            if (*q == 1)
                *p = (*p & 0xf0) | q[2];
            else
                *p = (*p & 0xf0) | 3;
            break;
        case 1:
            *p = (*p & 0xf0) | 4;
            break;
        case 2:
            *p = (*p & 0xf0) | 5;
            break;
        }
        if (call_mode_flags_9464 & 2) {
            ok = 1;
            r = slot_find_first_active();
            hi = line_cfg_b2_get(r);
            if (hi >= 0x80 || ((call_event_flags & 0x20) && (call_phase_flags_aad3 & 8) && call_phase == 2))
                ok = 0;
            if (ok)
                *p = (*p & 0x70) | 6;
            else
                *p = (*p & 0xf0) | 6;
        }
    }
}

/* snapshot_save_or_restore: a snapshot routine between call routines -- the ROM places it here (link order kept) */

void snapshot_save_or_restore(void)
{
    if (cdr_flags_98c8 == 0) {
        cdr_flags_98c8 |= 2;
        if (rec_b2d6_hdr.w)
            memcpy(cdr_record_snapshot, &cdr_open_record_buf.cdr_open_rec_type_byte, 0x36);
        else
            memcpy(cdr_record_snapshot, cdr_call_record_buf.f.cdr_record_header_byte, 0x36);
        memcpy(call_dial_digits_snapshot, dial_digits.raw, 0xa);
    } else {
        memcpy(dial_digits.raw, call_dial_digits_snapshot, 0xa);
        memcpy(cdr_call_record_buf.f.cdr_call_date_time6, call_snapshot_aux_buf, 6);
    }
}

void call_record_snapshot_save(void)
{
    int32_t d;
    uint8_t aux;

    memcpy(call_card_digits_backup, card_digits, 10);
    if (!(cdr_flags_98c8 & 4)) {
        aux = card_slot_aux_byte;
        card_slot_aux_byte = call_card_aux_snapshot;
    }
    cdr_close_record_commit(0);
    cdr_accum_fields_reset(1);
    if (!(cdr_flags_98c8 & 4)) {
        cdr_flags_98c8 |= 4;
        memcpy(card_digits, call_card_digits_backup, 10);
        card_slot_aux_byte = aux;
    }
    d = (int32_t)cdr_call_record_buf.f.cardslot_timestamp_seconds;
    if (d > 7)
        d = 0;
    cdr_call_record_build(d);
    cdr_accum_fields_reset(4);
    memcpy(dial_digits.raw, call_dial_digits_snapshot, 10);
    memcpy(call_record_snapshot_buf, call_card_digits_backup, 10);
    memcpy(cdr_call_record_buf.f.cdr_call_date_time6, call_snapshot_aux_buf, 6);
    call_flags_952c |= 1;
    memset(cdr_call_record_buf.f.cdr_call_auth_stage, 0, 8);
    cdr_call_record_buf.raw[0] = sum8_buf(cdr_call_record_buf.f.cdr_record_header_byte, 0x3a);
}

void call_slot_busy_check(void)
{
    uint8_t busy;

    if (call_flags_9466 & 4) {
        if (line_records.raw[(uint16_t)ui_call_screen_tab_index * (uint16_t)0x39] & 0x40) {
            busy = 1;
        } else {
            switch (call_mode_9465 & 0xf) {
            case 1:
            case 2:
            case 0xb:
            case 0xf:
                busy = 0;
                break;
            default:
                busy = 1;
                break;
            }
        }
        if (busy)
            call_phase_nibble_validate(2, 7);
    }
}

void call_timers_sub_rec_seconds(void)
{
    struct cdr_call_record_buf_s *rec;
    int32_t t;

    if (rec_b2d8_hdr.w)
        rec = (struct cdr_call_record_buf_s *)rec_b2d8_hdr.p;
    else
        rec = (struct cdr_call_record_buf_s *)rec_b2d6_hdr.p;
    if (rec) {
        t = rec->cardslot_timestamp_seconds;
        sched_lock();
        ui_prompt_elapsed.sl = ui_prompt_elapsed.sl - t;
        call_acct_countdown_secs = call_acct_countdown_secs - (uint16_t)t;
        call_msg_remaining_i16 = call_msg_remaining_i16 - (uint16_t)t;
        ui_prompt_elapsed_snapshot.sl = ui_prompt_elapsed_snapshot.sl - t;
        sched_unlock();
    }
}

void cdr_active_rec_ts_capture(void)
{
    struct cdr_call_record_buf_s *rec;

    if (rec_b2d8_hdr.w)
        rec = (struct cdr_call_record_buf_s *)rec_b2d8_hdr.p;
    else
        rec = (struct cdr_call_record_buf_s *)rec_b2d6_hdr.p;
    if (rec) {
        timer_now.l = 0;
        sched_locked_snapshot4(&rec->cardslot_timestamp_seconds, rec);
    }
}
