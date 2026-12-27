/* ALTDLFIN.C -- Alternate dial finish to state 64.
 * 1 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CALL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

#include "ALMLOG.H"
#include "ALTDLFIN.H"
#include "AUXSTAGE.H"
#include "CDRSUM.H"
#include "KIPC.H"

/* ---- functions this module calls ---- */
extern uint8_t cdr_pending_bank_busy(uint8_t bank);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void periph_txq_put_char(uint8_t c);

/* ---- functions defined in this module ---- */
void alt_dial_finish_to_state_64(void);

void alt_dial_finish_to_state_64(void)
{
    call_dial_end_codes_post();
    periph_txq_put_char(0x42);
    call_flags_a &= 0xfb;
    dial_valid_flag_9476 = 0;
    call_state = 0x64;
    if (ui_dial_flag0_test())
        ui_dial_flags |= 0x40;
    task_clear_flags(TASK_CALL_STATE, 1);
    task_signal(TASK_UI_CALL_SCREEN, 0x400);
    task_signal(TASK_RATE_MSG, 0x10);
}
