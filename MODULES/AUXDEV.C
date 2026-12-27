/* AUXDEV.C -- Auxiliary device number staging, dial start, option flags and latch bits, call key/event steps.
 * 24 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_aux_dev_number_to_card_buf
	.public	_aux_dev_num_card_bufs_cls
	.public	_aux_dev_save_num_route_try
	.public	_cdr_num_done_enter_state_b
	.public	_cdr_number_ready_flag_check
	.public	_hw_latch43_clear_bit4
	.public	_card_num_post_dial_digits
	.public	_call_state_event_handler_large
#endasm

#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
uint8_t aux_dev_gate_not_mode1_sub9(void);
void aux_dev_sample_input_bit2(void);
void aux_dev_buffers_reinit(void);
void call_type_code_resolve_pub(void);
uint8_t call_dial_digit_append(uint16_t flags, uint8_t *s);
extern void digit_quad_copy_by_mode();
extern void call_enter_alt_dial_digits();

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CPUZ180.H"                 /* di()/ei()/outp() _asm intrinsics */
#include "ALMLOG.H"
#include "AUXCRKEY.H"
#include "AUXDEV.H"
#include "AUXIO.H"
#include "AUXSTAGE.H"
#include "CALACT.H"
#include "CALCLTBL.H"
#include "CALENDCK.H"
#include "CALEV44.H"
#include "CALRTINI.H"
#include "CALSTATE.H"
#include "CALTONE.H"
#include "CALTYPE.H"
#include "CALWTMR.H"
#include "CDRREC.H"
#include "DIANUM.H"
#include "DIAVALID.H"
#include "DIGBPACK.H"
#include "DIGBUF.H"
#include "DIGPACK.H"
#include "EVTFLAG.H"
#include "KSCHED.H"
#include "LRCSTATE.H"
#include "PERTXQ.H"
#include "TMRSLOT.H"
#include "UIDISP.H"
#include "UTLCONV.H"
#include "VFDDRV.H"

#include <STRING.H>

/* prototypes from HEAPTONE.H, KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_clear_byte6(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_evt_bits(uint8_t task, uint16_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_flags_lo4_all(uint16_t task);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_evt_clear_locked(uint8_t task);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_or_byte6(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags_cur(uint8_t timer, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */

/* ---- functions this module calls ---- */

extern void cur_tcb_clear_all_flags6(uint16_t task);
extern void task_or_flags4_locked(uint8_t task, uint16_t bits);
extern void tone_dial_post_mode_clear(uint8_t *digits);

/* ---- functions defined in this module ---- */
void aux_dev_number_to_card_buf(void);
void aux_dev_num_card_bufs_cls(void);
void aux_dev_save_num_route_try(void);
void dial_buf_format_and_stage_rec(void);
uint8_t cdr_num_done_enter_state_b(void);
uint8_t cdr_number_ready_flag_check(void);
void hw_latch43_set_bit4(void);
void hw_latch43_clear_bit4(void);
void call_star_a_key_message(uint8_t key);
void aux_dev_number_snapshot(void);
uint8_t call_aux_count(void);
void call_aux_stage_step(void);
void aux_dev_number_dial_start(void);
uint16_t call_state_event_handler_large(uint16_t arg);
uint8_t aux_dev_hw_status_pack(void);
void hw_latch43_set_bits_6_7(void);
void hw_latch43_clear7_set6(void);
void hw_latch43_clear6_set7(void);
void card_num_post_dial_digits(void);
void aux_dev_session_stop(void);
void call_key_buf_dial_post(void);
void call_event_phase_step(void);
void call_aux_stage_reset_5(void);
void call_aux_stage_tick(void);

void aux_dev_number_to_card_buf(void)
{
    if (ui_dial_flag1_test() == 0)
        return;
    if ((call_class_a.type & 0x0f) != 8)
        return;
    if (dial_pack_state_9582 != 0)
        return;
    if (lrec_cur_id_if_source_is_1() != 0)
        return;
    aux_dev_dial_ticks = 0;
    if (strlen(aux_dev_dtmf_buf_c) == 0)
        return;
    memset(call_card_digits_out, 0, 1);
    strncat(call_card_digits_out, aux_dev_dtmf_buf_c, 0x16);
    ui_dial_flags |= 0x2000;
    if (strlen(aux_dev_dtmf_buf_b) == 4) {
        memset(call_alt_digit_src, 0, 1);
        strncat(call_alt_digit_src, aux_dev_dtmf_buf_b, 0x16);
        alt_digit_mode_flag = 1;
        alt_digit_timer_ticks = (uint8_t)(aux_dev_number_len_b / 5);
    }
    if (dial_pack_state_9582 == 0 && lrec_cur_id_if_source_is_1() == 0)
        card_num_post_dial_digits();
}

