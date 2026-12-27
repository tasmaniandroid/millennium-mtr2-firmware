/* UIEVT.C -- UI input event handler, idle status refresh, call charge display update, show-msg; uI show-message 1b/32 by mode. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * 5 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void call_credit_ui_select();
extern uint8_t swipe_buffer_empty_check();
extern uint8_t call_0d_enable_check();
extern uint8_t lrc_latch_b_exceeds_limit();
extern void call_star_a_key_message();

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "AUXDEV.H"
#include "AUXSTAGE.H"
#include "CALSHOW.H"
#include "LRCSTATE.H"
#include "SWPCTL.H"
#include "SWPSTATE.H"
#include "UIDISP.H"
#include "UIEVT.H"
#include "UISLOT.H"
#include "UISTATE.H"
#include "UITASK.H"
#include "UTLCONV.H"
#include "VFDDRV.H"
/* prototypes from ERRCTR.H, KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */

struct rs_rec {
    uint8_t flags;
    uint16_t m1;
    uint16_t m3;
    uint16_t m5;
    uint16_t m7;
    uint16_t m9;
    uint8_t (*fn)(void);
};

/* ---- functions this module calls ---- */

extern void error_report();
extern void task_or_byte6();
extern void task_set_flags();

/* ---- functions defined in this module ---- */
int ui_input_event_handler_large(int unused);
void ui_show_msg_0f_2(void);
void ui_idle_status_refresh();
void ui_call_charge_disp_update(uint8_t key);
void ui_show_msg_1b_or_32_by_thr(void);

