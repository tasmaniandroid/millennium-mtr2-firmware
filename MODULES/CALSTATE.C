/* CALSTATE.C -- Call state dispatch/adjust/step, status query, state vars reset.
 * 16 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void call_charge_commit_seq();
extern void cdr_close_record_commit();
extern void cdr_open_record_stage();
extern void swipe_state_run_if_active();
extern void call_accounting_reset_full();
extern void cdr_accum_fields_reset();
extern uint8_t call_phase_nibble_validate();
extern void call_acct_reset_partial();
extern void ui_msg_request_4_a0_wrapper();
extern void dial_class_match_route(uint8_t *a, const uint8_t *b);
extern uint8_t call_aux_stage7_idle_test();
extern void call_route_translate();
extern uint8_t call_dial_confirm_route_check();
extern void call_dial_confirm_enter();
extern void call_dial_route_start();
extern void aux_dev_state_init();
extern uint8_t call_aux_rdy_far_b24_codes(void);
extern void call_aux_display_update(void);
extern uint8_t call_task26_byte6_cleanup();
extern void lrec_save_current_to_prev();
extern void cardslot_clear_tsvalid_call();
extern void lrec_mark_valid();
extern void aux_dev_shutdown_clear_bufs();
extern uint8_t nibble_codes_to_chars();
extern void call_mode_clear_bit2_revert();
extern void call_0d_teardown();
extern void call_aux_stage_10_to_11();

#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "ALMLOG.H"
#include "AUXSTAGE.H"
#include "CALACCT.H"
#include "CALDIGCP.H"
#include "CALENDCK.H"
#include "CALEVDSP.H"
#include "CALMODCH.H"
#include "CALPHVAL.H"
#include "CALPOST.H"
#include "CALROUTE.H"
#include "CALSTATE.H"
#include "CALWTMR.H"
#include "CDRREC.H"
#include "CDRRESET.H"
#include "DLAHAND.H"
#include "DTMEVT.H"
#include "ERRCTR.H"
#include "HWPORTC3.H"
#include "KSCHED.H"
#include "LINEND.H"
#include "LRCSTATE.H"
#include "NCCSESS.H"
#include "PERTXQ.H"
#include "SWPCTL.H"
#include "SWPSTATE.H"
#include "TMRSLOT.H"
#include "UIMODE.H"
#include "UISTATE.H"
#include "UTLCONV.H"
/* prototypes from AUXIO.H, DIAVALID.H, KIPC.H, PERLINK.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_block(uint16_t);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_or_flags4_locked(uint16_t a, uint16_t b);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */

#include <STRING.H>

#undef diag_inc_thunk

#define diag_inc_thunk(a) ncc_diag_inc((uint16_t *)(uintptr_t)(a))

/* ---- functions this module calls ---- */

extern void periph_phase_request_push(uint8_t a);
extern void task_clear_flags(uint16_t a, uint16_t b);
extern void task_evt_clear_locked(uint16_t t);
extern void task_flags_reset_clr_slots(uint16_t t);
extern void task_or_byte6(uint16_t t, uint16_t b);

/* ---- functions defined in this module ---- */
void call_state_dispatch_sub(uint8_t *dst, int8_t b, int8_t c, uint8_t *src);
void call_state_adjust_a(uint16_t w1, uint16_t w2, uint8_t b);
void call_state_adjust_b(uint16_t w1, uint8_t b, int8_t c);
void call_state_adjust_c(uint16_t w1);
void call_status_query(void);
void call_state_step(uint8_t mode);
void call_state_vars_reset(void);
void call_session_buffers_clear(void);
void call_enter_state_12(void);
void call_reset_to_idle_core(uint8_t unused);
void call_reset_to_idle(void);
void call_enter_idle_reset(void);
void call_event_dispatch_body(uint8_t a);
void call_event_dispatch_switch(uint8_t a);
uint8_t call_key_post_if_ready(uint8_t t, uint8_t c);
uint8_t call_dial_flag0_in_phase3(void);

void call_state_dispatch_sub(uint8_t *dst, int8_t b, int8_t c, uint8_t *src)
{
    uint8_t buf[52];
    uint8_t *w;
    uint8_t *save;
    int8_t i;
    w = buf;
    save = dst;
    for (i = 0; i < b; i++)
        *w++ = *dst++;
    for (i = 0; i < c; i++)
        dst++;
    while (*src)
        *w++ = *src++;
    do {
        *w++ = *dst;
    } while (*dst++);
    w = buf;
    dst = save;
    do {
        *dst++ = *w;
    } while (*w++);
}