void aux_dev_num_card_bufs_cls(void)
{
    if (ui_dial_flag1_test() == 0)
        return;
    if (!(call_class_a.flags & 0x80))
        return;
    if (dial_pack_state_9582 != 0)
        return;
    if (lrec_cur_id_if_source_is_1() != 0)
        return;
    aux_dev_dial_ticks = aux_dev_save_dial_ticks = 0;
    if (strlen(aux_dev_dtmf_buf_c) == 0)
        return;
    call_mode_sel_code = rec33_table.rows[coin_class_idx][0];
    call_class_table_lookup(call_mode_sel_code);
    ui_dial_flags |= 0x2000;
    if (rec33_table.rows[call_mode_arg_942b][0x1c] & 0x40) {
        memset(call_card_digits_out, 0, 1);
        strncat(call_card_digits_out, aux_dev_dtmf_buf_c, 0x16);
        aux_dev_dial_ticks = aux_dev_number_len_c * 20 / 10;
        if (strlen(aux_dev_dtmf_buf_b) == 4) {
            memset(call_alt_digit_src, 0, 1);
            strncat(call_alt_digit_src, aux_dev_dtmf_buf_b, 0x16);
            alt_digit_mode_flag = 1;
            alt_digit_timer_ticks = (uint8_t)(aux_dev_number_len_b / 5);
        } else if (strlen(aux_dev_dtmf_buf_b) != 0) {
            memset(dial_digit_save_buf, 0, 0x34);
            strncat(dial_digit_save_buf, aux_dev_dtmf_buf_b, 0x16);
            aux_dev_save_dial_ticks = aux_dev_number_len_b * 20 / 10;
        }
        if (strlen(aux_dev_dtmf_buf_a) != 0) {
            memset(dial_digit_save_buf, 0, 0x34);
            strncat(dial_digit_save_buf, aux_dev_dtmf_buf_a, 0x16);
            aux_dev_save_dial_ticks = aux_dev_number_len_a * 20 / 10;
        }
    } else {
        memset(dial_digit_save_buf, 0, 0x34);
        strncat(dial_digit_save_buf, aux_dev_dtmf_buf_c, 0x16);
        aux_dev_save_dial_ticks = aux_dev_number_len_c * 20 / 10;
        if (strlen(aux_dev_dtmf_buf_b) != 0) {
            memset(call_card_digits_out, 0, 1);
            strncat(call_card_digits_out, aux_dev_dtmf_buf_b, 0x16);
            aux_dev_dial_ticks = aux_dev_number_len_b * 20 / 10;
        }
        if (strlen(aux_dev_dtmf_buf_a) == 4) {
            memset(call_alt_digit_src, 0, 1);
            strncat(call_alt_digit_src, aux_dev_dtmf_buf_a, 0x16);
            alt_digit_mode_flag = 1;
            alt_digit_timer_ticks = (uint8_t)(aux_dev_number_len_a / 5);
        }
    }
}

void aux_dev_save_num_route_try(void)
{
    uint8_t save[0x34];
    uint8_t dig[0x34];
    uint8_t cls[8];

    if (ui_dial_flag1_test() == 0)
        return;
    if (call_class_a.type == 0x2f)
        call_class_a.type = 0x29;
    if (strlen(dial_digit_save_buf) == 0)
        return;
    if (strlen(call_card_digits_out) == 0)
        return;
    memcpy(save, dial_digit_save_buf, 0x34);
    memcpy(dig, dial_digit_buf, 0x34);
    memcpy(cls, &call_class_a, 8);
    call_route_buffers_init();
    memcpy(dial_digit_buf, save, 0x34);
    call_dial_buf_saved_flag = 0;
    call_dial_digit_append(0x10, dial_digit_buf);
    if (call_digit_appended_flag) {
        call_dial_digit_flag = 0;
        call_type_code_resolve_pub();
        if (call_class_a.type == 0x2f) {
            memcpy(dial_digit_save_buf, save, 0x34);
            memcpy(dial_digit_buf, dig, 0x34);
            memcpy(&call_class_a, cls, 8);
            call_mode_9465 = 0x29;
        } else {
            card_num_post_dial_digits();
            memcpy(dial_digit_save_buf, dial_digit_buf, 0x34);
        }
    } else {
        memcpy(dial_digit_save_buf, save, 0x34);
        memcpy(dial_digit_buf, dig, 0x34);
        memcpy(&call_class_a, cls, 8);
        call_mode_9465 = 0x29;
    }
}

