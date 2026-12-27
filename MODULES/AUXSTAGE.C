/* AUXSTAGE.C -- Auxiliary call stage transitions and abort, ui-dial flag tests, craft mode tests, call display messages 48/4b, option flags.
 * 19 C function(s).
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

#include "CPUZ180.H"                 /* di()/ei()/outp() _asm intrinsics */
#include "AUXCRKEY.H"
#include "AUXDEV.H"
#include "AUXIO.H"
#include "AUXSTAGE.H"
#include "HEAPTONE.H"
#include "KTIME.H"
#include "PERTXQ.H"
#include "RATMSG.H"
#include "UIDISP.H"
#include "UISLOT.H"
#include "UISTATE.H"

#include <STRING.H>

/* prototypes from KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_clear_byte6(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_evt_bits(uint8_t task, uint16_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_flags4_locked(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_flags_lo4_all(uint16_t task);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_evt_clear_locked(uint8_t task);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_or_byte6(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */

/* ---- functions this module calls ---- */
extern void cur_tcb_clear_all_flags6(uint16_t task);
extern void task_clear_flags_lo4(uint16_t task, uint16_t bits);
extern void task_flags_mask_sig_wrap(uint8_t a);

/* ---- functions defined in this module ---- */
void call_aux_stage_10_to_11(void);
void aux_dev_state_init(void);
void call_aux_stage_abort(uint8_t force);
uint8_t ui_dial_flag0_test(void);
uint8_t ui_dial_flag1_test(void);
uint8_t ui_dial_flag2_test(void);
uint8_t ui_dial_flag012_test(void);
void aux_dev_reset_list(uint8_t craft);
uint8_t call_aux_stage7_idle_test(void);
uint8_t craft_idle_or_state_ok(void);
uint8_t craft_mode_state3_test(void);
uint8_t craft_mode_state_c_test(void);
void aux_dev_shutdown_clear_bufs(void);
void call_display_msg_48(void);
void call_display_msg_4b_dcond(void);
void call_display_msg_4b_variant(void);
void opt0_latched_set_if_on(void);
void opt_flag_set_bit7_cond(void);
uint8_t call_task26_byte6_cleanup(void);

void call_aux_stage_10_to_11(void)
{
    if (call_aux_stage == 10 && !craft_session_active) {
        call_aux_stage_ticks = 1;
        call_aux_stage = 11;
        hw_latch43_set_bit6_w39b();
    }
}

/* aux_dev_state_init: a aux routine between call routines -- the ROM places it here (link order kept) */

void aux_dev_state_init(void)
{
    call_event_hold_flag = 0;
    call_dial_stage_flags = 0;
    ui_dial_flags = 0;
    if ((int16_t)call_aux_stage < 7 && !(call_aux_stage_flags & 1))
        call_aux_stage = 1;
    aux_dev_capture_active_flag = 0;
    dtmf_poll_a_pending = 0;
    if (ram_u8_bf29 == 1) {
        aux_dev_latch43_reset();
        hw_latch43_clear_bit4();
    }
    task_evt_clear_locked(TASK_CALL_STATE_EVENT);
    cur_tcb_clear_all_flags6(TASK_CALL_STATE_EVENT);
    task_clear_flags_lo4(TASK_CALL_STATE_EVENT, 0x0f);
}

void call_aux_stage_abort(uint8_t force)
{
    if (periph_txq_option_flags & 1) {
        if (force) {
            call_aux_stage_flags = 0;
            call_aux_stage = 0;
        }
        if ((int16_t)call_aux_stage <= 9) {
            memset(call_key_buf, 0, 0x1f);
            call_key_buf_wr_ptr = call_key_buf;
            call_event_phase = 0;
            call_event_hold_flag = 0;
            call_dial_stage_flags = 0;
            ui_dial_flags = 0;
            if ((int16_t)call_aux_stage < 7 && !(call_aux_stage_flags & 1))
                call_aux_stage = 6;
            aux_dev_capture_active_flag = 0;
            dtmf_poll_a_pending = 0;
            call_display_toggle_flag = 0;
            irq_disable();
            port41_out_shadow &= 0xbf;
            out0(0x41, port41_out_shadow);
            outp(0x43, ctrl43_out_shadow |= 0x40);
            outp(0x43, ctrl43_out_shadow &= 0x7f);
            crit_exit_keep_ix();
            task_clear_flags_lo4_all(TASK_CALL_STATE_EVENT);
            task_evt_clear_locked(TASK_CALL_STATE_EVENT);
            hw_latch43_clear_bit4();
        }
    } else
        aux_dev_session_stop();
}

uint8_t ui_dial_flag0_test(void)
{
    return (ui_dial_flags & 0x0001) ? 1 : 0;
}