void call_state_adjust_a(uint16_t w1, uint16_t w2, uint8_t b)
{
    if (call_flags_a & 8) {
        switch (call_dial_record_type_flag) {
        case 0: b += 5; break;
        case 1: b += 7; break;
        }
    }
    call_state_dispatch_sub((uint8_t *)w1, b, 0, (uint8_t *)w2);
}

void call_state_adjust_b(uint16_t w1, uint8_t b, int8_t c)
{
    uint8_t loc;
    if (call_flags_a & 8) {
        switch (call_dial_record_type_flag) {
        case 0: b += 5; break;
        case 1: b += 7; break;
        }
    }
    loc = 0;
    call_state_dispatch_sub((uint8_t *)w1, b, c, &loc);
}

void call_state_adjust_c(uint16_t w1)
{
    uint8_t v;
    uint8_t loc;
    if (call_flags_a & 8) {
        switch (call_dial_record_type_flag) {
        case 0: v = 5; break;
        case 1: v = 7; break;
        }
        loc = 0;
        call_state_dispatch_sub((uint8_t *)w1, 0, v, &loc);
    }
}

void call_status_query(void)
{
    uint8_t buf[52];
    if (call_class_a.status != 1 && (call_dial_flags_aab9 & 0x80) && (call_route_hdr.call_state_9445 & 0x0f) != 8) {
        switch (call_msg_digit_buf.line_flags_93cc) {
        case 2:
            if (tariff_code_word != 0) {
                buf[0] = 1;
                nibble_codes_to_chars(buf + 1, &tariff_code_word);
                call_state_adjust_a((uint16_t)dial_class_entry_buf, (uint16_t)buf, 0);
            }
            break;
        case 3:
            buf[0] = 1;
            buf[1] = 0;
            call_state_adjust_a((uint16_t)dial_class_entry_buf, (uint16_t)buf, 0);
            break;
        case 6:
            if (tariff_code_word != 0) {
                nibble_codes_to_chars(buf, &tariff_code_word);
                call_state_adjust_a((uint16_t)dial_class_entry_buf, (uint16_t)buf, 1);
            } else {
                call_state_adjust_b((uint16_t)dial_class_entry_buf, 0, 1);
            }
            break;
        }
    }
}

void call_state_step(uint8_t mode)
{
    uint8_t *p;

    p = 0;
    if (call_task26_byte6_cleanup())
        return;
    dla_handoff_try_idle_check(2);
    task_clear_flags(TASK_CALL_UI_EVENTS, 1);   /* 2.12 */
    switch (mode) {
    case 0:
    default:
        call_mode_flags_9464 &= 0xef;
        break;
    case 2:
        if (call_mode_flags_9464 & 0x20)
            call_mode_flags_9464 &= 0xef;
        else
            call_mode_flags_9464 |= 0x20;
        if (line_sub == 9)
            call_mode_flags_9464 &= 0xef;
        if (dial_pack_state_9582 == 2 && !(dial_pack_flags_9586 & 8) && call_coin_route_pending != 0)
            call_mode_flags_9464 &= 0xef;
        break;
    case 1:
        if (!(call_mode_flags_9464 & 0x20))
            call_mode_flags_9464 &= 0xef;
        else
            call_mode_flags_9464 &= 0xdf;
        if ((dial_pack_flags_9586 & 8) && call_class_a.type == 0x43 && dial_class_variant == 0 && (dial_option_flags_aab6 & 0x20))
            call_mode_flags_9464 &= 0xef;
        break;
    case 3:
        call_mode_flags_9464 |= 0x10;
        if (call_mode_flags_9464 & 0x20)
            call_mode_flags_9464 &= 0xdf;
        else
            call_mode_flags_9464 |= 0x20;
        break;
    }
    if (!(call_mode_flags_9464 & 0x10)) {
        memcpy((uint8_t *)&call_route_hdr, &call_class_a.status, 8);
        memcpy(dial_class_entry_buf, dial_digit_buf, 0x34);
    }
    if (call_mode_flags_9464 & 1) {
        p = dial_class_entry_buf;
        while (*p)
            p++;
        if ((uint16_t)(RA_dial_class_entry_buf + 51) != (uint16_t)p) {
            *p++ = call_state_fill_byte;
            *p = 0;
        }
    }
    call_status_query();
    call_route_translate();
    call_route_hdr.dial_state_clear_flag = 0;
    dial_class_match_route(dial_class_entry_buf, (uint8_t *)&call_route_hdr);
    if ((call_route_hdr.call_state_9445 & 0x0f) != 0x0b || ((call_route_hdr.dial_byte_9444 & 0x40) && call_phase == 3)) {
        /* 2.12: the 2.11 3f40/3f46/3f58/3f5e/66d3 chain became three bank-57 routines */
        if (call_dial_confirm_route_check()) {
            if (call_coin_route_pending != 0)
                call_dial_route_start(1);
            else
                call_dial_confirm_enter();
        } else
            call_dial_route_start(0);
    } else {
        call_route_hdr.call_state_9445 = (call_route_hdr.call_state_9445 & 0xf0) | 0x0b;
        call_mode_9465 = (call_mode_9465 & 0xf0) | 0x0b;
        ui_post_result_to_task10(0);
        call_state = 3;
    }
}