void dial_buf_format_and_stage_rec(void)
{
    call_dial_buf_saved_flag = 0;
    call_dial_digit_append(0x10, dial_digit_buf);
    call_dial_digit_flag = 0;
    call_type_code_resolve_pub();
    memcpy(dial_digit_save_buf, dial_digit_buf, 0x34);
}

uint8_t cdr_num_done_enter_state_b(void)
{
    aux_dev_number_to_card_buf();
    if (ui_dial_flag1_test() && (ui_dial_flags & 0x2000) && dial_pack_state_9582 == 0
        && !(call_flags_a & 4)) {   /* keep-cast: call_flags_a, volatile read optimizes differently as non-volatile here -> drops bank_39 */
        task_signal(TASK_CALL_STATE_EVENT, 0x10);
        call_flags_9466 |= 0x10;
        dial_valid_flag_9476 = 9;
        call_state = 0x0b;
        call_enter_alt_dial_digits();
        return 1;
    }
    return 0;
}

uint8_t cdr_number_ready_flag_check(void)
{
    if ((ui_dial_flags & 0x2000) && ui_dial_flag1_test() && (call_flags_a & 4)) return 1;   /* keep-cast: call_flags_a volatile, see above */
    return 0;
}

void hw_latch43_set_bit4(void)
{
    di();
    outp(0x43, ctrl43_out_shadow |= 0x10);   /* fuse store+OUT so SC180 keeps the value in A (no reload) */
    ei();
}

void hw_latch43_clear_bit4(void)
{
    di();
    outp(0x43, ctrl43_out_shadow &= (uint8_t)~0x10);
    ei();
}

void call_star_a_key_message(uint8_t key)
{
    switch (key) {
    case 0x2a:
        if (call_display_toggle_flag == 0) {
            ui_state_set_ex(0x2a, 5);
            call_display_toggle_flag = 1;
        }
        break;
    case 0x41:
        if (call_display_toggle_flag != 0) {
            ui_state_set_ex(0x41, 0x0f);
            call_display_toggle_flag = 0;
        }
        break;
    }
    call_aux_display_update();
}

/* aux_dev_number_snapshot: a aux routine between call routines -- the ROM places it here (link order kept) */

void aux_dev_number_snapshot(void)
{
    uint8_t n = 0;
    aux_dev_number_to_card_buf();
    if (ui_dial_flags & 0x2000) {
        memcpy(call_msg_digit_buf.dial_digit_count, aux_dev_dtmf_buf_c, 0x16);
        n = (uint8_t)strlen(call_msg_digit_buf.dial_digit_count);
        call_msg_digit_buf.dial_digit_count[n] = 0;
    }
}

uint8_t call_aux_count(void)
{
    uint8_t r = 0;
    aux_dev_vote_samples++;
    if (!ui_dial_flag2_test())
        aux_dev_vote_bit2_clear++;
    if (aux_dev_vote_samples == 1 && aux_dev_vote_bit2_clear == 0)
        r = 1;
    if (aux_dev_vote_samples > 1) {
        if (aux_dev_vote_samples == 2) {
            if (aux_dev_vote_bit2_clear != 2)
                r = 1;
        } else if (aux_dev_vote_samples == 3)
            r = 1;
    }
    if (r) {
        aux_dev_vote_samples = 0;
        aux_dev_vote_bit2_clear = 0;
    }
    return r;
}

