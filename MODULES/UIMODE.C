/* UIMODE.C -- UI call-screen mode select/enter and key-event handlers.
 * 8 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void call_status_display_select();
extern void periph_task14_clear_notify();
extern void ui_slot_ctl();
extern void ui_secondary_slot_set();
extern void ui_state_post_notify();
void ui_call_event_or_byte6_20(void);
void ui_input_tasks_reset(void);
extern void ui_slot_ctl_post_0x11(uint16_t word);
extern void ui_secondary_state_set();
void ui_call_event_task_start(void);
extern void ui_call_event_task_block();
extern void ui_input_tasks_block();
void ui_input_tasks_start_blocked(void);
void ui_mode_start_dispatch(uint8_t flags);
extern void speech_prompt_state_reset(void);
void ui_cancel_timer_1a(void);
extern void display_class_text_line20();
extern void ui_state_set_ex();
extern void ui_task_start_reset();
extern void call_phase_epilogue();
void ui_call_charge_disp_update(uint8_t key);
extern uint32_t cardslot_time_ref_get();
extern uint8_t ui_dial_flag0_test();

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "DIALTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CALEV44.H"
#include "CALSHOW.H"
#include "CFGSEL.H"
#include "CRFMENU.H"
#include "HWBOOT.H"
#include "LRCSTATE.H"
#include "RATMSG.H"
#include "UIDISP.H"
#include "UIEVT.H"
#include "UIMODE.H"
#include "UISTATE.H"
#include "UITASK.H"
#include "VFDDRV.H"
/* prototypes from AUXSTAGE.H, ERRCTR.H, KIPC.H, KSCHED.H, UISLOT.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void tcb_or_flags4_by_id_locked(uint16_t a, uint16_t b);   /* hand asm, RESIDENT/KIPC.ASM */
extern void ui_msg_request(uint8_t m, uint16_t word);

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