int ui_input_event_handler_large(int unused)
{
    if ((event_grp23.w & 1) || (event_grp23.w & 2)) {
        task_or_byte6(TASK_UI_INPUT, 0x40);
        ui_input_sub_a = 0;
        ui_input_count = 0;
        ui_input_mode = 0;
        if (event_grp23.w & 2)
            task_set_flags(TASK_UI_INPUT, 3, ui_task_flag_arg);
    }

    if (event_grp23.w & 1) {
        if (lrec_cur_id_if_source_is_1() == 0) {
            if (swipe_rx_status_code != 0 && swipe_rx_status_code != 1) {
                ui_input_mode = 2;
                if (swipe_active_flag == 0)
                    task_set_flags(TASK_UI_INPUT, 2, 10);
            } else if (call_input_mode == 1) {
                ui_state_set(0x0e);
                ui_slot_ctl_post_0x11(2);
            } else if (ram_u8_bf29) {
                ui_state_set(0x39);
                ui_slot_ctl_post_0x11(0x66);
                ui_secondary_slot_set(0x3a, 4, 0);
            }
        }
    }

    if ((event_grp0.b.ctl_events & 4) && !(event_grp0.b.line_call_status_flags & 0x40) && call_phase == 1) {
        if (swipe_rx_status_code != 0 && swipe_rx_status_code != 1) {
            ui_input_mode = 2;
            if (swipe_active_flag == 1) {
                ui_state_set(0x0a);
                task_set_flags(TASK_UI_INPUT, 2, ui_task_flags_arg);
            } else
                event_grp0.b.ctl_events |= 2;
        } else {
            ui_state_set(0x3c);
            ui_slot_ctl_post_0x11(5);
            ui_secondary_slot_set(0x3a, 4, 0);
        }
    }

    if (event_grp0.b.line_call_status_flags & 0x40) {
        if (ui_screen_id == 9) {
            switch (swipe_rx_status_code) {
            case 0:
                ui_idle_status_refresh(0);
                break;
            case 1:
            case 2:
                ui_idle_status_refresh(0);
                if (rate_msg_active_flag == 0)
                    ui_secondary_slot_set(3, 4, 0);
                break;
            case 3: case 4: case 5: case 6: case 7: case 8:
                break;
            default:
                error_report(0x50);
                error_report(0x2030);
                swipe_disable();
                ui_idle_status_refresh(0);
                break;
            }
            return 0;
        } else {
            task_clear_flags(TASK_UI_INPUT, 3);
            ui_event_handler(0x10, 0);
            switch (swipe_rx_status_code) {
            case 0:
                break;
            case 1:
                periph_task14_clear_notify();
                task_set_flags(TASK_UI_INPUT, 2, ui_input_timeout_ticks);
                ui_input_mode = 1;
                break;
            case 2:
                periph_task14_clear_notify();
                if (swipe_buffer_empty_check())
                    ui_task_start_reset();
                else
                    ui_state_set(0x0a);
                if (ui_input_mode == 2)
                    break;
                task_set_flags(TASK_UI_INPUT, 2, ui_task_flags_arg);
                ui_input_mode = 2;
                break;
            case 3:
                periph_task14_clear_notify();
                if (!ui_dial_flag0_test())
                    ui_msg_request(2, 0xfc);
                task_clear_flags(TASK_UI_INPUT, 2);
                if (++ui_input_count < 1) {
                    ui_state_set(0x3b);
                    ui_slot_ctl_post_0x11(0x68);
                    ui_input_mode = 3;
                    break;
                }
                ui_input_count = 0;
                ui_state_set(9);
                ui_slot_ctl_post_0x11(0x19);
                ui_input_mode = 6;
                break;
            case 9:
                periph_task14_clear_notify();
                ui_task_start_reset();
                task_set_flags(TASK_UI_INPUT, 2, ui_task_flags_arg);
                ui_input_mode = 2;
                break;
            case 4:
                periph_task14_clear_notify();
                task_clear_flags(TASK_UI_INPUT, 2);
                if (!ui_dial_flag0_test())
                    ui_msg_request(2, 0xfc);
                ui_state_set(7);
                ui_slot_ctl_post_0x11(0x14);
                ui_input_mode = 4;
                ui_input_sub_a = 0;
                ui_input_count = 0;
                break;
            case 5:
                periph_task14_clear_notify();
                task_clear_flags(TASK_UI_INPUT, 2);
                if (!ui_dial_flag0_test())
                    ui_msg_request(2, 0xfc);
                ui_state_set(8);
                ui_slot_ctl_post_0x11(0x14);
                ui_input_mode = 5;
                ui_input_sub_a = 0;
                ui_input_count = 0;
                break;
            case 6:
                periph_task14_clear_notify();
                if (++ui_input_sub_a >= 3) {
                    ui_input_sub_a = 0;
                    task_clear_flags(TASK_UI_INPUT, 2);
                    if (!ui_dial_flag0_test())
                        ui_msg_request(2, 0xfc);
                    ui_state_set(9);
                    ui_slot_ctl_post_0x11(0x19);
                    ui_input_mode = 6;
                } else if (ui_input_mode != 1) {
                    task_clear_flags(TASK_UI_INPUT, 2);
                    if (!ui_dial_flag0_test())
                        ui_msg_request(2, 0xfc);
                    ui_state_set(5);
                    ui_slot_ctl_post_0x11(0x12);
                    ui_input_mode = 1;
                }
                ui_input_count = 0;
                break;
            case 8:
                periph_task14_clear_notify();
                task_clear_flags(TASK_UI_INPUT, 2);
                if (!ui_dial_flag0_test())
                    ui_msg_request(2, 0xfc);
                ui_state_set(0x2f);
                ui_input_mode = 5;
                ui_input_sub_a = 0;
                ui_input_count = 0;
                break;
            case 7:
                periph_task14_clear_notify();
                task_clear_flags(TASK_UI_INPUT, 2);
                if (call_flags_a & 0x10)
                    ui_task_start_reset();
                else if (!(call_hold_pending_flag & 1) && line_sub != 9) {
                    if ((dial_pack_flags_9586 & 8) || !call_coin_route_pending || (rec33_table.q12_coin_ent[coin_class_idx].flags & 1)) {
                        if (dial_class_enable_flag && (dial_class_flags_942c & 2)) {
                            ui_state_set_ex(0x2e, 0x12);
                            display_class_text_line20();
                            if (!ui_dial_flag0_test())
                                ui_msg_request(1, 0x0b);
                            ui_state_post_notify(0x0d, 0, ui_menu_timeout_ticks);
                            ui_slot_ctl_post_0x11(2);
                        } else {
                            ui_state_set(0x0d);
                            ui_slot_ctl_post_0x11(2);
                        }
                    }
                }
                ui_input_mode = 7;
                ui_input_tasks_reset();
                break;
            case 10:
            case 11:
                periph_task14_clear_notify();
                task_clear_flags(TASK_UI_INPUT, 2);
                event_grp0.b.ctl_events &= 0xfd;
                ui_input_mode = 2;
                break;
            default:
                error_report(0x50);
                error_report(0x2030);
                break;
            }
        }
    }

    switch (ui_input_mode) {
    case 1:
        if (event_grp0.b.ctl_events & 2) {
            if (!ui_dial_flag0_test())
                ui_msg_request(2, 0xfc);
            ui_state_set(0x3c);
            ui_slot_ctl_post_0x11(0x12);
        }
        break;
    case 2:
        if (event_grp0.b.ctl_events & 2) {
            if (swipe_buffer_empty_check())
                ui_state_set_ex(3, 0x0d);
            if (!ui_dial_flag0_test() && swipe_buffer_empty_check())
                ui_msg_request(0x19, 1);
        }
        break;
    }
    return 0;
}