void call_state_vars_reset(void)
{
    call_dial_buf_saved_flag = 0;
    aux_dev_state_init();        /* 2.12 target 39:61b4 */
    call_flags_a = 0;
    call_msg_digit_buf.cdr_rec_valid_flag = 0;
    call_mode_flags_9464 = 0;
    call_mode_9465 = 0x2f;
    call_flags_9466 &= 0x80;
    call_msg_flags = 0x20;
    memset(&cdr_flags_9468, 0, 6);
    call_line_rec_in_use = 0;
    call_tone_step = 0;
    call_tone_state = 0;
    ui_msg_request_4_a0_wrapper();
    call_acct_reset_partial();
    ui_prompt_mode_flags &= 1;
    dialstr_parse_done_flag = 0;
    if (call_aux_stage7_idle_test())   /* 2.12: idle state 0 instead of 1 when the bank-39 test holds */
        call_state = 0;
    else
        call_state = 1;
    call_charge_timer_state = 0;
    rate_adjust_flags = 0;
    dial_class_resolved_flag = 0;   /* 2.12 */
    call_0d_teardown();                 /* 2.12 */
}

void call_session_buffers_clear(void)
{
    alt_digit_timer_ticks = 0;
    alt_digit_mode_flag = 0;
    memset(call_alt_digit_src, 0, 5);
    memset(dial_digit_save_buf, 0, 0x34);
    memset(dial_digit_buf, 0, 0x34);
    memset(pin_buf, 0, 4);
    memset(swipe_sample_buf, 0, 0x200);   /* 2.12: 0x200 B (2.11 0xff) */
    call_charge_update_pending_flag = 0;
    lrec_save_current_to_prev();
    call_coin_route_pending = 0;
    call_mode_sel_src = 0xff;
    memset(call_card_digits_out, 0, 0x18);
    line_sub = 0;                         /* 2.12: ui_dial_flags, call_acct_poll_count, 9431, hook-return flag kept */
    call_hold_pending_flag = 0;
    portc3_release_signal_task();
    dla_handoff_try_idle_check(1);
    call_mode_sel_code = 0xff;
    dial_class_flags_942c = 0;
    dial_class_enable_flag = 0;
    call_route_index_sel = 0xff;
    ram_u8_9459 = 0;                      /* 2.12 */
    dial_pack_flags_9586 = 0;
    dial_class_variant = 0;
    card_slot_aux_byte = 0;
    task_clear_flags(TASK_CALL_STATE, 2);
    call_period_timer_armed = 0;
    call_flags_9540 = 0;
    if (!(ui_cardslot_flags.b.lo & 8))
        swipe_rx_enable_alt = 0;
    call_msg_digit_buf.rate_msg_mode_state = 0;
    call_msg_digit_buf.call_display_msg_4b_shown_flag = 0;
}

void call_enter_state_12(void)
{
    if (call_state != 0x12) {
        task_set_flags(TASK_CALL_STATE, 1, 0x1f4);
        call_state = 0x12;
        ram_u8_9804 = 0x80;
        ui_screen_state_init();
    }
}

