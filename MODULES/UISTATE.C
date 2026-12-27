/* UISTATE.C -- UI state reset/switch, mode-start handlers and event handler.
 * 7 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void ui_credit_snapshot_reset();
extern uint8_t lrec_current_id_thunk();
extern void call_state_enter_11();
extern void rate_msg_start(uint8_t);
extern uint8_t lrec_get();
extern void call_event_dispatch_switch();
extern void call_aux_stage_abort();
extern void idle_notice_start();
extern void call_teardown_idle_state();

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "UI.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "ALMLOG.H"
#include "AUXSTAGE.H"
#include "CALCLTBL.H"
#include "CALDIGCP.H"
#include "CALSHOW.H"
#include "CALSTATE.H"
#include "CFGSEL.H"
#include "CRDTYPE.H"
#include "HWPORTC3.H"
#include "LRCSTATE.H"
#include "UIEVT.H"
#include "UIMODE.H"
#include "UISLOT.H"
#include "UISTATE.H"
#include "UITASK.H"
#include "VFDDRV.H"
/* prototypes from ERRCTR.H, HWBOOT.H, KIPC.H, RATMSG.H, UIDISP.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void rate_msg_stop(void);
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void ui_slots_reset_task13(void);
extern void ui_state_set(uint16_t st);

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
extern uint8_t get_install_mode(void);
extern void task_block();
extern void task_or_byte6();
extern void task_set_flags();
extern void task_signal();
extern void ui_state_set_clear_aux();

/* ---- functions defined in this module ---- */
void ui_screen_reset_to_1(void);
void ui_screen_enter_idle_by_sel(uint8_t sel);
void ui_mode_start_dispatch(uint8_t flags);
void ui_swipe_stat_screen_sel(void);
void ui_idle_screen_redraw(void);
void ui_event_handler(uint8_t flags, uint8_t cause);
void ui_noop_stub(void);

void ui_screen_reset_to_1(void)
{
    ui_screen_id = 1;
    ui_input_mode = 0;
    cardslot_waitcard_timer = 0;    /* keep-cast: 90ef as named-global aggregate-schedules with neighbor stores, drops bank_12 (239-phase) */
    if (ui_cardslot_flags.b.lo & 8)
        config_sel_refresh_state();
    else
        config_sel_init_b();
    ui_msg_state = 0;
    ui_slots_reset_task13();
}

void ui_screen_enter_idle_by_sel(uint8_t sel)
{
    speech_prompt_state_reset();
    switch (sel) {
    case 0:
    case 3:
        ui_screen_id = 9;
        task_block(TASK_UI_CALL_INPUT);
        task_or_byte6(TASK_UI_CALL_SCREEN, 0x40);
        break;
    case 1:
        ui_input_tasks_block();
        ui_call_input_task_block();
        task_signal(TASK_UI_CALL_EVENT, 0x2000);
        if (ui_screen_id != 9) {
            error_report(0x50);
            error_report(0x2030);
            ui_screen_id = 9;
        }
        break;
    case 4:
        ui_input_tasks_block();
        ui_screen_id = 9;
        break;
    case 2:
        ui_call_event_task_block();
        ui_call_input_task_block();
        if (ui_screen_id != 9) {
            error_report(0x50);
            error_report(0x2030);
            ui_screen_id = 9;
        }
        break;
    case 6:
        ui_input_task_block();
        ui_call_event_task_block();
        task_or_byte6(TASK_UI_CALL_INPUT, 0x40);
        task_signal(TASK_UI_CALL_INPUT, 0x2000);
        if (ui_screen_id != 9) {
            error_report(0x50);
            error_report(0x2030);
            ui_screen_id = 9;
        }
        break;
    case 7:
        ui_input_task_block();
        ui_call_event_task_block();
        task_or_byte6(TASK_UI_CALL_INPUT, 0x40);
        if (ui_screen_id != 9) {
            error_report(0x50);
            error_report(0x2030);
            ui_screen_id = 9;
        }
        break;
    case 5:
        ui_screen_id = 0x0c;
        ui_event_handler(0x40, 0);
        break;
    }
    if (ui_screen_id == 9) {
        if (rate_msg_option_flags & 4) {
            if (!(call_flags_a & 0x40) || ((call_flags_a & 0x40) && ui_prompt_elapsed.l >= (int32_t)prompt_threshold_hi_a8b2)) {
                if (call_phase != 0x10 || (call_phase == 0x10 && lrec_cur_id_if_source_is_1())) {
                    rate_msg_start(0);
                    if (!(call_flags_a & 0x40) && !ui_dial_flag0_test())
                        ui_state_set(0x16);
                }
            }
        }
        ui_idle_status_refresh(0);
    }
}

