/* AUXDEV.C -- Auxiliary device state/option flags, ready/bit tests and input sampling.
 * Window 39, logical 5000-664C; 44 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void digit_quad_copy_by_mode(uint8_t *d, uint8_t *s);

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
#include "PERIPH.H"
#include "UI.H"
#include "CALL.H"



#include "CPUZ180.H"                 /* di()/ei()/outp() _asm intrinsics */
#include "AUXDEV.H"
#include "CALACT.H"
#include "CALCLTBL.H"
#include "CALPOST.H"
#include "CALREC.H"
#include "CALRTINI.H"
#include "CALSTATE.H"
#include "CALTYPE.H"
#include "DIANUM.H"
#include "DIGBPACK.H"
#include "EVTMORE.H"
#include "FARWRB24.H"
#include "KSCHED.H"
#include "LRCSTATE.H"
#include "PERLINK.H"
#include "PERTXQ.H"
#include "RATMSG.H"
#include "SWPTRK2.H"
#include "TMRSLOT.H"
#include "UIDISP.H"
#include "UISTATE.H"
#include "VFDDRV.H"
/* prototypes from DIAVALID.H, DIGBUF.H, HEAPTONE.H, KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_block(uint16_t);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_evt_clear_locked(uint8_t task);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_or_byte6(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */


/* ---- functions this module calls ---- */