void call_aux_stage_step(void)
{
    switch (call_aux_stage) {
    case 1:
        if (!ui_dial_flag2_test())
            call_aux_display_update();
        task_set_flags(TASK_UI_CALL_SCREEN, 4, call_aux_task10_arg);
        call_aux_stage = 2;
        hw_latch43_set_bit4();
        periph_txq_put_char(0x2d);
        task_set_flags_cur(3, 0x0a);
        break;
    case 2:
        if (!aux_dev_gate_not_mode1_sub9()) {
            call_aux_stage = 0;
            call_route_hdr.call_state_9445 = 0x0b;
            call_mode_9465 = 0x0b;
            call_phase_epilogue();
        }
        if (!ui_dial_flag2_test() && call_state == 0x11)
            call_phase_epilogue();
        break;
    case 3:
        ui_state_post_notify(0x0b, 0, 0x1f4);
        call_aux_stage = 4;
        break;
    case 4:
        if (call_state == 3) {
            call_aux_stage_ticks = 5;
            call_aux_stage = 0x0c;
        } else if (call_state == 0x11) {
            call_aux_stage_ticks = (int16_t)ui_menu_timeout_b_ticks / 100;
            call_aux_stage = 0x0c;
        }
        break;
    case 5:
        if (!ui_dial_flag2_test())
            call_aux_display_update();
        if (call_phase == 0x10 && ui_dial_flag1_test())
            call_aux_display_update();
        break;
    case 0x0c:
        if (--call_aux_stage_ticks == 0)
            call_phase_epilogue();
        break;
    }
    if ((!ui_dial_flag2_test() || (int16_t)call_aux_stage < 5) && ((int16_t)call_aux_stage < 6 || call_aux_stage == 0x0c)) {
        if (craft_session_active == 0 && ram_u8_bf29 == 0) {
            if (call_aux_stage == 4) {
                task_evt_clear_locked(TASK_CALL_TONE);
                task_clear_flags(TASK_CALL_TONE, 1);
                task_clear_flags(TASK_CALL_TONE, 3);
                task_clear_flags(TASK_CALL_TONE, 4);
                timer_cancel(TASK_CALL_TONE, 0x20, 0xc000);
            }
            call_phase_epilogue();
        } else if (!ui_dial_flag2_test() && ram_u8_bf29 == 0 && (int16_t)call_aux_stage > 3) {
            call_phase_epilogue();
            if (ram_u8_bf29 == 0)
                call_event_dispatch_body(0);
        }
    }
}

/* aux_dev_number_dial_start: a aux routine between call routines -- the ROM places it here (link order kept) */

void aux_dev_number_dial_start(void)
{
    uint8_t v;

    vfd_clear_screen();
    if (rec_b2d6_hdr.w == 0 && rec_b2d8_hdr.w == 0)
        cdr_open_record_stage();
    if (ram_u8_bf29)
        speech_prompt_reset_on_wait();
    call_route_buffers_init();
    call_mode_9465 = (uint8_t)((call_mode_9465 & 0xf0) | 0x02);
    call_route_hdr.call_state_9445 = 0x2f;
    call_state = 2;
    context_push(TASK_UI_CALL_SCREEN, 1, 0);
    call_msg_digit_buf.call_route_step_idx = 1;
    if (call_line_rec_in_use && (line_records.rows[ui_call_screen_tab_index][0x37] & 8)) {
        nibble_unpack(&line_records.rows[ui_call_screen_tab_index][3], aux_dev_dtmf_wr_ptr_c, 0x10);
        dial_digits_merge_out_ptr = msgq_buf;
    }
    v = dialstr_input_event_decode(0x230, aux_dev_dtmf_wr_ptr_c);   /* dialstr_input_event_decode */
    if (v == 3 || v == 4) {
        if (dial_pack_state_9582 == 2 && dial_class_enable_flag && (call_class_a.type == 5 || !(dial_class_flags_942c & 0x20))) {
            call_route_buffers_init();
            call_msg_digit_buf.call_route_step_idx = 3;
            dialstr_stack_top_check(0x210, (uint16_t)aux_dev_dtmf_wr_ptr_c);
        } else {
            strcpy(aux_dev_dtmf_wr_ptr_c, dial_digit_buf);
            call_release();
        }
    } else if (v == 0xff) {
        event_need_more();
    } else {
        call_route_buffers_init();
        call_msg_digit_buf.call_route_step_idx = 3;
        dialstr_stack_top_check(0x210, (uint16_t)aux_dev_dtmf_wr_ptr_c);
    }
}

/* call_state_event_handler_large: a call routine between aux routines -- the ROM places it here (link order kept) */

