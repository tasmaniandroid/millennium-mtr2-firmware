/* CALWTMR.C -- Gap block at 0x7944 and wait-timer 9462/12 signal.
 * Window 2a, logical 7944-79AA; 2 C function(s).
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
#include "UI.H"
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
    if (call_sub_state == 0x12) {
        r = 0;
        while (call_charge_step_acc.sl <= 0 && !(ui_prompt_mode_flags & 0x20)) {
            tariff_table_fsm_step(0x84);
            r = 1;
        }
        if (r) {
            ui_prompt_mode_flags |= 0x80;
            task_signal(0x1a, 0x80);
        }
    }
}
