/* AUXCRKEY.C -- Task-26 timer cleanup, auxiliary buffers re-init and craft key hold.
 * 6 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "DIALTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "AUXCRKEY.H"
#include "AUXIO.H"
#include "AUXSTAGE.H"
#include "CALSTATE.H"
#include "KIPC.H"
#include "UISTATE.H"

#include <STRING.H>

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void call_task26_tmr_or_cleanup(void);
uint8_t call_enter_state3_943f_bit1(void);
void aux_dev_buffers_reinit(void);
void craft_key_state_clear(void);
uint8_t craft_key_hold_check(uint8_t key);
uint8_t aux_dev_gate_not_mode1_sub9(void);

void call_task26_tmr_or_cleanup(void)
{
    if (ui_dial_flag0_test() && aux_dev_gate_not_mode1_sub9() && ui_dial_flag2_test())
        call_timer_start_task_26();
    else
        call_task26_byte6_cleanup();
}

uint8_t call_enter_state3_943f_bit1(void)
{
    uint8_t r = 1;
    if (call_class_a.w4 & 2) {
        call_route_hdr.call_state_9445 = 0x0b;
        call_mode_9465 = 0x0b;
        task_signal(TASK_UI_CALL_SCREEN, 0x10);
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
    *(volatile uint16_t *)&aux_dev_dtmf_wr_ptr_c = RA_aux_dev_dtmf_buf_d;
    aux_dev_91a0.w = RA_aux_dev_dtmf_buf_c;
    *(volatile uint16_t *)&aux_dev_dtmf_wr_ptr_b = RA_aux_dev_dtmf_buf_b;
    *(volatile uint16_t *)&aux_dev_dtmf_wr_ptr_a = RA_aux_dev_dtmf_buf_a;
    aux_dev_state_flags = 0;
    aux_dev_digit_count = 0;
    aux_dev_dial_class = 0;              /* 2.12: reset the dialled-number classifier */
    aux_dev_dial_expect_len = 0;
    /* chain-assign shares one ld hl,ffff; R7 stores right-to-left, so the rightmost stores first == ROM.
     * 2.12: the length words start at 0xffff (2.11: 0x64) */
    aux_dev_number_len_c = aux_dev_number_len_b = aux_dev_number_len_a = 0xffff;
    aux_dev_capture_active_flag = 1;
}

void craft_key_state_clear(void)
{
    ram_u8_9804 = 0;
    task_clear_flags(TASK_CALL_STATE_EVENT, 3);
    ram_u8_bf2a = 0;
}

uint8_t craft_key_hold_check(uint8_t key)
{
    if ((periph_txq_option_flags & 1) && (ncc_dla_state_flags.w & 0x2000) && !(ui_cardslot_flags.w & 8)
        && ((ram_u8_9804 == 0 && !(dla_handoff_flags & 1)) || ram_u8_9804 == 0x50)) {
        if (key == 0x0c && ram_u8_bf2a <= 2) {
            ram_u8_bf2a++;
            if (ram_u8_bf2a == 1)
                task_set_flags(TASK_CALL_STATE_EVENT, 3, 0x1f4);
            if (ram_u8_bf2a == 2) {
                craft_key_state_clear();
                ram_u8_bf29 = 0;
                craft_session_active = 1;
                call_reset_to_idle();
                task_signal(TASK_CALL_STATE_EVENT, 0x40);
            } else if (ram_u8_bf2a > 2)
                ram_u8_bf2a = 0;
            return 1;
        }
        ram_u8_bf2a = 0;
        return 0;
    }
    return 0;
}

uint8_t aux_dev_gate_not_mode1_sub9(void)
{
    uint8_t r = 1;
    if (call_phase == 1 && line_sub == 9 && (call_flags_9540 & 4))
        r = 0;
    return r;
}
