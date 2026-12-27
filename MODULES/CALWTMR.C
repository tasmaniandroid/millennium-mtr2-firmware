/* CALWTMR.C -- Gap block at 0x7944 and wait-timer 9462/12 signal.
 * 2 C function(s).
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
#include "CALWTMR.H"
#include "KIPC.H"
#include "RATTARIF.H"
#include "UISLOT.H"

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void speech_prompt_reset_on_wait(void);
void call_wait_tmr_poll_tariff(void);

void speech_prompt_reset_on_wait(void) { speech_prompt_state_reset(); }

void call_wait_tmr_poll_tariff(void)
{
    uint8_t r;
    if (call_sub_state == 0x13) {
        r = 0;
        while (call_charge_step_acc.sl <= 0 && !(ui_prompt_mode_flags & 0x20)) {
            tariff_table_fsm_step(0x84);
            r = 1;
        }
        if (r) {
            ui_prompt_mode_flags |= 0x80;
            task_signal(TASK_UI_CALL_EVENT, 0x80);
        }
    }
}