uint16_t call_state_event_handler_large(uint16_t arg)
{
    aux_dev_sample_input_bit2();
    if (event_grp23.w & 0x02)
        aux_dev_number_dial_start();
    if (event_grp23.w & 0x04) {
        aux_dev_capture_armed_flag = 0;
        hw_latch43_clear_bit4();
        if (!(ui_dial_flags & 0x0400)) {
            ui_dial_flags |= 0x0400;
            call_release();
        }
    }
    if (event_grp0.b.ctl_events & 1)
        call_aux_stage_reset_5();
    if (event_grp0.b.ctl_events & 2) {
        if (call_aux_count() && !ui_dial_flag2_test() && ui_dial_flag1_test() && call_aux_stage == 4) {
            call_phase_epilogue();
            if (call_state != 0x0c)
                call_event_dispatch_body(0);
            task_evt_clear_locked(TASK_CALL_TONE);
            task_clear_flags(TASK_CALL_TONE, 1);
            task_clear_flags(TASK_CALL_TONE, 3);
            task_clear_flags(TASK_CALL_TONE, 4);
            timer_cancel(TASK_CALL_TONE, 0x20, 0xc000);
        } else
            task_set_flags_cur(2, 0x0a);
    }
    if (event_grp23.w & 0x40)
        context_push(TASK_CALL_STATE, 1, 0x0c);
    call_event_phase_step();
    if (event_grp0.b.line_call_status_flags & 1)
        call_aux_stage_step();
    if (event_grp0.b.line_call_status_flags & 4) {
        task_set_flags_cur(2, 0x0a);
        aux_dev_vote_samples = 0;
        aux_dev_vote_bit2_clear = 0;
    }
    if (event_grp23.w & 1) {
        if (!(ui_prompt_mode_flags & 0x30)) {
            if (ui_dial_flag012_test())
                call_aux_display_update();
        }
    }
    if ((event_grp0.b.ctl_events & 4) && call_aux_stage == 2) {
        if (ui_dial_flag2_test()) {
            if (!aux_dev_capture_active_flag) {
                vfd_clear_screen();
                ui_state_set_ex(0x0b, 0);
                call_aux_stage = 4;
                aux_dev_buffers_reinit();
                if (ram_u8_bf29 == 1)
                    ui_msg_request_4_a0_wrapper();
            }
        } else
            task_set_flags_cur(3, 0x0a);
    }
    return 0;
}

uint8_t aux_dev_hw_status_pack(void)
{
    uint8_t r = 0;
    if (port40_out_shadow & 1) r |= 1; else r &= 0xfe;
    if (port40_out_shadow & 2) r |= 2; else r &= 0xfd;
    if (port40_out_shadow & 4) r |= 4; else r &= 0xfb;
    if ((ctrl43_out_shadow & 0x40) && !(ctrl43_out_shadow & 0x80)) {
        r |= 8; r &= 0xef;
    } else if ((ctrl43_out_shadow & 0x40) && (ctrl43_out_shadow & 0x80)) {
        r |= 8; r |= 0x10;
    } else if (!(ctrl43_out_shadow & 0x40) && !(ctrl43_out_shadow & 0x80)) {
        r &= 0xf7; r |= 0x10;
    } else if (!(ctrl43_out_shadow & 0x40) && (ctrl43_out_shadow & 0x80)) {
        r &= 0xf7; r |= 0x10;
    }
    return r;
}

void hw_latch43_set_bits_6_7(void)
{
    di();
    outp(0x43, ctrl43_out_shadow |= 0x40);
    ei();
    di();
    outp(0x43, ctrl43_out_shadow |= 0x80);
    ei();
}

void hw_latch43_clear7_set6(void)
{
    di();
    outp(0x43, ctrl43_out_shadow &= (uint8_t)~0x80);
    ei();
    di();
    outp(0x43, ctrl43_out_shadow |= 0x40);
    ei();
}

void hw_latch43_clear6_set7(void)
{
    di();
    outp(0x43, ctrl43_out_shadow &= (uint8_t)~0x40);
    ei();
    di();
    outp(0x43, ctrl43_out_shadow |= 0x80);
    ei();
    aux_dev_capture_active_flag = 0;     /* 2.12: also drop the capture state and ui_dial_flags bit1 */
    dtmf_poll_a_pending = 0;
    ui_dial_flags &= 0xfffd;
}

