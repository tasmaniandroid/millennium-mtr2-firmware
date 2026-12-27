/* CALDIGCP.C -- Route digit copy and teardown task-slot clear; call teardown then idle state. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * 3 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CALCLTBL.H"
#include "CALDIGCP.H"
#include "CALSTATE.H"
#include "KIPC.H"
#include "UISLOT.H"
#include "UISTATE.H"

#include <STRING.H>

/* ---- functions this module calls ---- */
extern void packed_digits_append_bcd(uint8_t *d, uint8_t *s, uint16_t n);

/* ---- functions defined in this module ---- */
uint8_t call_route_copy_digits(void);
void call_teardown_clr_tsk_slots(void);
void call_teardown_idle_state(void);

uint8_t call_route_copy_digits(void)
{
    uint16_t v;
    memset(&v, 0xee, 2);
    if (call_dial_record_type_flag == 1)
        packed_digits_append_bcd(&v, &dial_digit_buf[3], 4);
    else
        packed_digits_append_bcd(&v, &dial_digit_buf[2], 3);
    return call_class_table_scan(v);
}

void call_teardown_clr_tsk_slots(void)
{
    task_flags_reset_clr_slots(TASK_DTMF_SESS);
    task_flags_reset_clr_slots(TASK_UI_CALL_SCREEN);
    task_flags_reset_clr_slots(TASK_UI_CALL_EVENT);
    task_flags_reset_clr_slots(TASK_UI_INPUT);
    task_flags_reset_clr_slots(TASK_UI_CALL_INPUT);
    task_flags_reset_clr_slots(TASK_CALL_STATE);
    task_flags_reset_clr_slots(TASK_CALL_UI_EVENTS);
    task_flags_reset_clr_slots(TASK_CALL_TONE);
    task_flags_reset_clr_slots(TASK_UI);
    task_evt_clear_locked(TASK_DTMF_EVENT);
    task_flags_reset_clr_slots(TASK_RATE_MSG);
    task_flags_reset_clr_slots(TASK_CALL_STATE_EVENT);
    speech_prompt_state_reset();
    dtmf_event_code = 0;
    dtmf_event_flags = 0;
    call_charge_commit_state = 0;
    dla_handoff_flags &= 0xfa;
    if (swipe_sensor_any)
        dla_handoff_flags |= 0x10;
    ui_screen_id = 0;
    sess_state = 0;
    call_sub_state = 0;
    call_state = 0;
}

void call_teardown_idle_state(void)
{
    call_teardown_clr_tsk_slots();
    ui_screen_reset_to_1();
    if (craft_session_active == 0) {
        call_state = 1;
        call_event_dispatch_switch(1);
    } else {
        call_state = 0;
        call_reset_to_idle();
    }
}
