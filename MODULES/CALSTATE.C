/* CALSTATE.C -- Call state dispatch/adjust/step, status query, state vars reset.
 * Window 27, logical 54F7-6018; 11 C function(s).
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
extern void dial_class_match_route(uint8_t *a, uint8_t *b);
extern void call_route_translate();
extern void aux_dev_state_init(void);
extern uint8_t call_aux_rdy_far_b24_codes(void);
extern void call_aux_display_update(void);
extern uint8_t call_task26_byte6_cleanup();
extern void lrec_save_current_to_prev();
extern void cardslot_clear_tsvalid_call();
extern void lrec_mark_valid();
extern uint8_t nibble_codes_to_chars();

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
#include "HW.H"
#include "PERIPH.H"
#include "UI.H"
#include "CALL.H"
#include "CALACCT.H"
#include "CALDIGCP.H"
#include "CALEVDSP.H"
#include "CALEVENT.H"
#include "CALPHVAL.H"
#include "CALPOST.H"
#include "CALROUTE.H"
#include "CALSTATE.H"
#include "CALWTMR.H"
#include "CDRREC.H"
#include "CDRRESET.H"
#include "DIANUM.H"
#include "DLAHAND.H"
#include "FARWRB24.H"
#include "HWPORTC3.H"
#include "LINEND.H"
#include "LRCSTATE.H"
#include "PERLINK.H"
#include "SWPCTL.H"
#include "SWPSTATE.H"
#include "TMRSLOT.H"
#include "UIMODE.H"
#include "UISTATE.H"
#include "UTLCONV.H"
/* prototypes from AUXDEV.H, DIAVALID.H, DTMEVT.H, KIPC.H, PERTXQ.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void error_report(uint16_t err);   /* hand asm, ASM/PERTXQ.ASI */
extern void task_block(uint16_t);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_or_flags4_locked(uint16_t a, uint16_t b);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */





/* ---- functions this module calls ---- */

extern void dtmf_event_flags_update(uint16_t a);
extern void dtmf_sess_event_flags_hdlr(uint16_t a);
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void * memset();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void periph_txq_put_char(uint8_t code);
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
void call_state_step(uint8_t mode, uint8_t unused);
void call_state_vars_reset(void);
void call_session_buffers_clear(void);
void call_reset_to_idle(void);
void call_enter_idle_reset(void);
void call_event_dispatch_switch(uint8_t a);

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

void call_state_step(uint8_t mode, uint8_t unused)
{
    uint8_t *p;
    uint8_t r;

    p = 0;
    if (call_task26_byte6_cleanup())
        return;
    dla_handoff_try_idle_check(2);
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
        if ((uint16_t)0x93a4 != (uint16_t)p) {
            *p++ = call_state_fill_byte;
            *p = 0;
        }
    }
    call_status_query();
    call_route_translate();
    call_route_hdr.dial_state_clear_flag = 0;
    dial_class_match_route(dial_class_entry_buf, (uint8_t *)&call_route_hdr);
    if ((call_route_hdr.call_state_9445 & 0x0f) != 0x0b || ((call_route_hdr.dial_byte_9444 & 0x40) && call_phase == 3)) {
        if (call_pending_check_mode8())
            call_pending_post();
        else {
            r = dial_class_select();
            if (r)
                dial_class_resolve_flags(r);
            else
                call_dial_reset_decode();
        }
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
    aux_dev_state_init();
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
    call_state = 1;
    call_charge_timer_state = 0;
    rate_adjust_flags = 0;
}

void call_session_buffers_clear(void)
{
    alt_digit_timer_ticks = 0;
    alt_digit_mode_flag = 0;
    memset(call_alt_digit_src, 0, 5);
    memset(dial_digit_save_buf, 0, 0x34);
    memset(dial_digit_buf, 0, 0x34);
    memset(pin_buf, 0, 4);
    memset(swipe_sample_buf, 0, 0xff);
    call_charge_update_pending_flag = 0;
    lrec_save_current_to_prev();
    call_coin_route_pending = 0;
    call_mode_sel_src = 0xff;
    memset(call_card_digits_out, 0, 0x18);
    ui_dial_flags = 0;
    call_acct_poll_count = 0;
    line_sub = 0;
    call_state_m_9431_clear = 0;
    call_msg_digit_buf.call_hook_return_flag = 0;
    call_hold_pending_flag = 0;
    portc3_release_signal_task();
    dla_handoff_try_idle_check(1);
    call_mode_sel_code = 0xff;
    dial_class_flags_942c = 0;
    dial_class_enable_flag = 0;
    call_route_index_sel = 0xff;
    dial_pack_flags_9586 = 0;
    dial_class_variant = 0;
    card_slot_aux_byte = 0;
    task_clear_flags(9, 2);
    call_period_timer_armed = 0;
    call_flags_9540 = 0;
    if (!(ui_cardslot_flags.b.lo & 8))
        swipe_rx_enable_alt = 0;
    call_msg_digit_buf.rate_msg_mode_state = 0;
    call_msg_digit_buf.call_display_msg_4b_shown_flag = 0;
}

