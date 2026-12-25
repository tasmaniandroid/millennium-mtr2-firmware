/* HWP40B3.C -- Port 40 bit3 clear.
 * Window 24, logical 679D-67BB; 1 C function(s).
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
#include "PROMPT.H"
#include "BUFRING.H"
#include "KTIME.H"
#include "NCCSESS.H"
#include "SPCITC.H"







#undef diag_inc_thunk

#define diag_inc_thunk(a) ncc_diag_inc((uint16_t *)(uintptr_t)(a))




/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void p40_clear_bit3(void);

void p40_clear_bit3(void)
{
    itc_disable_int0();
    irq_disable();
    io_port_store_byte(0x40, port40_out_shadow &= 0xf7);
    crit_exit_keep_ix();
}
