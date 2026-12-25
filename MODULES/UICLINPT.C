/* UICLINPT.C -- UI call-screen input/event handlers and prompt timeout stages.
 * Window 15, logical 5000-5E87; 5 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern uint8_t aux_dev_ready_test();
extern uint32_t cardslot_time_ref_get();
extern void ui_slot_ctl();
extern void ui_secondary_slot_set();
extern void ui_state_post_notify();
extern void ui_slot_ctl_post_0x11_alt();
extern void ui_slot_ctl_post_0x11_alt2();
extern void ui_msg_request();
extern void ui_state_set_ex();
extern void ui_task_start_reset_alt();
extern void ui_task_start_reset();
extern uint8_t tariff_rate_lookup();
extern void  ui_slot_fill_template();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint8_t ui_dial_flag0_test(void);
extern void coin_acct_update_if_enabled();
extern uint8_t lrec_cur_id_if_source_is_1();
extern uint8_t lrec_get();
extern uint8_t swipe_buffer_empty_check();
extern void cardslot_enter_waitcard();
extern uint8_t latch_both_below_limits();
extern void call_status_show_40_7();
extern void call_status_show_3_0d();
extern void call_status_show_2_a2_3_0d();

#include "TIMERREQ.H"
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
#include "DT6.H"
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "NCC.H"
#include "UI.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "CALSHOW.H"
#include "LRCSTATE.H"
#include "RATADJ.H"
#include "RATMSG.H"
#include "SWPSTATE.H"
#include "TMRSLOT.H"
#include "UICLINPT.H"
#include "UITASK.H"
/* prototypes from AUXDEV.H, HWBOOT.H, KIPC.H, PERTXQ.H, RATTARIF.H, UIDISP.H, UIEVT.H, UISLOT.H, UISTATE.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void periph_task14_clear_notify(void);
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void ui_show_msg_1b_or_32_by_thr(void);









/* ---- functions this module calls ---- */

extern void cur_tcb_clear_flags6();
extern void  error_report();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint8_t  get_install_mode();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void periph_task14_clear_notify_alt();
extern void task_clear_evt_bits();
extern void task_clear_flags();
extern void task_or_byte6();
extern void task_set_flags();
extern void task_signal_alt();
extern void ui_call_charge_disp_update(uint8_t);
extern void ui_event_handler(uint8_t, uint8_t);
extern void ui_idle_status_refresh(uint8_t);
extern void ui_state_set();

/* ---- functions defined in this module ---- */
int ui_call_screen_input_hdlr(int unused);
uint8_t ui_timer_expire_show_msg_26(void);
int ui_call_screen_event_hdlr(int unused);
void ui_prompt_timeout_stage_a(void);
void ui_prompt_timeout_stage_b(void);