extern void call_tone_state_b_set_flag(uint8_t *p);
extern void cur_tcb_clear_all_flags6(uint16_t task);
extern uint8_t dialstr_input_event_decode(uint16_t a, uint8_t *p);
extern void dialstr_stack_top_check(uint16_t a, uint8_t *p);
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void * memset();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void periph_txq_put_char_alt2(uint8_t code);
extern uint8_t periph_txq_put_char(uint8_t ch);
extern uint8_t * strcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint16_t  strlen();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint8_t * strncat();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void task_clear_byte6(uint16_t a, uint16_t b);
extern void task_clear_flags4_locked(uint16_t task, uint16_t bits);
extern void task_clear_flags_lo4(uint16_t task, uint16_t bits);
extern void task_evt_clear_locked_alt(uint16_t t);
extern void task_flags_mask_sig_wrap(uint8_t a);
extern void task_or_byte6_alt(uint16_t a, uint16_t b);
extern void task_set_flags(uint16_t a, uint16_t b, uint16_t c);
extern void task_set_flags_cur(uint16_t a, uint16_t b);
extern void task_signal_alt(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
void aux_dev_state_init(void);
uint8_t ui_dial_flag0_test(void);
uint8_t aux_dev_bit1_test(void);
uint8_t aux_dev_bit2_test(void);
uint8_t aux_dev_ready_test(void);
uint8_t aux_dev_gate_not_mode1_sub9(void);
void aux_dev_sample_input_bit2(void);
uint8_t hw_latch43_test_bit6_w39b(void);
void aux_dev_latch43_reset(void);
void aux_dev_reset_list(void);
uint8_t aux_dev_mode_not3_test(void);
void hw_latch43_set_bit6_w39b(void);
void call_timer_start_task_26(void);
void aux_dev_shutdown_clear_bufs(void);
void call_aux_rdy_far_b24_codes(void);
void call_aux_display_update(void);
void call_display_msg_48(void);
void call_display_msg_4b_dcond(void);
void call_display_msg_4b_variant(void);
void opt0_latched_set_if_on(void);
void opt_flag_set_bit7_cond(void);
void call_task26_tmr_or_cleanup(void);
uint8_t call_task26_byte6_cleanup(void);
uint8_t call_enter_state3_943f_bit1(void);
void aux_dev_buffers_reinit(void);
void aux_dev_capture_rearm(void);
void aux_dev_nums_to_dial_buf(void);
void aux_dev_number_to_card_buf(void);
void aux_dev_num_card_bufs_cls(void);
void aux_dev_num_append_dial_rec(void);
void dial_buf_format_and_stage_rec(void);
uint8_t cdr_num_done_enter_state_b(void);
uint8_t cdr_number_ready_flag_check(void);
void hw_latch43_set_bit4(void);
void hw_latch43_clear_bit4(void);
void call_star_a_key_message(uint8_t key);
void aux_dev_number_snapshot(void);
uint8_t call_aux_count(void);
uint16_t call_state_event_handler_large(void);
uint8_t aux_dev_hw_status_pack(void);
void hw_latch43_set_bits_6_7(void);
void hw_latch43_clear7_set6(void);
void hw_latch43_clear6_set7(void);
void card_num_post_dial_digits(void);

void aux_dev_state_init(void)
{
    call_event_hold_flag = 0;
    call_dial_stage_flags = 0;
    ui_dial_flags = 0;
    call_aux_stage = 1;
    aux_dev_capture_active_flag = 0;
    dtmf_poll_a_pending = 0;
    aux_dev_latch43_reset();
    task_evt_clear_locked(0x26);
    cur_tcb_clear_all_flags6(0x26);
    task_clear_flags_lo4(0x26, 0x0f);
    task_block(0x26);
    hw_latch43_clear_bit4();
}

/* ui_dial_flag0_test: a ui routine between aux routines -- the ROM places it here (link order kept) */

uint8_t ui_dial_flag0_test(void)
{
    return (ui_dial_flags & 0x0001) ? 1 : 0;
}

uint8_t aux_dev_bit1_test(void) { if (ui_dial_flags & 2) return 1; return 0; }

uint8_t aux_dev_bit2_test(void) { if (ui_dial_flags & 4) return 1; return 0; }

uint8_t aux_dev_ready_test(void) { if (ui_dial_flag0_test() && aux_dev_bit1_test() && aux_dev_bit2_test()) return 1; return 0; }

uint8_t aux_dev_gate_not_mode1_sub9(void)
{
    uint8_t r = 1;
    if (call_phase == 1 && line_sub == 9 && (call_flags_9540 & 4))
        r = 0;
    return r;
}

void aux_dev_sample_input_bit2(void)
{
    uint8_t v;
    if (call_event_hold_flag == 0) {
        v = inp(0x40);
        if (v & 0x80)
            ui_dial_flags |= 4;
        else
            ui_dial_flags &= 0xfffb;
    }
}

/* hw_latch43_test_bit6_w39b: a hw routine between aux routines -- the ROM places it here (link order kept) */

uint8_t hw_latch43_test_bit6_w39b(void)
{
    return (ctrl43_out_shadow & 0x40) ? 1 : 0;
}

void aux_dev_latch43_reset(void)
{
    di();
    outp(0x43, ctrl43_out_shadow &= (uint8_t)~0x40);
    outp(0x43, ctrl43_out_shadow &= (uint8_t)~0x80);
    ei();
    aux_dev_capture_active_flag = 0;
    dtmf_poll_a_pending = 0;
    ui_dial_flags &= 0xfffd;
}

void aux_dev_reset_list(void)
{
    periph_phase_request_push(7);
    if (aux_dev_mode_not3_test() == 0) {
        periph_phase_request_push(4);
        ui_event_handler(4, 0);
    } else {
        call_aux_stage = 1;
        hw_latch43_set_bit6_w39b();
        if (periph_txq_option_flags & 2)
            periph_txq_put_char(0x27);
        task_or_byte6_alt(0x26, 1);
        call_display_toggle_flag = 0;
    }
    memset(call_key_buf, 0, 0x1f);
    *(volatile uint16_t *)&call_key_buf_wr_ptr = 0x90fb;
    *(volatile uint16_t *)&call_event_phase = 0;
    call_event_hold_flag = 0;
}

uint8_t aux_dev_mode_not3_test(void)
{
    uint8_t r = 1;
    if (call_phase == 3)
        r = 0;
    return r;
}

void hw_latch43_set_bit6_w39b(void)
{
    di();
    outp(0x43, ctrl43_out_shadow |= 0x40);
    ei();
    ui_dial_flags |= 2;
    task_flags_mask_sig_wrap(0x26);
}

void call_timer_start_task_26(void)
{
    if (call_phase == 0x10 && !(ui_prompt_mode_flags & 0x30)) {
        task_set_flags(0x26, 1, 0x32);
    } else if (call_task26_timer_units != 0) {
        task_set_flags(0x26, 1, (int)*(volatile uint8_t *)0xaaba * 0x64);
    } else {
        task_set_flags(0x26, 1, 0x5dc);
    }
}

/* aux_dev_shutdown_clear_bufs: a aux routine between call routines -- the ROM places it here (link order kept) */

void aux_dev_shutdown_clear_bufs(void)
{
    if (ui_dial_flag0_test() == 0)
        return;
    hw_latch43_clear_bit4();
    task_clear_flags4_locked(0x1e, 8);
    task_evt_clear_locked(0x26);
    task_clear_flags_lo4(0x26, 0x0f);
    aux_dev_latch43_reset();
    if (call_state < 0x0d)
        call_mode_9465 = (uint8_t)((call_mode_9465 & 0xf0) | 0x02);
    memset(aux_dev_dtmf_buf_d, 0, 1);
    memset(aux_dev_dtmf_buf_c, 0, 1);
    memset(aux_dev_dtmf_buf_b, 0, 1);
    memset(aux_dev_dtmf_buf_a, 0, 1);
    memset(call_alt_digit_src, 0, 1);
    ui_dial_flags = 0;
}

void call_aux_rdy_far_b24_codes(void)
{
    if (aux_dev_ready_test()) {
        switch (craft_session_active) {
        case 0:
            periph_txq_put_char(0x2a); periph_txq_put_char(0x29); periph_txq_put_char(0x27);
            break;
        case 1:
            periph_txq_put_char(0x2b); periph_txq_put_char(0x28); periph_txq_put_char(0x27);
            break;
        }
    }
    aux_dev_ready_test();
}

void call_aux_display_update(void)
{
    if (((int16_t)call_aux_stage) == 1) {
        call_display_msg_48();
        return;
    }
    if (((int16_t)call_aux_stage) != 5)
        return;
    if (aux_dev_bit1_test() == 0)
        return;
    switch (call_phase) {
    case 1:
    case 2:
    case 3:
        call_display_msg_4b_dcond();
        break;
    case 0x10:
        if ((ui_prompt_mode_flags & 0x30) || ui_prompt_mode_flags == 0) {
            call_display_msg_4b_dcond();
        } else {
            if ((ui_dial_flags & 0x20) && lrc_latch_b_exceeds_limit() == 0)
                return;
            call_display_msg_4b_variant();
        }
        break;
    }
}

void call_display_msg_48(void) { ui_state_set_ex(0x48, 0); }

void call_display_msg_4b_dcond(void)
{
    switch (craft_session_active) {
    case 0:
        if (call_msg_digit_buf.call_display_msg_4b_shown_flag) {
            if (rate_msg_active_flag)
                return;
        }
        ui_state_set_ex(0x4b, 0);
        if (call_msg_digit_buf.rate_msg_mode_state) {
            display_text_line_from_tbl(0, 0x16);
            rate_msg_start(0);
        }
        call_msg_digit_buf.call_display_msg_4b_shown_flag = 1;
        break;
    case 1:
        if (rate_msg_active_flag)
            rate_msg_stop();
        if (!aux_dev_bit2_test())
            ui_state_set_ex(0x49, 0);
        else
            ui_state_set_ex(0x4a, 0);
        break;
    }
}

void call_display_msg_4b_variant(void)
{
    switch (craft_session_active) {
    case 0:
        if (call_msg_digit_buf.call_display_msg_4b_shown_flag) {
            if (rate_msg_active_flag)
                return;
        }
        display_text_line_from_tbl(1, 0x4b);
        if (call_msg_digit_buf.rate_msg_mode_state)
            rate_msg_start(0);
        call_msg_digit_buf.call_display_msg_4b_shown_flag = 1;
        break;
    case 1:
        if (rate_msg_active_flag)
            rate_msg_stop();
        if (!aux_dev_bit2_test())
            display_text_line_from_tbl(1, 0x49);
        else
            display_text_line_from_tbl(1, 0x4a);
        break;
    }
}

void opt0_latched_set_if_on(void)
{
    if (ui_dial_flag0_test())
        opt0_latched_flag = 1;      /* b49e */
}

void opt_flag_set_bit7_cond(void)
{
    if (ui_dial_flag0_test())
        cdr_accum_state_flags |= 0x80;
}

void call_task26_tmr_or_cleanup(void)
{
    if (ui_dial_flag0_test() && aux_dev_gate_not_mode1_sub9() && aux_dev_bit2_test())
        call_timer_start_task_26();
    else
        call_task26_byte6_cleanup();
}

uint8_t call_task26_byte6_cleanup(void)
{
    uint8_t r = 0;
    if (ui_dial_flag0_test() && (!aux_dev_gate_not_mode1_sub9() || !aux_dev_bit2_test())) {
        call_route_hdr.call_state_9445 = 0x0b;
        call_mode_9465 = 0x0b;
        ui_event_handler(4, 0);
        r = 1;
    } else {
        task_or_byte6(0x26, 4);
    }
    return r;
}

uint8_t call_enter_state3_943f_bit1(void)
{
    uint8_t r = 1;
    if (call_class_a.w4 & 2) {
        call_route_hdr.call_state_9445 = 0x0b;
        call_mode_9465 = 0x0b;
        task_signal(0x10, 0x10);
        ui_event_handler(0x11, 0);
        call_state = 3;
        r = 0;
    }
    return r;
}

void aux_dev_buffers_reinit(void)
{
    aux_dev_capture_threshold_b = aux_dev_threshold_b_cfg;
    aux_dev_capture_threshold_a = aux_dev_threshold_a_cfg;
    aux_dev_capture_armed_flag = 1;
    aux_dev_capture_phase = 0;
    aux_dev_capture_tick_count = 0;
    memset(aux_dev_dtmf_buf_d, 0, 1);
    memset(aux_dev_dtmf_buf_c, 0, 1);
    memset(aux_dev_dtmf_buf_b, 0, 1);
    memset(aux_dev_dtmf_buf_a, 0, 1);
    ui_dial_flags |= 0x1000;
    *(volatile uint16_t *)&aux_dev_dtmf_wr_ptr_c = 0x91ba;
    aux_dev_91a0.w = 0x91a2;
    *(volatile uint16_t *)&aux_dev_dtmf_wr_ptr_b = 0x918a;
    *(volatile uint16_t *)&aux_dev_dtmf_wr_ptr_a = 0x9172;
    aux_dev_state_flags = 0;
    aux_dev_digit_count = 0;
    /* chain-assign shares one ld hl,64; R7 stores right-to-left, so 9169 (rightmost) stores first == ROM */
    aux_dev_number_len_c = aux_dev_number_len_b = aux_dev_number_len_a = 0x64;
    aux_dev_capture_active_flag = 1;
}

void aux_dev_capture_rearm(void)
{
    if (aux_dev_bit1_test() == 0)
        return;
    if (ui_dial_flags & 0x2000) {
        if (strlen(aux_dev_dtmf_buf_b) != 0)
            return;
        if (aux_dev_capture_threshold_a == 0)
            return;
    }
    aux_dev_state_flags &= (uint16_t)~0x0002;
    aux_dev_capture_armed_flag = 1;
    aux_dev_capture_phase = 0;
    aux_dev_capture_tick_count = 0;
    memset(dial_digit_save_buf, 0, 1);
    aux_dev_91a0.w = 0x94f6;
    aux_dev_digit_count = 0;
    dtmf_poll_a_pending = 1;
}

void aux_dev_nums_to_dial_buf(void)
{
    int16_t n = 0;
    uint16_t len = 0;
    uint8_t i;

    if (aux_dev_bit1_test() && !(ui_dial_flags & 0x0800) && !call_coin_route_pending) {
        ui_dial_flags |= 0x0800;
        if (dial_pack_state_9582 == 0) {
            if (!lrec_cur_id_if_source_is_1())
                swipe_bufs_init();
        }
        aux_dev_number_to_card_buf();
        aux_dev_num_card_bufs_cls();
        if (dial_pack_state_9582 == 0) {
            if (!lrec_cur_id_if_source_is_1())
                card_num_post_dial_digits();
        }
        if (!(ui_dial_flags & 0x2000) && (ui_dial_flags & 0x0200) && dial_pack_state_9582 == 0 && !lrec_cur_id_if_source_is_1()) {
            if (strlen(aux_dev_dtmf_buf_c)) {
                n = aux_dev_number_len_c * 20 / 2000;
                len = strlen(dial_class_entry_buf);
                for (i = 0; i <= n; i++)
                    dial_class_entry_buf[i + len] = 0x0d;
                strncat(dial_class_entry_buf, aux_dev_dtmf_buf_c, 0x16);
            }
            if (strlen(aux_dev_dtmf_buf_b)) {
                n = aux_dev_number_len_b * 20 / 2000;
                len = strlen(dial_class_entry_buf);
                for (i = 0; i <= n; i++)
                    dial_class_entry_buf[i + len] = 0x0d;
                strncat(dial_class_entry_buf, aux_dev_dtmf_buf_b, 0x16);
            }
            if (strlen(aux_dev_dtmf_buf_a)) {
                n = aux_dev_number_len_a * 20 / 2000;
                len = strlen(dial_class_entry_buf);
                for (i = 0; i <= n; i++)
                    dial_class_entry_buf[i + len] = 0x0d;
                strncat(dial_class_entry_buf, aux_dev_dtmf_buf_a, 0x16);
            }
        }
    }
}

void aux_dev_number_to_card_buf(void)
{
    if (aux_dev_bit1_test() == 0)
        return;
    if ((call_class_a.type & 0x0f) != 8)
        return;
    if (dial_pack_state_9582 != 0)
        return;
    if (lrec_cur_id_if_source_is_1() != 0)
        return;
    if (strlen(aux_dev_dtmf_buf_c) != 0) {
        memset(call_card_digits_out, 0, 1);
        strncat(call_card_digits_out, aux_dev_dtmf_buf_c, 0x16);
        ui_dial_flags |= 0x2000;
        if (strlen(aux_dev_dtmf_buf_b) == 4) {
            memset(call_alt_digit_src, 0, 1);
            strncat(call_alt_digit_src, aux_dev_dtmf_buf_b, 0x16);
            alt_digit_mode_flag = 1;
            alt_digit_timer_ticks = (uint8_t)(aux_dev_number_len_b / 5);
        }
    }
}

void aux_dev_num_card_bufs_cls(void)
{
    if (aux_dev_bit1_test() == 0)
        return;
    if (!(call_class_a.flags & 0x80))
        return;
    if (dial_pack_state_9582 != 0)
        return;
    if (lrec_cur_id_if_source_is_1() != 0)
        return;
    if (strlen(aux_dev_dtmf_buf_c) == 0)
        return;
    call_mode_sel_code = rec33_table.rows[coin_class_idx][0];
    call_class_table_lookup(call_mode_sel_code);
    ui_dial_flags |= 0x2000;
    if (rec33_table.rows[call_mode_arg_942b][0x1c] & 0x40) {
        memset(call_card_digits_out, 0, 1);
        strncat(call_card_digits_out, aux_dev_dtmf_buf_c, 0x16);
        if (strlen(aux_dev_dtmf_buf_b) == 4) {
            memset(call_alt_digit_src, 0, 1);
            strncat(call_alt_digit_src, aux_dev_dtmf_buf_b, 0x16);
            alt_digit_mode_flag = 1;
            alt_digit_timer_ticks = (uint8_t)(aux_dev_number_len_b / 5);
        } else if (strlen(aux_dev_dtmf_buf_b) != 0) {
            memset(dial_digit_save_buf, 0, 0x34);
            strncat(dial_digit_save_buf, aux_dev_dtmf_buf_b, 0x16);
        }
        if (strlen(aux_dev_dtmf_buf_a) != 0) {
            memset(dial_digit_save_buf, 0, 0x34);
            strncat(dial_digit_save_buf, aux_dev_dtmf_buf_a, 0x16);
        }
    } else {
        memset(dial_digit_save_buf, 0, 0x34);
        strncat(dial_digit_save_buf, aux_dev_dtmf_buf_c, 0x16);
        if (strlen(aux_dev_dtmf_buf_b) != 0) {
            memset(call_card_digits_out, 0, 1);
            strncat(call_card_digits_out, aux_dev_dtmf_buf_b, 0x16);
        }
        if (strlen(aux_dev_dtmf_buf_a) == 4) {
            memset(call_alt_digit_src, 0, 1);
            strncat(call_alt_digit_src, aux_dev_dtmf_buf_a, 0x16);
            alt_digit_mode_flag = 1;
            alt_digit_timer_ticks = (uint8_t)(aux_dev_number_len_a / 5);
        }
    }
}

void aux_dev_num_append_dial_rec(void)
{
    if (!aux_dev_bit1_test())
        return;
    if (!(ui_dial_flags & 0x2000))
        return;
    if ((rec33_table.rows[call_mode_arg_942b][0x1c] & 0x40) && strlen(aux_dev_dtmf_buf_a)) {
        call_route_buffers_init();
        strncat(dial_digit_buf, aux_dev_dtmf_buf_a, 0x16);
        dial_buf_format_and_stage_rec();
    } else if ((rec33_table.rows[call_mode_arg_942b][0x1c] & 0x40) && strlen(aux_dev_dtmf_buf_b)) {
        call_route_buffers_init();
        strncat(dial_digit_buf, aux_dev_dtmf_buf_b, 0x16);
        dial_buf_format_and_stage_rec();
    } else if (!(rec33_table.rows[call_mode_arg_942b][0x1c] & 0x40) && strlen(aux_dev_dtmf_buf_c)) {
        call_route_buffers_init();
        strncat(dial_digit_buf, aux_dev_dtmf_buf_c, 0x16);
        dial_buf_format_and_stage_rec();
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
    if (aux_dev_bit1_test() && (ui_dial_flags & 0x2000) && dial_pack_state_9582 == 0
        && !(call_flags_a & 4)) {   /* keep-cast: call_flags_a, volatile read optimizes differently as non-volatile here -> drops bank_39 */
        task_signal_alt(0x26, 0x10);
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
    if ((ui_dial_flags & 0x2000) && aux_dev_bit1_test() && (call_flags_a & 4)) return 1;   /* keep-cast: call_flags_a volatile, see above */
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
    if (!aux_dev_bit2_test())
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

uint16_t call_state_event_handler_large(void)
{
    uint8_t v;

    aux_dev_sample_input_bit2();
    if (event_grp23.w & 0x02) {
        vfd_clear_screen();
        context_push(0x10, 1, 0);
        call_msg_digit_buf.call_route_step_idx = 1;
        v = dialstr_input_event_decode(0x230, aux_dev_dtmf_wr_ptr_c);
        if (v == 3 || v == 4) {
            if (dial_pack_state_9582 == 2 && dial_class_enable_flag && (call_class_a.type == 5 || !(dial_class_flags_942c & 0x20))) {
                call_route_buffers_init();
                call_msg_digit_buf.call_route_step_idx = 3;
                dialstr_stack_top_check(0x210, aux_dev_dtmf_wr_ptr_c);
            } else {
                strcpy(aux_dev_dtmf_wr_ptr_c, dial_digit_buf);
                call_release();
            }
        } else if (v == 0xff) {
            event_need_more();
        } else {
            call_route_buffers_init();
            call_msg_digit_buf.call_route_step_idx = 3;
            dialstr_stack_top_check(0x210, aux_dev_dtmf_wr_ptr_c);
        }
    }
    if (event_grp23.w & 0x04) {
        aux_dev_capture_armed_flag = 0;
        hw_latch43_clear_bit4();
        if (!(ui_dial_flags & 0x0400)) {
            ui_dial_flags |= 0x0400;
            call_release();
        }
    }
    if (event_grp0.b.ctl_events & 1) {
        call_aux_stage = 5;
        call_aux_display_update();
        task_clear_flags(0x26, 1);
        task_clear_flags(0x26, 2);
        call_acct_poll_count = 0;
    }
    if (event_grp0.b.ctl_events & 2) {
        if (call_aux_count() && !aux_dev_bit2_test() && aux_dev_bit1_test() && ((int16_t)call_aux_stage) > 3 && ((int16_t)call_aux_stage) < 5 && craft_session_active == 1) {
            aux_dev_shutdown_clear_bufs();
            ui_event_handler(4, 0);
            call_state_post_disp();
            task_evt_clear_locked_alt(0x18);
            task_clear_flags(0x18, 1);
            task_clear_flags(0x18, 3);
            task_clear_flags(0x18, 4);
            timer_cancel(0x18, 0x20, 0xc000);
        } else
            task_set_flags_cur(2, 0x0a);
    }
    if (event_grp23.w & 0x10) {
        if (call_event_phase == 0) {
            uint8_t st;
            st = aux_dev_hw_status_pack();
            if ((st & 1) && (st & 4) && call_state == 0x0d) {
                memset(dial_digit_buf, 0, 0x1e);
                memcpy(dial_digit_buf, call_key_buf, 0x1e);
                memset(call_key_buf, 0, 0x1f);
                call_key_buf_wr_ptr = call_key_buf;
                call_tone_state_b_set_flag(dial_digit_buf);
                task_or_byte6_alt(0x26, 4);
                call_event_phase = 2;
            } else {
                call_event_hold_flag = 1;
                task_signal_alt(0x0e, 1);
                task_or_byte6_alt(0x26, 2);
                call_event_phase = 1;
            }
        }
        if (call_state == 0x0d)
            task_set_flags_cur(4, 0x96);
    }
    if (event_grp0.b.ctl_events & 8) {
        if (call_event_phase == 0) {
            if (call_key_buf_wr_ptr != call_key_buf) {
                memset(dial_digit_buf, 0, 0x1e);
                memcpy(dial_digit_buf, call_key_buf, 0x1e);
                memset(call_key_buf, 0, 0x1f);
                call_key_buf_wr_ptr = call_key_buf;
                call_tone_state_b_set_flag(dial_digit_buf);
                task_or_byte6_alt(0x26, 4);
                call_event_phase = 2;
            } else {
                call_event_hold_flag = 1;
                task_signal_alt(0x0f, 1);
                task_or_byte6_alt(0x26, 2);
                call_event_phase = 3;
            }
        } else {
            task_set_flags_cur(4, 0x0a);
            return 0;
        }
    }
    switch (call_event_phase) {
    case 0:
        break;
    case 1:
        if (event_grp0.b.line_call_status_flags & 2) {
            task_clear_byte6(0x26, 2);
            if (call_state != 0x0d) {
                uint8_t *p;
                provision_param_9879 = ledger_aaca.b.lo;
                tone_param_9878 = ledger_aaca.v1.ledger_aacb.b.lo;
                if (call_state == 0x16)
                    p = (uint8_t *)&call_msg_digit_buf;
                else if (call_dial_stage_flags & 4) {
                    if (call_flags_a & 4) {
                        if (dial_valid_flag_9476 == 5)
                            p = dial_class_entry_copy;
                        else
                            p = &call_card_digits_out[0];
                    } else
                        p = dial_digit_save_buf;
                } else if (call_dial_stage_flags & 8) {
                    digit_quad_copy_by_mode(alt_digit_buf, &call_alt_digit_src[0]);
                    call_alt_digit_flag = 0;
                    p = alt_digit_buf;
                } else
                    p = &call_card_digits_out[0];
                call_tone_state_b_set_flag(p);
            } else {
                task_set_flags(0x20, 3, 0x1e);
                memset(dial_digit_buf, 0, 0x1e);
                memcpy(dial_digit_buf, call_key_buf, 0x1e);
                memset(call_key_buf, 0, 0x1f);
                call_key_buf_wr_ptr = call_key_buf;
                call_tone_state_b_set_flag(dial_digit_buf);
            }
            task_or_byte6_alt(0x26, 4);
            call_event_phase = 2;
        }
        break;
    case 2:
        if (event_grp0.b.line_call_status_flags & 4) {
            task_clear_byte6(0x26, 4);
            if (call_key_buf_wr_ptr != call_key_buf && call_state == 0x0d) {
                memset(dial_digit_buf, 0, 0x1e);
                memcpy(dial_digit_buf, call_key_buf, 0x1e);
                memset(call_key_buf, 0, 0x1f);
                call_key_buf_wr_ptr = call_key_buf;
                call_tone_state_b_set_flag(dial_digit_buf);
                task_or_byte6_alt(0x26, 4);
                call_event_phase = 2;
            } else if (call_state != 0x0d) {
                call_event_hold_flag = 1;
                task_signal_alt(0x0f, 1);
                task_or_byte6_alt(0x26, 2);
                call_event_phase = 3;
            } else
                call_event_phase = 0;
        }
        break;
    case 3:
        if (event_grp0.b.line_call_status_flags & 2) {
            if (call_state == 0x0d)
                task_set_flags(0x20, 3, 0x1e);
            task_clear_byte6(0x26, 2);
            call_event_phase = 0;
            if (call_state != 0x0d) {
                task_set_flags(9, 3, 0x0e);
                task_set_flags(0x20, 3, 0x1e);
            }
        }
        break;
    }
    if (event_grp0.b.line_call_status_flags & 1) {
        switch (((int16_t)call_aux_stage)) {
        case 1:
            if (!aux_dev_bit2_test())
                call_aux_display_update();
            task_set_flags(0x10, 4, call_aux_task10_arg);
            call_aux_stage = 2;
            hw_latch43_set_bit4();
            periph_txq_put_char_alt2(0x2d);
            task_set_flags_cur(3, 0x0a);
            if (!aux_dev_mode_not3_test()) {
                periph_phase_request_push(4);
                ui_event_handler(4, 0);
            }
            break;
        case 2:
            if (!aux_dev_gate_not_mode1_sub9()) {
                call_aux_stage = 0;
                call_route_hdr.call_state_9445 = 0x0b;
                call_mode_9465 = 0x0b;
                ui_event_handler(4, 0);
            }
            break;
        case 3:
            ui_state_post_notify(0x0b, 0, 0x1f4);
            call_aux_stage = 4;
            break;
        case 4:
            if (call_state == 3)
                aux_dev_shutdown_clear_bufs();
            break;
        case 5:
            if (!aux_dev_bit2_test())
                call_aux_display_update();
            if (call_phase == 0x10) {
                if (aux_dev_bit1_test())
                    call_aux_display_update();
            }
            break;
        }
        if ((!aux_dev_bit2_test() || !aux_dev_bit1_test() || ((int16_t)call_aux_stage) < 5) && craft_session_active == 0) {
            aux_dev_shutdown_clear_bufs();
            call_event_dispatch_switch(0);
        }
    }
    if (event_grp0.b.line_call_status_flags & 4) {
        task_set_flags_cur(2, 0x0a);
        aux_dev_vote_samples = 0;
        aux_dev_vote_bit2_clear = 0;
    }
    if (event_grp23.w & 1) {
        if (!(ui_prompt_mode_flags & 0x30)) {
            if (aux_dev_ready_test())
                call_aux_display_update();
        }
    }
    if (event_grp23.w & 8) {
        call_dial_buf_saved_flag = 0;
        call_dial_digit_append(0x10, dial_digit_save_buf);
        task_clear_flags(9, 1);
        call_dial_digit_flag = 0;
        call_type_code_resolve_pub();
        task_set_flags(9, 3, 0x1f4);
        call_state = 0x0d;
    }
    if (event_grp0.b.ctl_events & 4) {
        if (((int16_t)call_aux_stage) == 2) {
            if (aux_dev_bit2_test()) {
                if (!aux_dev_capture_active_flag) {
                    vfd_clear_screen();
                    call_aux_stage = 4;
                    aux_dev_buffers_reinit();
                    ui_msg_request_4_a0_wrapper();
                }
            } else
                task_set_flags_cur(3, 0x0a);
        } else
            aux_dev_capture_rearm();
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
}

void card_num_post_dial_digits(void)
{
    digit_pairs_pack_nibbles(strlen(call_card_digits_out), call_card_digits_out, card_digits);
    dial_pack_flag_953f = 0;
    ui_call_screen_state = 0;
    dial_pack_flags_9586 = 1;
    call_record_setup();
}
