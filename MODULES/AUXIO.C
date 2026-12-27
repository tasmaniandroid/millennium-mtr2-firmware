/* AUXIO.C -- Auxiliary device I/O: latch-43 bits, input sample, mode gates; digits to dial buffer; display toggle/update; task-26 timer start.
 * 11 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CPUZ180.H"                 /* di()/ei()/outp() _asm intrinsics */
#include "AUXDEV.H"
#include "AUXIO.H"
#include "AUXSTAGE.H"
#include "KIPC.H"
#include "KTIME.H"
#include "LRCSTATE.H"
#include "PERTXQ.H"
#include "SWPTRK2.H"
#include "UISTATE.H"

#include <STRING.H>

/* ---- functions this module calls ---- */
extern void periph_phase_request_push(uint16_t code);

/* ---- functions defined in this module ---- */
void aux_dev_nums_to_dial_buf(void);
void call_display_toggle_clear(void);
void call_timer_start_task_26(void);
void call_aux_display_update(void);
void hw_latch43_set_bit6_w39b(void);
void aux_dev_latch43_reset(void);
uint8_t hw_latch43_test_bit6_w39b(void);
void aux_dev_sample_input_bit2(void);
void call_aux_rdy_far_b24_codes(void);
uint8_t aux_dev_mode_not3_test(void);
uint8_t aux_dev_mode_gate_or_fail(void);

void aux_dev_nums_to_dial_buf(void)
{
    int16_t n = 0;
    uint16_t len = 0;
    uint8_t i;

    if (ui_dial_flag1_test() && !(ui_dial_flags & 0x0800) && !call_coin_route_pending) {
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

void call_display_toggle_clear(void) { call_display_toggle_flag = 0; }

void call_timer_start_task_26(void)
{
    if (call_phase == 0x10 && !(ui_prompt_mode_flags & 0x30)) {
        task_set_flags(TASK_CALL_STATE_EVENT, 1, 0x32);
    } else if (ram_u8_bf29 == 0 && craft_session_active == 1) {
        task_set_flags(TASK_CALL_STATE_EVENT, 1, 0x32);     /* 2.12: craft session */
    } else if (call_task26_timer_units != 0) {
        task_set_flags(TASK_CALL_STATE_EVENT, 1, (int)call_task26_timer_units * 0x64);
    } else {
        task_set_flags(TASK_CALL_STATE_EVENT, 1, 0x5dc);
    }
}

void call_aux_display_update(void)
{
    if (((int16_t)call_aux_stage) == 1) {
        call_display_msg_48();
        return;
    }
    if (((int16_t)call_aux_stage) != 5)
        return;
    if (ui_dial_flag1_test() == 0)
        return;
    switch (call_phase) {
    case 1:
    case 2:
        call_display_msg_4b_dcond();
        break;
    case 3:             /* 2.12: phase 3 takes the phase-0x10 path */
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

void hw_latch43_set_bit6_w39b(void)
{
    di();
    outp(0x43, ctrl43_out_shadow |= 0x40);
    ei();
    ui_dial_flags |= 2;
}

/* aux_dev_latch43_reset: a aux routine between hw routines -- the ROM places it here (link order kept) */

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

/* hw_latch43_test_bit6_w39b: a hw routine between aux routines -- the ROM places it here (link order kept) */

uint8_t hw_latch43_test_bit6_w39b(void)
{
    return (ctrl43_out_shadow & 0x40) ? 1 : 0;
}

void aux_dev_sample_input_bit2(void)
{
    uint8_t v;
    if (call_event_hold_flag == 0) {
        irq_disable();
        v = inp(0x40);
        if (v & 0x80)
            ui_dial_flags |= 4;
        else
            ui_dial_flags &= 0xfffb;
        crit_exit_keep_ix();
    }
}

/* call_aux_rdy_far_b24_codes: a call routine between aux routines -- the ROM places it here (link order kept) */

void call_aux_rdy_far_b24_codes(void)
{
    if (ui_dial_flag012_test()) {
        switch (craft_session_active) {
        case 0:
            periph_txq_put_char(0x2a); periph_txq_put_char(0x29); periph_txq_put_char(0x27);
            break;
        case 1:
            periph_txq_put_char(0x2b); periph_txq_put_char(0x28); periph_txq_put_char(0x27);
            break;
        }
    }
    ui_dial_flag012_test();
}

uint8_t aux_dev_mode_not3_test(void)
{
    uint8_t r;
    r = 1;
    return r;
}

uint8_t aux_dev_mode_gate_or_fail(void)
{
    if (!aux_dev_mode_not3_test()) {
        periph_phase_request_push(4);
        ui_event_handler(4, 0);
        return 0;
    }
    return 1;
}