void card_num_post_dial_digits(void)
{
    digit_pairs_pack_nibbles(strlen(call_card_digits_out), call_card_digits_out, card_digits);
    dial_pack_flag_953f = 0;
    ui_call_screen_state = 0;
    dial_pack_flags_9586 = 1;
    call_record_setup();
}

void aux_dev_session_stop(void)
{
    hw_latch43_clear_bit4();
    task_evt_clear_locked(TASK_CALL_STATE_EVENT);
    task_clear_flags_lo4_all(TASK_CALL_STATE_EVENT);
    cur_tcb_clear_all_flags6(TASK_CALL_STATE_EVENT);
    aux_dev_latch43_reset();
    ui_dial_flags = 0;
}

void call_key_buf_dial_post(void)
{
    memset(dial_digit_buf, 0, 0x1e);
    memcpy(dial_digit_buf, call_key_buf, 0x1e);
    memset(call_key_buf, 0, 0x1f);
    call_key_buf_wr_ptr = call_key_buf;
    tone_dial_post_mode_clear(dial_digit_buf);
    task_or_byte6(TASK_CALL_STATE_EVENT, 4);
}

void call_event_phase_step(void)
{
    uint8_t *p;

    switch (call_event_phase) {
    case 0:
        if (event_grp0.b.ctl_events & 8)
            call_event_hold_flag = 0;
        if (event_grp23.w & 0x10) {
            call_event_hold_flag = 1;
            task_clear_flags(TASK_CALL_STATE_EVENT, 4);
            task_signal(TASK_RELAY_SEQ_B, 1);
            task_or_byte6(TASK_CALL_STATE_EVENT, 2);
            call_event_phase = 1;
        }
        break;
    case 1:
        if (event_grp0.b.line_call_status_flags & 2) {
            task_clear_byte6(TASK_CALL_STATE_EVENT, 2);
            task_set_flags_cur(4, 0x1e);
            if (call_state != 0x64) {
                provision_param_9879 = ledger_aaca.b.lo;
                tone_param_9878 = ledger_aaca.v1.ledger_aacb.b.lo;
                if (call_state == 0x16)
                    p = call_msg_digit_buf.digits;
                else if (call_dial_stage_flags & 4) {
                    if (call_flags_a & 4) {
                        if (dial_valid_flag_9476 == 5)
                            p = dial_class_entry_copy;
                        else {
                            p = call_card_digits_out;
                            call_dial_stage_flags &= ~4;
                        }
                    } else {
                        p = dial_digit_save_buf;
                        call_dial_stage_flags &= ~4;
                    }
                } else if (call_route_auto_entry() || call_0d_enable_check())
                    p = call_msg_digit_buf.digits;
                else if (call_dial_stage_flags & 8) {
                    digit_quad_copy_by_mode(alt_digit_buf, call_alt_digit_src);
                    call_alt_digit_flag = 0;
                    p = alt_digit_buf;
                } else
                    p = call_card_digits_out;
                tone_dial_post_mode_clear(p);
            } else
                call_key_buf_dial_post();
            task_or_flags4_locked(TASK_CALL_STATE_EVENT, 0x10);
            task_or_byte6(TASK_CALL_STATE_EVENT, 4);
            call_event_phase = 2;
        }
        break;
    case 2:
        if (event_grp0.b.ctl_events & 8)
            call_event_hold_flag = 0;
        if (event_grp0.b.line_call_status_flags & 4) {
            task_clear_evt_bits(TASK_CALL_STATE_EVENT, 0x10);
            if (call_state != 0x64) {
                call_event_hold_flag = 1;
                task_signal(TASK_RELAY_SEQ_C, 1);
                task_clear_byte6(TASK_CALL_STATE_EVENT, 4);
                task_or_byte6(TASK_CALL_STATE_EVENT, 2);
                call_event_phase = 3;
            } else {
                task_clear_byte6(TASK_CALL_STATE_EVENT, 4);
                if (call_event_hold_flag)
                    call_event_phase = 4;
                else {
                    call_event_phase = 5;
                    task_set_flags_cur(4, 0x96);
                }
            }
        }
        break;
    case 4:
        if (event_grp0.b.ctl_events & 8) {
            call_event_hold_flag = 0;
            call_event_phase = 5;
            task_set_flags_cur(4, 0x78);
        }
        if (event_grp23.w & 0x10) {
            call_key_buf_dial_post();
            task_or_flags4_locked(TASK_CALL_STATE_EVENT, 0x10);
            call_event_phase = 2;
        }
        break;
    case 5:
        if (event_grp23.w & 0x10) {
            call_key_buf_dial_post();
            task_or_flags4_locked(TASK_CALL_STATE_EVENT, 0x10);
            call_event_phase = 2;
        } else if (event_grp0.b.ctl_events & 8) {
            call_event_hold_flag = 1;
            task_signal(TASK_RELAY_SEQ_C, 1);
            task_or_byte6(TASK_CALL_STATE_EVENT, 2);
            task_or_flags4_locked(TASK_CALL_STATE_EVENT, 0x10);
            call_event_phase = 3;
        }
        break;
    case 3:
        if (event_grp0.b.line_call_status_flags & 2) {
            task_clear_evt_bits(TASK_CALL_STATE_EVENT, 0x10);
            task_set_flags_cur(4, 0x1e);
            call_event_hold_flag = 1;
            task_clear_byte6(TASK_CALL_STATE_EVENT, 2);
            call_event_phase = 0;
            if (call_state != 0x64)
                task_set_flags(TASK_CALL_STATE, 3, 0x10);
        }
        break;
    }
}

