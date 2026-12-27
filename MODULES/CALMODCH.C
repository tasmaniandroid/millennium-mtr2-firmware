/* CALMODCH.C -- Call mode change by b49d; call mode 8f6e bit2 set/disable. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * 3 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "DIALTYPE.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CALCLTBL.H"
#include "CALGATE.H"
#include "CALMODCH.H"
#include "DLAHAND.H"
#include "LINEND.H"
#include "LRCSTATE.H"
#include "UIDISP.H"
#include "UISLOT.H"
/* prototypes from KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_flags4_locked(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */

/* ---- functions this module calls ---- */
extern void task_block(uint8_t t);

/* ---- functions defined in this module ---- */
void call_mode_set_bit2_dispatch(void);
void call_mode_chg_by_new_mode(uint8_t x);
void call_mode_clear_bit2_revert(void);

void call_mode_set_bit2_dispatch(void)
{
    if (ui_prompt_mode_flags & 4)
        return;
    ui_prompt_mode_flags |= 4;
    if (call_input_mode == 2) {
        ui_state_set(0x3c);
        ui_slot_ctl_post_0x11(5);
        return;
    }
    if (ui_prompt_mode_flags & 2) {
        call_record_publish();
        task_signal(TASK_DLA, 0x200);
        task_set_flags(TASK_CALL_UI_EVENTS, 1, task1c_flags_arg);
        task_signal(TASK_UI_CALL_EVENT, 0x200);
        task_signal(TASK_UI_CALL_INPUT, 0x200);
        task_signal(TASK_UI_CALL_SCREEN, 0x2000);
        line_event_notify(1);
    } else {
        task_signal(TASK_CALL_UI_EVENTS, 1);
    }
}

void call_mode_chg_by_new_mode(uint8_t x)
{
    if (craft_session_active != 1 || !(call_flags_a & 0x10))
        return;
    x &= 0xf0;
    if (!(ui_prompt_mode_flags & 2) || (call_class_a.type & 0x0f) == 8)
        return;
    if ((call_mode_param_b49d[0] & 0xf0) == x)
        return;
    if (x == 0x40 && !(ui_prompt_mode_flags & 4))
        return;

    if (slot_find_first_active())                       /* 403c */
        call_phase = 0x10;
    else if (x == 0x30)
        call_phase = 3;
    call_record_publish();                           /* 3af6 */
    if (ncc_call_req_cur.w == 0x0200 && (ncc_tx_build_flags & 2))
        dla_handoff_try_idle_check(1);
    task_clear_flags4_locked(TASK_CALL_UI_EVENTS, 1);        /* 0776(0x1c, 1) */
    call_sub_state = 0;          /* explicit stores preserve source order: SC180 was */
    cardslot_waitcard_timer = 0;          /* aggregate-scheduling the named-global pair; 9462 then 90ef == ROM */
    ui_prompt_mode_flags &= (uint16_t)~4;
    call_charge_pending = 0;
    call_mode_set_bit2_dispatch();
    if (call_phase == 0x10) {
        ui_prompt_mode_flags &= 0xcfff;
        call_gate_dispatch_check(1);                      /* 3be0 */
    }
    return;
}

void call_mode_clear_bit2_revert(void)
{
    if ((ui_prompt_mode_flags & 4) && !(ui_prompt_mode_flags & 0x1000)) {
        dla_handoff_try_idle_check(1);
        task_clear_flags(TASK_CALL_UI_EVENTS, 1);
        task_block(TASK_CALL_UI_EVENTS);
        task_clear_flags4_locked(TASK_CALL_UI_EVENTS, 1);
        ui_prompt_mode_flags &= ~4;
        call_sub_state = 0;
    }
}
