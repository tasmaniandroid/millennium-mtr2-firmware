/* CALENDCK.C -- Call end far-b03 check.
 * 2 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CALDIGCP.H"
#include "CALENDCK.H"
#include "CALEV44.H"
#include "HWP40B3.H"
#include "PERLINK.H"
#include "UITASK.H"

/* ---- functions this module calls ---- */
extern uint8_t get_install_mode(void);

/* ---- functions defined in this module ---- */
void call_end_periph_ph_teardown(uint8_t unused);
void ui_msg_request_4_a0_wrapper(void);

void call_end_periph_ph_teardown(uint8_t unused)

{
    if (ui_cardslot_flags.b.ncc_call_req_flags & 0x40) {
        call_phase_epilogue();
        if (get_install_mode() == 2 || get_install_mode() == 3) {
            periph_phase_request_push(3);
            periph_cmd_arg_dispatch(0x7a);
        }
    } else {
        call_phase_epilogue();
        if (get_install_mode() == 2 || get_install_mode() == 3) {
            periph_phase_request_push(3);
            periph_phase_request_push(2);
        }
    }
    call_teardown_clr_tsk_slots();
    ui_cancel_timer_1a();
}

void ui_msg_request_4_a0_wrapper(void) { ui_msg_request_4_a0(); }