void call_aux_stage_reset_5(void)
{
    call_aux_stage = 5;
    call_aux_display_update();
    task_clear_flags(TASK_CALL_STATE_EVENT, 1);
    task_clear_flags(TASK_CALL_STATE_EVENT, 2);
    task_or_byte6(TASK_CALL_STATE_EVENT, 1);
    call_acct_poll_count = 0;
}

void call_aux_stage_tick(void)
{
    if (dla_handoff_flags & 1)
        return;
    if (!(periph_txq_option_flags & 1))
        return;
    if (ui_cardslot_flags.b.lo & 8)
        return;
    if (ram_u8_9804 != 0 && ram_u8_9804 != 0x30 && ram_u8_9804 != 0x80)
        return;
    aux_dev_sample_input_bit2();
    if (call_aux_stage == 6 && (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)) {
        if (!ui_dial_flag2_test())
            return;
        craft_session_active = 1;
        ram_u8_bf29 = 0;
        ui_dial_flags = 0x100;
        call_reset_to_idle_core(1);
        if (!(dla_handoff_flags & 2)) {
            aux_dev_reset_list(1);
            return;
        }
        ui_dial_flags = 0;
        craft_session_active = ram_u8_bf29;
        call_aux_stage_abort(1);
        return;
    }
    if (dla_handoff_flags & 2)
        return;
    switch (call_aux_stage) {
    case 7:
        call_aux_stage_ticks = 600;
        call_aux_stage_flags |= 1;
        cur_tcb_clear_all_flags6(TASK_CALL_STATE_EVENT);
        call_aux_stage = 8;
        break;
    case 8:
        if (--call_aux_stage_ticks == 0) {
            if (ui_dial_flag2_test()) {
                event_flag_update(0x20e, 1, 0);
                aux_dev_session_stop();
                call_aux_stage_ticks = 3600;
                call_aux_stage = 10;
            } else {
                call_aux_stage_flags &= ~1;
                call_aux_stage = 6;
            }
        } else if (!ui_dial_flag2_test()) {
            call_aux_stage_flags &= ~1;
            call_aux_stage = 6;
        }
        break;
    case 10:
        if (--call_aux_stage_ticks == 0) {
            call_aux_stage_ticks = 0;
            call_aux_stage = 11;
            hw_latch43_set_bit6_w39b();
        }
        break;
    case 11:
        if (!ui_dial_flag2_test()) {
            call_aux_stage_ticks++;
            if (call_aux_stage_ticks == 2) {
                call_aux_stage_flags &= ~1;
                event_flag_update(0x20e, 0, 0);
                call_aux_stage_ticks = 0;
                call_aux_stage_abort(1);
                if (periph_txq_option_flags & 1)
                    call_aux_stage = 6;
            }
        } else {
            call_aux_stage_ticks = 3600;
            call_aux_stage = 10;
            aux_dev_latch43_reset();
        }
        break;
    }
}
