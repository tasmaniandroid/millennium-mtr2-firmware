/* DLASCHED.C -- DLA schedule request.
 * Window 24, logical 624C-625E; 1 C function(s).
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
#include "KIPC.H"
#include "NCCSESS.H"







#undef diag_inc_thunk

#define diag_inc_thunk(a) ncc_diag_inc((uint16_t *)(uintptr_t)(a))




/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void dla_schedule_request(void);

void dla_schedule_request(void)
{
    hook_count_flags_b9c7 = 5;
    task_signal(8, 2);
}
