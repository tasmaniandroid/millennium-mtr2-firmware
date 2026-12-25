/* UISTATE.C -- UI state reset/switch, mode-start handlers and event handler.
 * Window 12, logical 6407-6A08; 5 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void ui_tariff_rate_load_reset();
extern uint8_t lrec_current_id_thunk();
extern uint8_t lrec_cur_id_if_source_is_1();
extern uint8_t lrec_get();
extern void call_state_enter_11();
extern void rate_msg_start(uint8_t);
extern void aux_dev_shutdown_clear_bufs();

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
#include "UI.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "HW.H"
#include "CALL.H"
#include "EEPROM.H"
#include "CALCLTBL.H"
#include "CALSHOW.H"
#include "CFGSEL.H"
#include "HWPORTC3.H"
#include "LRCSTATE.H"
#include "UIEVT.H"
#include "UISTATE.H"
#include "UITASK.H"
#include "VFDDRV.H"
/* prototypes from AUXDEV.H, HWBOOT.H, KIPC.H, PERTXQ.H, RATMSG.H, UIDISP.H, UISLOT.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void rate_msg_stop(void);
extern void speech_prompt_state_reset(void);
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void ui_slots_reset_task13(void);




/* ---- functions this module calls ---- */

extern void  error_report();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint8_t get_install_mode(void);
extern void task_block();
extern void task_or_byte6();
extern void task_set_flags();
extern void task_signal();
extern void ui_msg_request();
extern void ui_state_set();
extern void ui_state_set_clear_aux();

/* ---- functions defined in this module ---- */
void ui_screen_reset_to_1(void);
void ui_screen_enter_idle_by_sel(uint8_t sel);
void ui_mode_start_dispatch(uint8_t flags);
void ui_swipe_stat_screen_sel(void);
void ui_event_handler(uint8_t flags, uint8_t cause);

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
        task_block(0x1e);
        task_or_byte6(0x10, 0x40);
        break;
    case 1:
        ui_task_block_19_1e_clear();
        ui_task_1e_block_clear_byte6();
        task_signal(0x1a, 0x2000);
        if (ui_screen_id != 9) {
            error_report(0x50);
            error_report(0x2030);
            ui_screen_id = 9;
        }
        break;
    case 4:
        ui_task_block_19_1e_clear();
        ui_screen_id = 9;
        break;
    case 2:
        ui_task_block_1a_clear();
        ui_task_1e_block_clear_byte6();
        if (ui_screen_id != 9) {
            error_report(0x50);
            error_report(0x2030);
            ui_screen_id = 9;
        }
        break;
    case 6:
        ui_task_19_block_clear_byte6();
        ui_task_block_1a_clear();
        task_or_byte6(0x1e, 0x40);
        task_signal(0x1e, 0x2000);
        if (ui_screen_id != 9) {
            error_report(0x50);
            error_report(0x2030);
            ui_screen_id = 9;
        }
        break;
    case 7:
        ui_task_19_block_clear_byte6();
        ui_task_block_1a_clear();
        task_or_byte6(0x1e, 0x40);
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
                    if (!(call_flags_a & 0x40))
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
    if ((call_mode_flags_985c & 1) && call_input_mode == 0) {
        rate_msg_stop();
        ui_state_set_clear_aux(0x46);
        return;
    }
    task_clear_flags(0x13, 4);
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
        task_set_flags(0x10, 1, ui_menu_timeout_ticks);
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
        task_clear_flags(0x20, 1);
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
        task_clear_flags(0x20, 1);
        task_clear_flags(0x13, 4);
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
            task_set_flags(0x20, 1, ui_task_flags_arg);
        } else
            ui_state_set(1);
        break;
    case 0x0b:
        rate_msg_stop();
        vfd_clear_screen();
        task_clear_flags(0x20, 1);
        lrec_current_id_thunk();
        break;
    case 0x0a:
        rate_msg_stop();
        vfd_clear_screen();
        task_clear_flags(0x20, 1);
        ui_tariff_rate_load_reset();
        break;
    default:
        task_clear_flags(0x20, 1);
        ui_state_set(3);
        break;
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
        task_clear_flags(0x10, 4);
        return;
    }
    if (flags & CF_EV_TMO_A)
        task_set_flags(0x10, 4, 200);
    if ((flags & CF_EV_TMO_B) && ui_call_fail_state == CF_ST_PEND)
        task_set_flags(0x10, 4, ui_menu_timeout_b_ticks);

    switch (ui_call_fail_state) {
    case 0:
        break;
    case 1:
    case 3:
        if (flags & CF_EV_SHOW) {
            aux_dev_shutdown_clear_bufs();
            vfd_clear_screen();
            ui_state_set(0x18);
            speech_prompt_state_reset();
            ui_task_block_19_1e_clear();
            ui_task_block_1a_clear();
            ui_msg_request(0x11, 6);
            ui_state2_step_counter = 0;
            call_state_enter_11();
            ui_call_fail_state = CF_ST_SHOWN;
            ui_screen_id = 0x0c;
        }
        if (flags & CF_EV_CODE) {
            if (cause == 0xff) {
                ui_msg_request(2, 0xa2);
                ui_call_fail_state = CF_ST_WAITCODE;
                task_set_flags(0x10, 4, ui_menu_timeout_ticks);
            } else {
                if (cause == 0xa2)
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
            task_set_flags(0x10, 4, ui_menu_timeout_ticks);
        }
        break;
    case 2:
        if (event_grp0.b.line_call_status_flags & 0x08) {
            if (++ui_state2_step_counter >= ui_tick_step_limit) {
                speech_prompt_state_reset();
                ui_state_set(0x19);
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