extern void context_push();
extern void cur_tcb_clear_flags6();
extern void error_report();
extern void task_flags_reset_clr_slots(uint16_t a);
extern void task_or_byte6();
extern void task_set_flags();
extern void task_signal();
extern void task_signal_grp(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
void ui_screen_state_init(void);
void ui_mode_select_and_enter(void);
void ui_call_screen_enter_mode(uint8_t mode);
void ui_lang_msg_timer_update();
void ui_screen_poll_dispatch(void);
void ui_key_event_2_handler(uint8_t flags);
void ui_post_result_to_task10(uint8_t r);
void ui_key_event_c00d_18_hdlr(void);

void ui_screen_state_init(void)
{
    task_flags_reset_clr_slots(TASK_UI_CALL_SCREEN);
    rate_msg_stop();
    if (ui_screen_id == 0x0a) {
        ui_task_start_reset();
        call_mode_arg_942b = 0;
        ui_state_set(0);
        ui_state_set_ex(0x2e, 0x12);
        display_class_text_line20();
        ui_screen_id = 0x0b;
    } else if (dla_handoff_flags & 2) {
        ui_msg_request(0x02, 0xfc);
        vfd_clear_screen();
        ui_state_set(0x20);
        ui_screen_id = 0x0d;
    } else {
        if (call_phase == 2 || call_phase == 1)
            ui_input_tasks_start_blocked();
        if (call_phase == 2 || call_phase == 3) {
            ui_call_event_task_start();
            tcb_or_flags4_by_id_locked(TASK_UI_CALL_SCREEN, 0x2000);
            tcb_or_flags4_by_id_locked(TASK_UI_CALL_EVENT, 0x2000);
        }
        task_or_byte6(TASK_UI_CALL_SCREEN, 8);
        task_signal(TASK_UI, 1);
        ui_screen_id = 2;
        ui_event_handler(0x11, 0);
    }
}

void ui_mode_select_and_enter(void)
{
    ui_cancel_timer_1a();
    task_flags_reset_clr_slots(TASK_UI_CALL_SCREEN);
    ui_event_handler(0x02, 0);
    speech_prompt_state_reset();
    if (config_sel_msg_current != config_sel_pick_first_b())
        task_set_flags(TASK_UI_CALL_SCREEN, 3, service_msg_language_timeout);
    if (ui_screen_id == 9 && (call_flags_a & 1)
        && dial_pack_state_9582 != 0 && line_sub != 9) {
        if (call_flags_9466 & 0x40)
            ui_mode_start_dispatch(0x40);
        else
            ui_mode_start_dispatch(1);
    } else {
        ui_mode_start_dispatch(0x40);
    }
    ui_input_tasks_block();
    ui_call_event_task_block();
    if (ui_mode_phase_request == 2 || ui_mode_phase_request == 1)
        task_or_byte6(TASK_UI_CALL_SCREEN, 0x40);
    if (call_input_flag_987d == 1) {
        if (hw_input_sense(0) == 0)
            context_push(TASK_CALL_INPUT_FLAGS, 1, 0);
    }
    if (!(ui_cardslot_flags.b.lo & 8))
        menu_access_code_reset();
    ui_screen_id = 1;
}

void ui_call_screen_enter_mode(uint8_t mode)
{
    rate_msg_stop();
    if (call_phase == 0x10) {
        call_credit_snapshot.l = cardslot_time_ref_get();
    } else {
        call_credit_snapshot.l = call_credit_remaining;
    }
    if (periph_link_phase != 5 && periph_link_phase != 3)
        call_credit_snapshot.l = call_credit_snapshot.l + (int32_t)charge_delta;
    ui_cancel_timer_1a();
    ui_input_tasks_reset();
    switch (mode) {
    case 2:
        ui_state_set(0x0f);
        msgq_init_buf_set_cursor(0);
        ui_event_handler(0x11, 0);
        ui_screen_id = 2;
        break;
    case 3:
        if (dial_pack_state_9582 && (call_flags_a & 1) && line_sub != 9) {
            ui_secondary_state_set(0x17, 0, 0);
            if (call_phase == 3 && call_credit_snapshot.l > 0) {
                call_status_display_select(1, 1);
                ui_slot_ctl_post_0x11(0x25);
            } else {
                call_status_display_select(0, 1);
                ui_slot_ctl_post_0x11(2);
            }
            ui_event_handler(0x11, 0);
            ui_call_event_or_byte6_20();
            ui_screen_id = 2;
            break;
        }
        if (call_phase != 1 && call_phase != 0x10)
            ui_call_event_task_start();
        /* fall through */
    case 1:
        if ((call_phase == 3 || call_phase == 0x10) && call_credit_snapshot.l > 0) {
            call_status_display_select(1, 0);
            if (call_phase == 0x10)
                ui_slot_ctl_post_0x11(2);
            else
                ui_slot_ctl_post_0x11(0x25);
        } else {
            call_status_display_select(0, 0);
            ui_slot_ctl_post_0x11(2);
        }
        ui_event_handler(0x11, 0);
        ui_call_event_or_byte6_20();
        ui_screen_id = 2;
        break;
    case 4:
        if (call_phase != 0x10) {
            ui_state_set_ex(0x1a, 6);
            ui_event_handler(8, 0xff);
        } else
            ui_event_handler(4, 0);
        break;
    case 5:
        ui_event_handler(4, 0);
        break;
    case 6:
        if (dial_pack_flags_9586 & 0x20)
            ui_state_set_ex(0x11, 4);
        else if (ram_u8_9459 & 0x10)
            ui_state_set_ex(0xac, 4);
        ui_cursor_offset = 4;
        break;
    default:
        error_report(0x850);
        task_signal(TASK_CALL_STATE, 0x800);
        break;
    }
}

void ui_lang_msg_timer_update(arm)
uint8_t arm;
{
    if (!(dla_handoff_flags & 1) && config_sel_msg_current != (coin_escrow_cfg_bits & 1)) {
        if (arm)
            task_set_flags(TASK_UI_CALL_SCREEN, 3, service_msg_language_timeout);
        else
            task_clear_flags(TASK_UI_CALL_SCREEN, 3);
    }
}

void ui_screen_poll_dispatch(void)
{
    if (ui_cursor_offset == 0 && ui_screen_id == 0x0e)
        return;
    config_sel_cycle_next_b();
    if (!(dla_handoff_flags & 1)) {
        task_clear_flags(TASK_UI_CALL_SCREEN, 3);
        if (config_sel_msg_current != config_sel_pick_first_b()) {
            rate_msg_stop();
            if (ram_u8_9804 == 0 || ram_u8_9804 == 0x20)
                task_set_flags(TASK_UI_CALL_SCREEN, 3, service_msg_language_timeout);
            task_signal_grp(TASK_UI, 0x80);
        } else {
            if (ram_u8_9804 == 0 || ram_u8_9804 == 0x40)
                ui_mode_start_dispatch(0x40);
            else
                task_signal_grp(TASK_UI, 0x80);
        }
    } else {
        if (rate_msg_active_flag != 0) {
            rate_msg_stop();
            if (call_msg_digit_buf.rate_msg_mode_state > 0)
                call_msg_digit_buf.rate_msg_mode_state = 1;
            task_signal(TASK_RATE_MSG, 0x10);
        }
        if (call_phase == 0x10 && ui_screen_id == 9
            && (call_flags_a & 0x40)) {
            call_display_toggle_flag = 0;
            ui_call_charge_disp_update(0x2a);
        } else {
            task_signal_grp(TASK_UI, 0x80);
        }
    }
    if (ui_screen_id == 9)
        return;
    task_signal_grp(TASK_PERIPH_UI, 0x80);
}

void ui_key_event_2_handler(uint8_t flags)
{
    uint8_t cause;

    if (flags & 2) {
        periph_task14_clear_notify();
        ui_state_post_notify(0x0a, 0, ui_task_flag_arg);
        ui_secondary_slot_set(0x0b, 4, 0);
        ui_slot_ctl(0x0c, 1, 0x0a);
        ui_event_handler(2, 0);
    }
    if (flags & 1) {
        if (call_setup_sel_index < 6)
            ui_state_set(call_setup_sel_index + 0x33 - 1);
        else
            ui_state_set(0x0c);
        cause = 0x16;
        ui_event_handler(8, cause);
        if (call_phase == 0x10) {
            ui_input_tasks_block();
            cur_tcb_clear_flags6(0x40);
            call_phase_epilogue();
        }
    }
    if (flags & 8) {
        switch (ui_key_result_code) {
        case 0:
            ui_state_set(0x2f);
            ui_event_handler(8, 0xff);
            break;
        case 1:
            ui_state_set(0x44);
            ui_event_handler(8, 0xff);
            break;
        }
    }
    if (flags & 4) {
        ui_slot_ctl(1, 0, 0);
        speech_prompt_state_reset();
        task_signal(TASK_UI_CALL_INPUT, 0x1000);
    }
}

void ui_post_result_to_task10(uint8_t r)
{
    ui_key_result_code = r;
    task_signal_grp(TASK_UI_CALL_SCREEN, 0x200);
}

void ui_key_event_c00d_18_hdlr(void)
{
    uint8_t shown = 0;
    if (!(event_grp23.w & 0x18))
        return;
    if ((event_grp23.w & 8) && (event_grp23.w & 0x10)) {
        ui_msg_request(0x02, 0xfc);
        ui_state_set(0x38);
    } else if (event_grp23.w & 8) {
        if (ui_dial_flag0_test()) {
            ui_state_set_ex(0x21, 2);
            shown = 1;
        } else
            ui_state_set_ex(0x21, 2);
    } else {
        ui_msg_request(0x02, 0xfc);
        if (call_class_a.flags & 0x40)
            ui_state_set(0x2f);
        else if (ui_dial_flag0_test()) {
            ui_state_set_ex(0x1b, 2);
            shown = 1;
        } else
            ui_state_set(0x1b);
    }
    if (!shown)
        ui_event_handler(0x11, 0);
}
