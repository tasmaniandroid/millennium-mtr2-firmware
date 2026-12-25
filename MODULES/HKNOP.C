/* HKNOP.C -- No-op hook stub; default hook table init (ROM-pinned object: its declaration order is fixed). Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 03, logical 5546-5586; 1 C function(s), 1 assembly routine(s).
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










/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void hook_noop_stub(void);

/* hook_table_init_default (03:5546) -- hand assembly, ASM\HKNOP.ASI */
#asm
	.cseg
	.include	"ASM\HKNOP.ASI"
#endasm

void hook_noop_stub(void) { }