int ui_call_screen_input_hdlr(int unused)
{
    uint16_t v;

    if (event_grp23.w & 0x0001) {
        switch (swipe_rx_status_code) {
        case 0x0b:
            if (call_phase != 0x10) {
                cardslot_enter_waitcard();
                break;
            } else {
                periph_task14_clear_notify();
                task_clear_flags(0x19, 2);
                call_status_show_3_0d();
                if (!ui_dial_flag0_test())
                    ui_msg_request(2, 0xa2);
                ui_slot_ctl_post_0x11_alt2(0x14);
                ui_input_sub_a = 0;
                ui_input_count = 0;
                cardslot_waitcard_timer = 0x0b;
            }
            break;
        case 0x0a:
            if (call_phase != 0x10) {
                cardslot_enter_waitcard();
                break;
            } else {
                cardslot_waitcard_timer = 0x0b;
                if (tariff_rate_lookup(&v))
                    call_credit_snapshot.l = v;
                else
                    call_credit_snapshot.l = cardslot_time_ref_get();
                call_status_show_40_7();
                ui_slot_ctl_post_0x11_alt2(2);
            }
            break;
        }
    }
    if (event_grp23.w & 0x2000) {
        if (cardslot_waitcard_timer != 0x0c) {
            error_report(0x850);
            task_signal_alt(9, 0x800);
        }
    }
    if (event_grp23.w & 0x0002) {
        task_set_flags(0x1e, 3, ui_task_flag_arg);
        ui_tasks_19_1e_or_byte6_40();
        if (!lrec_cur_id_if_source_is_1())
            cardslot_waitcard_timer = 0x0a;
        else
            cardslot_waitcard_timer = 0x0b;
    }
    if (event_grp0.b.line_call_status_flags & 0x40)
        ui_event_handler(0x10, 0);
    if (event_grp0.b.ctl_events & 4)
        task_clear_evt_bits(0x1e, 0x0e08);
    if (event_grp23.w & 0x1000)
        task_clear_evt_bits(0x1e, 8);
    if (event_grp23.w & 0x0008)
        cardslot_waitcard_timer = 0x0c;
    if (event_grp23.w & 0x8000) {
        rate_msg_stop();
        ui_event_handler(4, 0);
        return 0;
    }
    if (event_grp23.w & 0x0004) {
        switch (call_card_charge_substate) {
        case 1:
            periph_task14_clear_notify();
            task_clear_flags(0x19, 2);
            task_clear_flags(0x10, 4);
            if (lrec_get() == 2) {
                call_status_show_2_a2_3_0d();
                if (!ui_dial_flag0_test())
                    ui_msg_request(2, 0xa2);
            } else {
                call_status_show_3_0d();
                if (!ui_dial_flag0_test())
                    ui_msg_request(2, 0xa2);
                ui_slot_ctl_post_0x11_alt2(0x14);
            }
            ui_event_handler(1, 0);
            ui_input_sub_a = 0;
            ui_input_count = 0;
            break;
        case 2:
            call_credit_snapshot.l = cardslot_time_ref_get();
            ui_state_set(0x3f);
            ui_secondary_slot_set(0x42, 4, 0x11);
            if (!ui_dial_flag0_test())
                ui_msg_request(2, 0xa2);
            ui_slot_ctl_post_0x11_alt2(0x14);
            cardslot_waitcard_timer = 0x0a;
            ui_event_handler(0x11, 0);
            break;
        }
    } else {
        switch (cardslot_waitcard_timer) {
        case 0:
            break;
        case 0x0a:
            if ((event_grp0.b.line_call_status_flags & 0x40) && ui_screen_id != 9) {
                switch (swipe_rx_status_code) {
                case 0:
                    break;
                case 1:
                    periph_task14_clear_notify();
                    task_set_flags(0x1e, 2, ui_input_timeout_ticks);
                    ui_input_mode = 1;
                    break;
                case 2:
                    periph_task14_clear_notify();
                    if (swipe_buffer_empty_check()) {
                        ui_task_start_reset();
                        task_set_flags(0x1e, 2, ui_task_flags_arg);
                        ui_input_mode = 2;
                    } else {
                        ui_state_set(0x0a);
                        task_set_flags(0x1e, 2, ui_task_flags_arg);
                        ui_input_mode = 2;
                    }
                    break;
                case 3:
                    periph_task14_clear_notify();
                    if (!ui_dial_flag0_test())
                        ui_msg_request(2, 0xa2);
                    task_clear_flags(0x1e, 2);
                    if (++ui_input_count < 1) {
                        ui_slot_ctl_post_0x11_alt2(0x68);
                        ui_input_mode = 3;
                    } else {
                        ui_input_count = 0;
                        ui_state_set(9);
                        ui_slot_ctl_post_0x11_alt2(0x19);
                        ui_input_mode = 6;
                    }
                    break;
                case 9:
                    periph_task14_clear_notify();
                    ui_task_start_reset();
                    task_set_flags(0x19, 2, ui_task_flags_arg);
                    ui_input_mode = 2;
                    break;
                case 4:
                    periph_task14_clear_notify();
                    task_clear_flags(0x1e, 2);
                    if (!ui_dial_flag0_test())
                        ui_msg_request(2, 0xa2);
                    ui_state_set(7);
                    ui_slot_ctl_post_0x11_alt2(0x14);
                    ui_input_mode = 4;
                    ui_input_sub_a = 0;
                    ui_input_count = 0;
                    break;
                case 5:
                case 6:
                case 7:
                case 8:
                    break;
                case 11:
                    periph_task14_clear_notify();
                    task_clear_flags(0x19, 2);
                    call_status_show_3_0d();
                    if (!ui_dial_flag0_test())
                        ui_msg_request(2, 0xa2);
                    ui_slot_ctl_post_0x11_alt2(0x14);
                    ui_input_sub_a = 0;
                    ui_input_count = 0;
                    cardslot_waitcard_timer = 0x0b;
                    break;
                case 10:
                    cardslot_waitcard_timer = 0x0b;
                    task_clear_flags(0x1e, 2);
                    event_grp0.b.ctl_events &= 0xfd;
                    if (!(call_flags_a & 0x10)) {
                        if (tariff_rate_lookup(&v))
                            call_credit_snapshot.l = v;
                        else
                            call_credit_snapshot.l = cardslot_time_ref_get();
                        call_status_show_40_7();
                        ui_slot_ctl_post_0x11_alt2(2);
                    } else {
                        if (!(ui_prompt_mode_flags & 0x1000) && (ui_prompt_mode_flags & 4) && (ui_prompt_mode_flags & 2)) {
                            ui_state_set(0x0b);
                            ui_secondary_slot_set(0x0b, 4, 0);
                            ui_slot_ctl(0x0c, 1, 0x0a);
                        }
                    }
                    ui_input_mode = 2;
                    break;
                default:
                    error_report(0x50);
                    error_report(0x2030);
                    break;
                }
            } else {
                if (event_grp23.w & 0x0400) {
                    if (swipe_rx_status_code != 0 && swipe_rx_status_code != 1) {
                        ui_input_mode = 2;
                        if (!lrec_cur_id_if_source_is_1())
                            event_grp0.b.ctl_events |= 2;
                    } else {
                        task_clear_flags(0x1e, 2);
                        ui_state_set(0x3c);
                        ui_slot_ctl_post_0x11_alt2(5);
                        ui_secondary_slot_set(0x3a, 4, 0);
                    }
                    ui_event_handler(0x11, 0);
                } else if (event_grp23.w & 0x0200) {
                    ui_event_handler(2, 0);
                    task_clear_flags(0x1e, 2);
                    ui_state_set(0x3e);
                    ui_secondary_slot_set(0x3e, 4, 0);
                    ui_slot_ctl(0x0c, 1, 0x0a);
                }
            }
            if (event_grp23.w & 0x0800) {
                if (!ui_dial_flag0_test())
                    ui_msg_request(2, 0xa2);
                ui_state_set(0x1b);
                ui_task_19_1e_reset();
                ui_event_handler(0x11, 0);
                ui_screen_id = 2;
            }
            if (ui_screen_id != 9) {
                switch (ui_input_mode) {
                case 1:
                    if (event_grp0.b.ctl_events & 2) {
                        if (!ui_dial_flag0_test())
                            ui_msg_request(2, 0xa2);
                        ui_state_set(0x3c);
                        ui_slot_ctl_post_0x11_alt2(0x12);
                    }
                    break;
                case 2:
                    if (event_grp0.b.ctl_events & 2) {
                        ui_state_set_ex(3, 0x0d);
                        if (!ui_dial_flag0_test())
                            ui_msg_request(0x19, 1);
                    }
                    break;
                }
            }
            break;
        case 0x0b:
            if ((call_mode_9465 & 0x0f) == 0x0b)
                break;
            if (event_grp0.b.line_call_status_flags & 0x40) {
                if (ui_screen_id != 9) {
                switch (swipe_rx_status_code) {
                case 0:
                case 1:
                    periph_task14_clear_notify();
                    cardslot_waitcard_timer = 0x0a;
                    task_set_flags(0x1e, 2, ui_input_timeout_ticks);
                    ui_input_mode = 1;
                    break;
                }
                }
            } else {
                if (event_grp23.w & 0x0200) {
                    if (ui_call_screen_state != 1) {
                        ui_event_handler(2, 0);
                        ui_state_set(0x0b);
                        ui_secondary_slot_set(0x0b, 4, 0);
                        ui_slot_ctl(0x0c, 1, 0x0a);
                    }
                }
            }
            if (event_grp23.w & 0x0800) {
                if (!ui_dial_flag0_test())
                    ui_msg_request(2, 0xa2);
                ui_state_set(0x1b);
                ui_task_19_1e_reset();
                ui_event_handler(0x11, 0);
                ui_screen_id = 2;
            }
            break;
        case 0x0c:
            if (event_grp23.w & 0x0080)
                ui_prompt_timeout_stage_a();
            if (event_grp23.w & 0x0010) {
                ui_dial_flags |= 0x20;
                rate_msg_stop();
                if (latch_both_below_limits())
                    ui_call_charge_disp_update(0x41);
                else
                    ui_call_charge_disp_update(0x2a);
                if ((prompt_option_flags_aacd & 2) && !aux_dev_ready_test() && !ui_dial_flag0_test())
                    ui_msg_request(2, 0xa2);
                task_or_byte6(0x13, 1);
            }
            if (event_grp23.w & 0x0020) {
                ui_dial_flags |= 0x20;
                if (latch_both_below_limits())
                    ui_call_charge_disp_update(0x41);
                else
                    ui_call_charge_disp_update(0x2a);
                if (!ui_dial_flag0_test())
                    ui_msg_request(2, 0xa2);
                task_or_byte6(0x13, 1);
            }
            break;
        }
    }
    return 0;
}