void ui_mode_start_dispatch(uint8_t flags)
{
    if (ui_mode_phase_request == 0)
        return;
    call_aux_stage_abort(0);
    if ((call_mode_flags_985c & 1) && call_input_mode == 0) {
        rate_msg_stop();
        idle_notice_stop();
        ui_state_set_clear_aux(0x46);
        return;
    }
    task_clear_flags(TASK_UI, 4);
    if (get_install_mode() == 2) {
        if (ui_mode_phase_request == 1) {
            rate_msg_stop();
            if (flags & 0x40)
                ui_swipe_stat_screen_sel();
            return;
        }
        if (ui_mode_phase_request == 3) {
            if (call_input_mode) {
                ui_state_set(0x45);
                if (rate_msg_option_flags & 1) {
                    if (config_sel_msg_current == config_sel_pick_first_b())
                        rate_msg_start(1);
                }
            } else {
                rate_msg_stop();
                ui_state_set_clear_aux(0x1e);
            }
            return;
        }
    }
    if (flags & 1) {
        ui_state_set(0x17);
        task_set_flags(TASK_UI_CALL_SCREEN, 1, ui_menu_timeout_ticks);
    }
    if (flags & 0x40)
        ui_swipe_stat_screen_sel();
}

void ui_swipe_stat_screen_sel(void)
{
    if (lrec_cur_id_if_source_is_1() && card_cmd_enable_flag) {
        if (call_input_mode == 1)
            swipe_rx_status_code = 0;
        else if (call_input_mode == 2)
            swipe_rx_status_code = 2;
        else if (lrec_get() == 0)
            swipe_rx_status_code = 0x0a;
        else
            swipe_rx_status_code = 0x0b;
    }
    switch (swipe_rx_status_code) {
    case 0:
        vfd_clear_screen();
        task_clear_flags(TASK_CALL_INPUT_FLAGS, 1);
        if (call_input_mode == 0) {
            if (!(ui_cardslot_flags.b.lo & 8))
                idle_notice_start();
            ui_state_set(0);
        } else {
            idle_notice_stop();
            task_clear_flags(TASK_UI, 4);
            ui_state_set(0x45);
        }
        if (call_input_mode == 0) {
            if (ui_mode_phase_request == 1) {
                rate_msg_stop();
                ui_state_set_clear_aux(0x1d);
            } else {
                ui_state_set(0);
                if (rate_msg_option_flags & 1) {
                    if (config_sel_msg_current == config_sel_pick_first_b())
                        rate_msg_start(1);
                }
            }
        } else {
            ui_state_set(0x45);
            if (rate_msg_option_flags & 1) {
                if (config_sel_msg_current == config_sel_pick_first_b())
                    rate_msg_start(1);
            }
        }
        if (ui_screen_id == 1)
            portc3_release_signal_task();
        break;
    case 1:
        rate_msg_stop();
        vfd_clear_screen();
        task_clear_flags(TASK_CALL_INPUT_FLAGS, 1);
        task_clear_flags(TASK_UI, 4);
        if (swipe_rx_dir_mode != 3 && call_input_mode != 2 && call_input_mode != 1)
            ui_state_set(0x3c);
        else
            ui_state_set(1);
        break;
    case 2:
        rate_msg_stop();
        if (swipe_active_flag == 1 && swipe_rx_dir_mode != 3 && call_input_mode != 2
            && call_input_mode != 1 && (event_grp0.b.ctl_events & 1) == 0) {
            vfd_clear_screen();
            ui_state_set(0x0a);
            task_set_flags(TASK_CALL_INPUT_FLAGS, 1, ui_task_flags_arg * 2);
        } else
            ui_state_set(1);
        break;
    case 0x0b:
        rate_msg_stop();
        vfd_clear_screen();
        task_clear_flags(TASK_CALL_INPUT_FLAGS, 1);
        lrec_current_id_thunk();
        break;
    case 0x0a:
        rate_msg_stop();
        vfd_clear_screen();
        task_clear_flags(TASK_CALL_INPUT_FLAGS, 1);
        ui_credit_snapshot_reset();
        break;
    default:
        task_clear_flags(TASK_CALL_INPUT_FLAGS, 1);
        ui_state_set(3);
        break;
    }
}