uint8_t ui_dial_flag1_test(void) { if (ui_dial_flags & 2) return 1; return 0; }

uint8_t ui_dial_flag2_test(void) { if (ui_dial_flags & 4) return 1; return 0; }

uint8_t ui_dial_flag012_test(void) { if (ui_dial_flag0_test() && ui_dial_flag1_test() && ui_dial_flag2_test()) return 1; return 0; }

void aux_dev_reset_list(uint8_t craft)
{
    if (call_aux_stage_flags & 1) {
        call_aux_stage_flags |= 2;
        ui_state_set(0xae);
        ui_secondary_slot_set(0xaf, 4, 0);
    } else {
        call_aux_stage_flags &= ~1;
        call_aux_stage = 1;
        call_acct_poll_count = 0;
        if (craft)
            ui_dial_flags = 0x101;
        else
            ui_dial_flags = 1;
        task_clear_flags(TASK_CALL_STATE_EVENT, 3);
        hw_latch43_set_bit6_w39b();
        if (periph_txq_option_flags & 2)
            periph_txq_put_char(0x27);
        task_or_byte6(TASK_CALL_STATE_EVENT, 1);
        task_flags_mask_sig_wrap(TASK_CALL_STATE_EVENT);
        task_evt_clear_locked(TASK_CALL_STATE_EVENT);
        call_display_toggle_clear();
        memset(call_key_buf, 0, 0x1f);
        call_key_buf_wr_ptr = call_key_buf;
        call_event_phase = 0;
        call_event_hold_flag = 0;
    }
}

uint8_t call_aux_stage7_idle_test(void) { if (call_aux_stage == 7 && !craft_session_active) return 1; return 0; }

uint8_t craft_idle_or_state_ok(void)
{
    if (!craft_session_active || call_state == 1 || call_state == 3 || call_state == 0x0c || call_state == 4)
        return 1;
    return 0;
}

uint8_t craft_mode_state3_test(void) { if (ram_u8_bf29 == 1 && call_state == 3) return 1; return 0; }

uint8_t craft_mode_state_c_test(void) { if (ram_u8_bf29 == 1 && call_state == 0x0c) return 1; return 0; }

void aux_dev_shutdown_clear_bufs(void)
{
    hw_latch43_clear_bit4();
    aux_dev_latch43_reset();
    task_clear_flags4_locked(TASK_UI_CALL_INPUT, 8);
    task_evt_clear_locked(TASK_CALL_STATE_EVENT);
    task_clear_flags_lo4(TASK_CALL_STATE_EVENT, 0x0f);
    task_clear_evt_bits(TASK_CALL_STATE_EVENT, 0x10);
    call_event_hold_flag = 0;
    call_event_phase = 0;
    tone_seq_stop();
    task_clear_byte6(TASK_CALL_STATE_EVENT, 4);
    speech_prompt_state_reset();
    periph_txq_put_char(0x2a);
    periph_txq_put_char(0x29);
    periph_txq_put_char(0x27);
    periph_txq_put_char(0x29);
    periph_txq_put_char(0x2b);
    if (craft_idle_or_state_ok() && !craft_mode_state3_test() && !craft_mode_state_c_test())
        dla_handoff_flags &= 0xfa;
    else
        dla_handoff_flags &= 0xfb;
    if (call_state < 0x64)
        call_mode_9465 = (uint8_t)((call_mode_9465 & 0xf0) | 0x02);
    memset(aux_dev_dtmf_buf_d, 0, 1);
    memset(aux_dev_dtmf_buf_c, 0, 1);
    memset(aux_dev_dtmf_buf_b, 0, 1);
    memset(aux_dev_dtmf_buf_a, 0, 1);
    call_aux_stage = 7;
    craft_session_active = ram_u8_bf29;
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
        if (!ui_dial_flag2_test())
            ui_state_set_ex(0x49, 0);
        else if (ram_u8_bf29 == 0) {
            craft_session_active = 0;
            call_aux_rdy_far_b24_codes();
            ui_state_set_ex(0x4b, 0);
        } else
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
        if (!ui_dial_flag2_test())
            display_text_line_from_tbl(1, 0x49);
        else if (ram_u8_bf29 == 0) {
            craft_session_active = 0;
            call_aux_rdy_far_b24_codes();
            display_text_line_from_tbl(1, 0x4b);
        } else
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

uint8_t call_task26_byte6_cleanup(void)
{
    uint8_t r = 0;
    if (ui_dial_flag0_test() && (!aux_dev_gate_not_mode1_sub9() || !ui_dial_flag2_test())) {
        call_route_hdr.call_state_9445 = 0x0b;
        call_mode_9465 = 0x0b;
        ui_event_handler(4, 0);
        r = 1;
    } else {
        task_or_byte6(TASK_CALL_STATE_EVENT, 4);
    }
    return r;
}
