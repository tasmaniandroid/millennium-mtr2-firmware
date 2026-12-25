/* STBRET03.C -- Bank-03 return-value stub functions (ret / ret0).
 * Window 03, logical 6009-6025; 3 C function(s).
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
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "NCC.H"
#include "UI.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "Z180.H"
#include "STBRET03.H"










/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void bank03_stub_ret_6009(void);
uint16_t bank03_stub_ret0_600a(uint16_t param_1);
uint16_t bank03_stub_ret0_6018(uint16_t param_1);

/* extra public names on the next item's entry (the ROM has one veneer per name) */
#asm
_hook_noop_at_hw_init::
_hook_noop_isr_asci_tail::
_hook_noop_isr_dtmf_poll::
#endasm

void bank03_stub_ret_6009(void) { }

uint16_t bank03_stub_ret0_600a(uint16_t param_1)

{
  return 0;
}

uint16_t bank03_stub_ret0_6018(uint16_t param_1)

{
  return 0;
}