void ui_idle_screen_redraw(void)
{
    vfd_clear_screen();
    task_clear_flags(TASK_CALL_INPUT_FLAGS, 1);
    if (call_input_mode == 0)
        ui_state_set(0);
    else
        ui_state_set(0x45);
    if (rate_msg_option_flags & 1) {
        if (config_sel_msg_current == config_sel_pick_first_b())
            rate_msg_start(1);
    }
}

void ui_event_handler(uint8_t flags, uint8_t cause)
{
    uint8_t scr;

    if (call_phase == 0x10 && ui_screen_id == 9) {
        if (call_flags_a & 0x40)
            rate_msg_stop();
    } else
        rate_msg_stop();

    if (flags & CF_EV_ANY)
        ui_call_fail_state = CF_ST_PEND;

    if (flags & CF_EV_ABORT) {
        ui_call_fail_state = CF_ST_IDLE;
        task_clear_flags(TASK_UI_CALL_SCREEN, 4);
        return;
    }
    if (flags & CF_EV_TMO_A)
        task_set_flags(TASK_UI_CALL_SCREEN, 4, 200);
    if ((flags & CF_EV_TMO_B) && ui_call_fail_state == CF_ST_PEND)
        task_set_flags(TASK_UI_CALL_SCREEN, 4, ui_menu_timeout_b_ticks);

    switch (ui_call_fail_state) {
    case 0:
        break;
    case 1:
    case 3:
        if (flags & CF_EV_SHOW) {
            vfd_clear_screen();
            speech_prompt_state_reset();
            ui_input_tasks_block();
            ui_call_event_task_block();
            if (craft_session_active == 1) {
                ui_state_set(0x18);
                ui_msg_request(0x11, 6);
                ui_state2_step_counter = 0;
                call_state_enter_11();
                ui_call_fail_state = CF_ST_SHOWN;
                ui_screen_id = 0x0c;
            } else
                call_event_dispatch_switch(1);
        }
        if (flags & CF_EV_CODE) {
            if (cause == 0xff) {
                ui_msg_request(2, 0xfc);
                ui_call_fail_state = CF_ST_WAITCODE;
                task_set_flags(TASK_UI_CALL_SCREEN, 4, ui_menu_timeout_ticks);
            } else {
                if (cause == 0xfc)
                    scr = 1;
                else
                    scr = 9;
                ui_msg_request(scr, cause);
                ui_call_fail_state = CF_ST_CODEBUSY;
            }
            ui_screen_id = 0x0c;
        }
        break;
    case 4:
        if (event_grp0.b.line_call_status_flags & 0x08) {
            ui_call_fail_state = CF_ST_WAITCODE;
            task_set_flags(TASK_UI_CALL_SCREEN, 4, ui_menu_timeout_ticks);
        }
        break;
    case 2:
        if (event_grp0.b.line_call_status_flags & 0x08) {
            if (++ui_state2_step_counter >= ui_tick_step_limit) {
                speech_prompt_state_reset();
                ui_state_set(0x19);
                ram_u8_9804 = 0x20;
                ui_lang_msg_timer_update(1);
                if (!ram_u8_bf29) {
                    craft_session_active = ram_u8_bf29;
                    call_teardown_idle_state();
                }
            }
        }
        break;
    default:
        error_report(0x50);
        error_report(0x2030);
        ui_screen_id = 0x0c;
        speech_prompt_state_reset();
        ui_state_set(0x19);
        break;
    }
}

void ui_noop_stub(void) { }
