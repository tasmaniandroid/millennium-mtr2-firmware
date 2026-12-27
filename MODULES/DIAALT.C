/* DIAALT.C -- Alternate dial, dial restart, digit display start/loop.
 * 6 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CALL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

#define W5_U8(a)   (*(volatile uint8_t *)(a))

#include "ALMLOG.H"
#include "ALTDLFIN.H"
#include "AUXDEV.H"
#include "AUXSTAGE.H"
#include "CALCDRPF.H"
#include "CALDIAL.H"
#include "CDRSUM.H"
#include "DIAALT.H"
#include "DIGBPACK.H"
#include "DIGBUF.H"
#include "ERRCTR.H"
#include "KIPC.H"
#include "LINCTL.H"
#include "SWPCTL.H"
#include "SWPSTATE.H"
#include "UISLOT.H"

#include <STRING.H>

/* ---- functions this module calls ---- */
extern uint8_t cdr_pending_bank_busy(uint8_t bank);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void periph_txq_put_byte_flag10(uint8_t b);
extern void periph_txq_put_char(uint8_t c);

/* ---- functions defined in this module ---- */
uint8_t call_alt_dial(int key);
void call_dial_restart_reset(void);
void alt_dial_end_clr_task_flags(void);
uint8_t call_digits_display_start(void);
uint8_t call_digits_display_loop(uint8_t *digits);
void alt_dial_begin_arm_timer(void);

uint8_t call_alt_dial(int key)
{
    uint8_t n = 0;

    if (call_state == 7 && (dial_valid_flag_9476 == 0 || dial_valid_flag_9476 == 1))
        return 0;

    switch (dial_valid_flag_9476) {
    case 0:
        return 0;

    case 1:                                             /* start: announce, then arm the wait timer */
        periph_txq_put_char(0x2d);
        call_dial_restart_reset();
        aux_dev_number_to_card_buf();
        if (ui_dial_flag0_test() && aux_dev_dial_ticks) {
            if (call_flags_a & 4)
                task_set_flags(TASK_CALL_STATE, 1, call_task9_timeout_d);
            else
                task_set_flags(TASK_CALL_STATE, 1, aux_dev_dial_ticks);
        } else if (call_dial_confirm_check())
            task_set_flags(TASK_CALL_STATE, 1, call_alt_dial_ticks_a);
        else if (call_flags_a & 4)
            task_set_flags(TASK_CALL_STATE, 1, call_task9_timeout_d);
        else if (dial_class_flags_942c & 8)
            task_set_flags(TASK_CALL_STATE, 1, call_alt_dial_ticks_b);
        else
            task_set_flags(TASK_CALL_STATE, 1, call_alt_dial_ticks_a);
        dial_valid_flag_9476 = 3;
        break;

    case 2:
        break;

    case 3:                                             /* waiting for digits (c00b bit1) */
        if ((event_grp23.w & 0x8080) != 0 || (event_grp0.b.ctl_events & 1) != 0) {
            alt_dial_end_clr_task_flags();
            aux_dev_number_to_card_buf();
            if (ui_dial_flag0_test() && aux_dev_dial_ticks)
                task_set_flags(TASK_CALL_STATE, 2, 2);
            else if (dial_pack_state_9582 == 2 && !call_dial_confirm_check() && (dial_class_flags_942c & 0x10))
                task_set_flags(TASK_CALL_STATE, 2, call_task9_timeout_c);
            else
                task_set_flags(TASK_CALL_STATE, 2, call_task9_timeout_b);
        }
        if (!(event_grp0.b.ctl_events & 2))
            break;
        if (cdr_num_done_enter_state_b() != 0)
            break;
        /* dial_valid_flag_9476 == 9 here is impossible in state 3 (dead test) but the ROM keeps it */
        if (dial_valid_flag_9476 == 9 && (ui_dial_flags & 0x2000) && dial_pack_state_9582 == 0)
            break;

        if (call_flags_a & 4) {
            memset(call_msg_digit_buf.digits, 0, 0x19);
            while (dial_class_entry_copy[n] != 0)
                n++;
            if (n < 0x19)
                memcpy(call_msg_digit_buf.digits, dial_class_entry_copy, n);
            else
                memcpy(call_msg_digit_buf.digits, dial_class_entry_copy, 0x19);
            call_digits_display_loop(call_msg_digit_buf.digits);
            dial_valid_flag_9476 = 5;
            call_state = 0x0b;
        } else if (call_digits_display_start() != 0) {
            call_enter_alt_dial_digits();
        } else {
            alt_dial_begin_arm_timer();
            dial_valid_flag_9476 = 6;
        }
        break;

    case 5:                                             /* digit collect (call_flags_a bit2 mode) */
        if (call_flags_a & 4) {
            if ((event_grp23.w & 0x80) || (event_grp0.b.ctl_events & 2)) {
                alt_dial_end_clr_task_flags();
                if (call_digits_display_start() != 0) {
                    call_enter_alt_dial_digits();
                } else {
                    alt_dial_begin_arm_timer();
                    dial_valid_flag_9476 = 6;
                }
            }
            if (event_grp0.b.ctl_events & 4) {
                call_dial_restart_reset();
                if (ui_dial_flag0_test() && aux_dev_dial_ticks)
                    task_set_flags(TASK_CALL_STATE, 2, aux_dev_dial_ticks);
                else
                    task_set_flags(TASK_CALL_STATE, 2, call_task9_default_timeout);
            }
        }
        break;

    case 4:
        break;

    case 6:                                             /* outpulse wait */
        if (event_grp23.w & 1) {
            task_signal(TASK_UI_CALL_SCREEN, 1);
            alt_dial_finish_to_state_64();
        } else {
            if (event_grp23.w & 0x4000) {
                if (call_digits_display_start() != 0) {
                    call_enter_alt_dial_digits();
                } else {
                    swipe_rx_set_enable();
                    swipe_reset_restart_dma();
                }
            }
            if (event_grp0.b.ctl_events & 1)
                alt_dial_finish_to_state_64();
        }
        break;

    case 7:                                             /* hang-up: c00c bit2 */
        if (event_grp0.b.line_call_status_flags & 4) {
            task_clear_byte6(TASK_CALL_STATE, 4);
            speech_prompt_state_reset();
            task_signal(TASK_RELAY_SEQ_A, 1);
            task_signal(TASK_UI_CALL_SCREEN, 0x400);
            dial_valid_flag_9476 = 0;
            call_tone(3);
        }
        break;

    case 8:                                             /* repeat dial: timer then the stored digits */
        if (event_grp0.b.ctl_events & 4) {
            call_dial_restart_reset();
            task_set_flags(TASK_CALL_STATE, 2, (uint16_t)((uint16_t)alt_digit_timer_ticks * 10u));
        }
        if ((event_grp23.w & 0x80) || (event_grp0.b.ctl_events & 2)) {
            alt_dial_end_clr_task_flags();
            digit_quad_copy_by_mode(alt_digit_buf, call_alt_digit_src);
            call_alt_digit_flag = 0;
            call_digits_display_loop(alt_digit_buf);
            dial_valid_flag_9476 = 9;
            if (ui_dial_flag0_test())
                call_dial_stage_flags |= 8;
        }
        break;

    case 9:
        if (event_grp0.b.ctl_events & 4)
            alt_dial_finish_to_state_64();
        break;

    default:
        error_report(0x853);
        task_signal(TASK_CALL_STATE, 0x800);
        break;
    }
    return 1;
}