void call_reset_to_idle_core(uint8_t unused)
{
    task_clear_flags(TASK_UI, 4);
    call_session_buffers_clear();
    if ((dla_handoff_flags & 2) == 0) {
        if (call_state == 0x12) {
            call_teardown_clr_tsk_slots();
            ui_screen_reset_to_1();
            call_state = 0;
        }
        call_phase_valid_flags = 0;
        call_phase_nibble_validate(8, 0);
        if (call_state == 0) {
            ram_u8_9804 = 0;
            dla_handoff_flags |= 1;
            dla_handoff_flags &= 0xef;
            ui_call_screen_state = 0;
            dtmf_event_flags_update(1);
            periph_txq_put_char(0x3d);
            cdr_accum_fields_reset(7);
            if (call_end_keep_acct_flag == 0 && (ui_dial_flags & 1) == 0) {
                call_phase = ui_mode_phase_request;
                call_accounting_reset_full();
                swipe_reset_restart_dma();
            }
            if (call_phase == 2 || call_phase == 1) {
                task_or_byte6(TASK_CALL_STATE, 0x40);
                task_or_byte6(TASK_CALL_UI_EVENTS, 0x40);
                swipe_state_run_if_active();
                swipe_rx_set_enable();
            }
            if (call_end_keep_acct_flag != 0 || (ui_dial_flags & 1) != 0)
                ui_call_screen_enter_mode(1);
            else {
                call_open_count_a = 0;
                cnt_9473 = 0;
                ui_screen_state_init();
            }
            call_state_vars_reset();
            call_flags_9466 = 0;
            task_or_flags4_locked(TASK_CALL_STATE, 0x30);
            task_evt_clear_locked(TASK_CALL_STATE);
        } else if (call_state == 0x0f) {
            dla_handoff_flags |= 1;
            dla_handoff_flags &= 0xef;
            cdr_accum_fields_reset(7);
            call_tone_state = 1;
            task_signal(TASK_RELAY_SEQ_C, 1);
            task_or_byte6(TASK_CALL_STATE, 2);
            dtmf_event_flags_update(1);
            ui_screen_state_init();
            call_state = 0x10;
            call_phase_nibble_validate(2, 1);
            call_mode_9465 = 0x20;
            cdr_open_record_stage();
        } else {
            error_report(0x53);
            error_report(0x2030);
            call_state = 0x11;
        }
    } else
        call_enter_state_12();
}

void call_reset_to_idle(void)
{
    task_clear_flags(TASK_CALL_INPUT_FLAGS, 1);
    if (call_aux_rdy_far_b24_codes())
        call_aux_display_update();
    else
        call_reset_to_idle_core(0);
}

void call_enter_idle_reset(void)
{
    dla_handoff_flags &= 0xfa;
    if (swipe_sensor_any)
        dla_handoff_flags |= 0x10;
    ram_u8_9804 = 0;
    if (call_phase == 2 || call_phase == 3 || (call_phase == 1 && (call_flags_9540 & 2))) {
        periph_phase_request_push(4);
        periph_phase_request_push(2);
    }
    if (craft_session_active == 0) {
        call_state = 0;
        ui_mode_select_and_enter();
    } else {
        call_state = 0x11;
        ui_event_handler(4, 0);
    }
    dtmf_sess_event_flags_hdlr(9);
    swipe_disable();
    memset(swipe_sample_buf, 0, 0x200);
    task_flags_reset_clr_slots(TASK_CALL_STATE);
    task_flags_reset_clr_slots(TASK_CALL_UI_EVENTS);
    task_block(TASK_CALL_UI_EVENTS);
    task_block(TASK_CALL_STATE_EVENT);
    line_event_notify(2);
    call_sub_state = 0;
}