uint8_t ui_timer_expire_show_msg_26(void)
{
    if (call_tariff_rate_amount > call_rate_threshold) {
        task_signal(0x1a, 0x800);
        call_state = 0x11;
        ui_prompt_mode_flags &= 0xfffd;
        return 1;
    }
    coin_acct_update_if_enabled();
    if (call_charge_step_acc.sl > 0) {
        ui_event_handler(0x10, 0);
        ui_state_set_ex(0x26, 8);
        ui_slot_ctl_post_0x11_alt(0x1f);
    } else {
        cur_tcb_clear_flags6(0x20);
        ui_task_start_reset_alt();
        cardslot_waitcard_timer = 2;
    }
    return 0;
}

int ui_call_screen_event_hdlr(int unused)
{
    if (event_grp23.w & 0x0001) {
        if (ui_mode_phase_request == 3 && (call_credit_snapshot.l == 0 || get_install_mode() == 1)) {
            ui_state_set(0x0e);
            ui_slot_ctl_post_0x11_alt2(2);
        }
        ui_task_1a_or_byte6_20();
        cardslot_waitcard_timer = 0;
    }
    if (event_grp23.w & 0x2000) {
        if (cardslot_waitcard_timer == 2) {
            event_grp23.w |= 0x80;
        } else {
            error_report(0x850);
            task_signal_alt(9, 0x800);
        }
    }
    if (event_grp23.w & 0x4000) {
        if (cardslot_waitcard_timer != 2)
            ui_msg_request(0xa2, 0xa3);
    }
    if (event_grp23.w & 0x0002)
        task_set_flags(0x1a, 2, ui_task_flag_arg);
    if (event_grp0.b.ctl_events & 2)
        task_clear_evt_bits(0x1a, 0x0e00);
    if (event_grp23.w & 0x8000) {
        if (provision_table_checksum.periph_validator_status_flags & 4) {
            ui_state_set(0x2d);
            ui_event_handler(8, 0xff);
        } else if (cardslot_waitcard_timer == 3 || (event_grp23.w & 0x0100)) {
            ui_state_set(0x2c);
            ui_event_handler(8, 0xff);
        } else {
            task_signal_alt(0x10, 0x8000);
        }
        return 0;
    }
    switch (cardslot_waitcard_timer) {
    case 0:
        if (event_grp0.b.line_call_status_flags & 0x20) {
            ui_event_handler(0x10, 0);
            if (!(call_flags_a & 0x10))
                ui_state_set(0x0d);
        }
        if (event_grp23.w & 0x0800)
            ui_show_msg_1b_or_32_by_thr();
        break;
    case 1:
        if ((event_grp0.b.line_call_status_flags & 0x20) && ui_timer_expire_show_msg_26())
            break;
        if (event_grp23.w & 0x0800)
            ui_show_msg_1b_or_32_by_thr();
        break;
    case 2:
        if (event_grp23.w & 0x0080) {
            ui_prompt_timeout_stage_b();
        } else {
            if (!(provision_table_checksum.periph_validator_status_flags & 4)) {
                if (event_grp23.w & 0x0010) {
                    rate_msg_stop();
                    ui_state_post_notify(0x29, 0x0f, 0);
                    ui_slot_fill_template(ui_slot_ctl_state_a.raw, 8);
                    if (prompt_option_flags_aacd & 2) {
                        ui_msg_request(2, 0xa2);
                        ui_slot_ctl(0x14, 1, 0x22);
                    }
                    ui_task_1a_or_byte6_20();
                    task_or_byte6(0x13, 0x20);
                    task_or_byte6(0x13, 1);
                    ui_prompt_mode_flags &= 0xfffe;
                }
                if (event_grp23.w & 0x0020) {
                    ui_state_post_notify(0x29, 0x0f, 0);
                    ui_slot_fill_template(ui_slot_ctl_state_a.raw, 8);
                    ui_msg_request(2, 0xa2);
                    task_or_byte6(0x13, 0x20);
                    task_or_byte6(0x13, 1);
                }
            }
        }
        if (event_grp0.b.line_call_status_flags & 0x20) {
            periph_task14_clear_notify();
            cur_tcb_clear_flags6(0x20);
        }
        if (event_grp23.w & 0x0040) {
            ui_prompt_elapsed_snapshot.l = call_prompt_timer_value;
            ui_state_post_notify(0x29, 0x0f, 0);
            ui_slot_fill_template(ui_slot_ctl_state_a.raw, 8);
            task_or_byte6(0x13, 0x20);
            task_or_byte6(0x13, 1);
        }
        if (event_grp23.w & 0x0100)
            cardslot_waitcard_timer = 3;
        break;
    case 3:
        break;
    default:
        error_report(0x50);
        error_report(0x1c28);
        break;
    }
    return 0;
}