void call_dial_restart_reset(void)
{
    p40_set_bit0_clear_bit2();
    line_poll_p41_2c_latch = 0;
    call_dial_restart_flag = 1;
    if (!ui_dial_flag0_test()) {
        periph_txq_put_char(0x2b);
        periph_txq_put_char(0x28);
    }
}

/* alt_dial_end_clr_task_flags: a alt routine between call routines -- the ROM places it here (link order kept) */

void alt_dial_end_clr_task_flags(void)
{
    call_dial_restart_flag = 0;
    p40_clear_bit0_clear_bit2();
    task_clear_flags(TASK_CALL_STATE, 1);
    task_clear_flags(TASK_CALL_STATE, 2);
}

uint8_t call_digits_display_start(void)
{
    uint8_t r = 0;

    if (call_dial_confirm_check() && call_state != 0x64)
        r = 0;
    else if (call_cond_line_flg_bit3_clr() || cdr_number_ready_flag_check()) {
        if (!(W5_U8(RA_call_flags_a) & 8) || W5_U8(RA_call_mode_sel_code) != 0xff || W5_U8(RA_call_type_gate_flag) ||
            (W5_U8((RA_call_class_a + 2)) & 0x0f) != 8) {
            digit_buf_pack_if_ready();
            r = call_digits_display_loop(call_card_digits_out);
            W5_U8(RA_call_flags_9466) |= 0x10;
        }
    }
    return r;
}

uint8_t call_digits_display_loop(uint8_t *digits)
{
    uint8_t n = 0;

    if (ui_dial_flag0_test()) {
        task_signal(TASK_CALL_STATE_EVENT, 0x10);
        n = 1;
    } else {
        periph_txq_put_char(0x2d);
        periph_txq_put_char(0x2a);
        periph_txq_put_char(0x27);
        periph_txq_put_char(0x3e);
        while (*digits) {
            periph_txq_put_byte_flag10(*digits++);
            n++;
        }
        task_set_flags(TASK_CALL_STATE, 3, n * 16);
    }
    return n;
}

void alt_dial_begin_arm_timer(void)
{
    swipe_rx_set_enable();
    swipe_reset_restart_dma();
    call_dial_end_codes_post();
    if (call_dial_confirm_check())
        task_set_flags(TASK_CALL_STATE, 1, 1);
    else {
        task_signal(TASK_UI_CALL_SCREEN, 0x5000);
        task_set_flags(TASK_CALL_STATE, 1, ui_call_screen_task_flags_c);
    }
}