void ui_show_msg_0f_2(void) { ui_state_set_ex(0x0f, 2); }

void ui_idle_status_refresh(a)
uint8_t a;
{
    if (rate_msg_active_flag == 0) {
        if (a) {
            if (!call_0d_enable_check())
                ui_state_post_notify(0x15, 0, ui_msg_0f_timeout);
        } else
            call_credit_ui_select(1, 1);
    }
}

void ui_call_charge_disp_update(uint8_t key)
{
    if (ui_dial_flag0_test()) {
        call_star_a_key_message(key);
    } else switch (key) {
    case 0x2a:
        if (lrc_latch_b_exceeds_limit() == 0) {
            call_credit_snapshot.l = cardslot_time_ref_get();
            if ((card_type_tbl.q12[card_slot_idx].flags & 8) && call_credit_snapshot.l > 0) {
                call_credit_snapshot.l = cardslot_time_ref_get();
                ui_state_set_ex(0x47, 0x11);
            } else
                ui_state_set_ex(0x2a, 5);
            call_display_toggle_flag = 0;
        } else {
            if (ui_prompt_elapsed.l < 100) {
                if (call_display_toggle_flag == 0) {
                    ui_state_set_ex(0x41, 0x0f);
                    call_display_toggle_flag = 1;
                    break;
                }
            }
            call_credit_snapshot.l = cardslot_time_ref_get();
            if ((card_type_tbl.q12[card_slot_idx].flags & 8) && call_credit_snapshot.l > 0)
                ui_state_set_ex(0x47, 0x11);
            else
                ui_state_set_ex(0x2a, 5);
            call_display_toggle_flag = 0;
        }
        break;
    case 0x41:
        if (call_display_toggle_flag == 0) {
            ui_state_set_ex(0x41, 0x0f);
            call_display_toggle_flag = 1;
        }
        break;
    }
    if (lrc_latch_b_exceeds_limit() && !ui_dial_flag0_test())
        vfd_clear_line(1);
    task_or_byte6(TASK_UI, 1);
}

void ui_show_msg_1b_or_32_by_thr(void)
{
    ui_msg_request(0x02, 0xfc);
    if (call_tariff_rate_amount > call_rate_threshold)
        ui_state_set(0x32);
    else
        ui_state_set(0x1b);
    if (call_phase == 2)
        ui_input_tasks_reset();
    ui_event_handler(0x11, 0);
    ui_screen_id = 2;
}