void call_event_dispatch_body(uint8_t a)
{
    uint8_t *p;
    aux_dev_capture_active_flag = 0;
    periph_txq_put_char(0x2a);
    lrec_mark_valid();
    call_coin_route_pending = 0;
    call_tone_step = 0;
    if (ui_call_screen_state == 1)
        dla_handoff_try_idle_check(0);
    call_mode_clear_bit2_revert();
    if (call_state == 0x12)
        return;
    call_state_post_disp();
    call_msg_digit_buf.rate_msg_mode_state = 0;
    call_msg_digit_buf.call_display_msg_4b_shown_flag = 0;
    switch (call_state) {
    case 0:
        error_report(0x53);
        error_report(0x2030);
        break;
    case 1:
        speech_prompt_reset_on_wait();
        if ((call_mode_9465 & 0x0f) == 0x0f) {
            cdr_close_record_commit(1);
        } else if (a == 0) {
            call_mode_9465 = (call_mode_9465 & 0xf0) | 2;
            call_phase_nibble_validate(2, 3);
        }
        call_sub_state = 0;
        break;
    case 3:
    case 0x11:
        periph_txq_put_char(0x40);
        if ((call_mode_9465 & 0x0f) == 0x0b)
            call_phase_nibble_validate(2, 6);
        else
            call_phase_nibble_validate(2, 3);
        call_sub_state = 0;
        break;
    case 8:
    case 0x0c:
        periph_txq_put_char(0x40);
        call_phase_nibble_validate(2, 2);
        call_mode_9465 = (call_mode_9465 & 0xf0) | 1;
        call_sub_state = 0;
        break;
    case 0x64:
        if (lrec_cur_id_if_source_is_1())
            cardslot_clear_tsvalid_call();
        periph_txq_put_char(0x40);
        call_charge_commit_seq();
        call_sub_state = 0;
        break;
    case 0x0e:
        call_sub_state = 0;
        break;
    case 0x10:
        periph_txq_put_char(0x40);
        call_sub_state = 0;
        break;
    default:
        periph_txq_put_char(0x40);
        call_mode_9465 = (call_mode_9465 & 0xf0) | 2;
        call_phase_nibble_validate(2, 3);
        break;
    }
    if (cdr_list_ring.f.stored.u != 0) {
        if (call_dispatch_timer_ticks_a != 0 && (call_mode_flags_9464 & 2) && (call_mode_9465 & 0x0f) > 2 &&
            call_mode_9465 != 0x2f && (call_mode_9465 & 0x0f) != 0x0b) {
            p = timer_cancel_by_key(TASK_DLA, 0x4000, 0xc000);
            if (p == 0 || *(int32_t *)(p + 7) > dl_schedule_timer_arg.sl + call_dispatch_timer_ticks_a) {
                timer_slot_start(TASK_DLA, 0x4000, 0x108, call_dispatch_timer_ticks_a, 0, 0);
                craft_status_bytes.f.craft_status_flags_9843 |= 8;
                ncc_cdr_pending_bits |= 1;
            }
        } else if (call_dispatch_timer_ticks_b != 0 && (call_mode_9465 & 0x0f) > 2 && call_mode_9465 != 0x2f &&
                   (call_mode_9465 & 0x0f) != 0x0b) {
            p = timer_cancel_by_key(TASK_DLA, 0x4000, 0xc000);
            if (p == 0 || *(int32_t *)(p + 7) > dl_schedule_timer_arg.sl + call_dispatch_timer_ticks_b) {
                timer_slot_start(TASK_DLA, 0x4000, 0x108, call_dispatch_timer_ticks_b, 0, 0);
                craft_status_bytes.f.craft_status_flags_9843 |= 8;
                ncc_cdr_pending_bits |= 2;
            }
        }
    } else {
        ncc_cdr_pending_bits &= 0xfc;               /* 2.12 */
        timer_cancel(TASK_DLA, 0x4000, 0xc000);
    }
    cdr_close_record_commit(0);
    call_enter_idle_reset();
    call_aux_stage_10_to_11();                      /* 2.12 */
}

void call_event_dispatch_switch(uint8_t a)
{
    if ((dla_handoff_flags & 1) && call_aux_rdy_far_b24_codes() && (call_state == 0x64 || call_state == 0x0c))
        call_aux_display_update();
    else {
        if (ui_dial_flag0_test())
            aux_dev_shutdown_clear_bufs();
        call_end_keep_acct_flag = 0;
        call_event_dispatch_body(a);
    }
}

uint8_t call_key_post_if_ready(uint8_t t, uint8_t c)
{
    uint8_t r;
    r = 0;
    if (((dla_handoff_flags & 1) && !(dla_handoff_flags & 4)) ||
        ((dla_handoff_flags & 4) && ((call_state > 8 && call_state < 0x0e) || call_state == 5 || call_state == 0x13))) {
        context_push(TASK_CALL_STATE, 1, t);
        task_signal(TASK_CALL_TONE, 0x10);
        r = 1;
    }
    return r;
}

uint8_t call_dial_flag0_in_phase3(void)
{
    if (ui_dial_flag0_test() && call_phase == 3)
        return 1;
    return 0;
}
