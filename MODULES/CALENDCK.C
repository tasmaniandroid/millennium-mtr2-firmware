/* CALENDCK.C -- Call end far-b03 check.
 * Window 2a, logical 78E3-793F; 1 C function(s).
 */
#include "TYPES.H"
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
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "PERIPH.H"
#include "UI.H"
#include "CALCDRPF.H"
#include "CALDIGCP.H"
#include "CALENDCK.H"
#include "PERLINK.H"
#include "UITASK.H"





/* ---- functions this module calls ---- */
extern uint8_t  get_install_mode();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
void call_end_periph_ph_teardown(uint8_t unused);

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
