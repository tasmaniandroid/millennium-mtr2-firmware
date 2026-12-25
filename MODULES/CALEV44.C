/* CALEV44.C -- Call event codes 44/46 by 9xxx.
 * Window 2d, logical 6B94-6C13; 1 C function(s).
 */
#include "TYPES.H"
#include "TIMERREQ.H"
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
#include "PERIPH.H"
#include "AUXDEV.H"
#include "PERTXQ.H"





/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void call_evcode_44_46_by_arg(uint8_t x);

void call_evcode_44_46_by_arg(uint8_t x)
{
    if ((call_phase == 3 || call_phase == 0x10) && !(call_flags_a & 1) && !(ui_prompt_mode_flags & 0x10)) {
        if (x == 2) periph_txq_put_char(0x46); else periph_txq_put_char(0x45);
    } else {
        if (x == 2) periph_txq_put_char(0x44); else periph_txq_put_char(0x42);
    }
    if ((call_route_hdr.call_state_9445 & 0x0f) != 8 && (call_route_hdr.call_state_9445 & 0x0f) != 0x0f && (call_route_hdr.dial_byte_9444 & 0x80) != 0x80)
        call_task26_tmr_or_cleanup();
}