void ui_prompt_timeout_stage_a(void)
{
    uint32_t delta;
    periph_task14_clear_notify_alt();
    if (ui_prompt_mode_flags & 0x30) {
        ui_idle_status_refresh(0);
        timer_cancel(0x1e, 0x10, 0xc000);
        timer_cancel(0x1e, 0x20, 0xc000);
        return;
    }
    call_flags_a |= 0x40;
    if ((ui_prompt_elapsed_snapshot.l = ui_prompt_elapsed.l) >= prompt_threshold_hi_a8b2) {
        delta = ui_prompt_elapsed.l - prompt_threshold_hi_a8b2;
        timer_slot_start(0x1e, 0x10, TREQ_RTC_RELATIVE, &delta, 0, 0);
        ui_dial_flags &= ~0x20;
    }
    if ((ui_prompt_elapsed_snapshot.l = ui_prompt_elapsed.l) >= prompt_threshold_a8b4) {
        delta = ui_prompt_elapsed.l - prompt_threshold_a8b4;
        timer_slot_start(0x1e, 0x20, TREQ_RTC_RELATIVE, &delta, 0, 0);
        ui_dial_flags &= ~0x20;
    }
    if ((int32_t)ui_prompt_elapsed.l > prompt_threshold_hi_a8b2)
        ui_call_charge_disp_update(0x2a);
    else
        ui_call_charge_disp_update(0x41);
    if (lrec_cur_id_if_source_is_1())
        task_signal(0x1f, 0x10);
}