void call_reset_to_idle(void)
{
    task_clear_flags(0x20, 1);
    if (call_aux_rdy_far_b24_codes()) {
        call_aux_display_update();
        return;
    }
    task_clear_flags(0x13, 4);
    call_session_buffers_clear();
    if (dla_handoff_flags & 2)
        goto L5c64;
    if (call_state == 0x12) {
        call_teardown_clr_tsk_slots();
        ui_screen_reset_to_1();
        call_state = 0;
    }
    call_phase_valid_flags = 0;
    call_phase_nibble_validate(8, 0);
    if (call_state != 0)
        goto L5bf0;
    dla_handoff_flags |= 1;
    ui_call_screen_state = 0;
    dtmf_event_flags_update(1);
    periph_txq_put_char(0x3d);
    cdr_accum_fields_reset(7);
    call_phase = ui_mode_phase_request;
    call_accounting_reset_full();
    swipe_reset_restart_dma();
    if (call_phase == 2 || call_phase == 1) {
        task_or_byte6(9, 0x40);
        task_or_byte6(0x1c, 0x40);
        swipe_state_run_if_active();
        swipe_rx_set_enable();
    }
    call_open_count_a = 0;
    cnt_9473 = 0;
    ui_screen_state_init();
    call_state_vars_reset();
    call_flags_9466 = 0;
    task_or_flags4_locked(9, 0x30);
    task_evt_clear_locked(9);
    return;
L5bf0:
    if (call_state == 0x0f) {
        dla_handoff_flags |= 1;
        cdr_accum_fields_reset(7);
        call_tone_state = 1;
        task_signal(0x0f, 1);
        task_or_byte6(9, 2);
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
    return;
L5c64:
    if (call_state != 0x12) {
        task_set_flags(9, 1, 0x1f4);
        call_state = 0x12;
        ui_screen_state_init();
    }
}

void call_enter_idle_reset(void)
{
    dla_handoff_flags &= 0xfe;
    if (call_phase == 2 || call_phase == 3 || (call_phase == 1 && (call_flags_9540 & 2))) {
        periph_phase_request_push(4);
        periph_phase_request_push(2);
    }
    call_state = 0;
    ui_mode_select_and_enter();
    dtmf_sess_event_flags_hdlr(9);
    swipe_disable();
    memset(swipe_sample_buf, 0, 0xff);
    task_flags_reset_clr_slots(9);
    task_flags_reset_clr_slots(0x1c);
    task_block(0x1c);
    task_block(0x26);
    line_event_notify(2);
    call_sub_state = 0;
}

void call_event_dispatch_switch(uint8_t a)
{
    uint8_t *p;
    periph_txq_put_char(0x2a);
    lrec_mark_valid();
    if (call_aux_rdy_far_b24_codes() && (call_state == 0x0d || call_state == 0x0c)) {
        call_aux_display_update();
        return;
    }
    aux_dev_capture_active_flag = 0;
    call_coin_route_pending = 0;
    call_tone_step = 0;
    if (ui_call_screen_state == 1)
        dla_handoff_try_idle_check(0);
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
    case 0x0a:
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
    case 0x0d:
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
            p = timer_cancel_by_key(8, 0x4000, 0xc000);
            if (p == 0 || *(int32_t *)(p + 7) > dl_schedule_timer_arg.sl + call_dispatch_timer_ticks_a) {
                timer_slot_start(8, 0x4000, 0x108, call_dispatch_timer_ticks_a, 0, 0);
                craft_status_bytes.f.craft_status_flags_9843 |= 8;
                ncc_cdr_pending_bits |= 1;
            }
        } else if (call_dispatch_timer_ticks_b != 0 && (call_mode_9465 & 0x0f) > 2 && call_mode_9465 != 0x2f &&
                   (call_mode_9465 & 0x0f) != 0x0b) {
            p = timer_cancel_by_key(8, 0x4000, 0xc000);
            if (p == 0 || *(int32_t *)(p + 7) > dl_schedule_timer_arg.sl + call_dispatch_timer_ticks_b) {
                timer_slot_start(8, 0x4000, 0x108, call_dispatch_timer_ticks_b, 0, 0);
                craft_status_bytes.f.craft_status_flags_9843 |= 8;
                ncc_cdr_pending_bits |= 2;
            }
        }
    } else {
        timer_cancel(8, 0x4000, 0xc000);
    }
    cdr_close_record_commit(0);
    call_enter_idle_reset();
}