void ui_prompt_timeout_stage_b(void)
{
    uint32_t delta;
    periph_task14_clear_notify_alt();
    if (ui_prompt_mode_flags & 0x20) {
        ui_idle_status_refresh(0);
        timer_cancel(0x1a, 0x10, 0xc000);
        timer_cancel(0x1a, 0x20, 0xc000);
        return;
    }
    call_flags_a |= 0x40;
    if ((ui_prompt_elapsed_snapshot.l = (uint16_t)ui_prompt_elapsed.l) < (uint16_t)prompt_threshold_hi_a8b2) {
        error_report(0x50);
        error_report(0x2030);
    } else {
        delta = ui_prompt_elapsed.l - prompt_threshold_hi_a8b2;
        timer_slot_start(0x1a, 0x10, TREQ_RTC_RELATIVE, &delta, 0, 0);
    }
    if (prompt_option_flags_aacd & 4) {
        if ((int32_t)ui_prompt_elapsed.l < prompt_threshold_a8b4 || !(prompt_threshold_a8b4 < prompt_threshold_hi_a8b2)) {
            error_report(0x50);
            error_report(0x2030);
        } else {
            delta = ui_prompt_elapsed.l - prompt_threshold_a8b4;
            timer_slot_start(0x1a, 0x20, TREQ_RTC_RELATIVE, &delta, 0, 0);
        }
    }
    rate_msg_stop();
    ui_state_set_ex(0x2a, 5);
    task_signal(0x1f, 0x10);
    task_or_byte6(0x13, 1);
}
