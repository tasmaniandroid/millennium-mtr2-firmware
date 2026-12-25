/* CALCLIDX.C -- Call class index get.
 * Window 3c, logical 5F4A-5F89; 1 C function(s).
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
#include "DT6.H"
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
#include "PERIPH.H"
#include "CDR.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"





#include "CPUZ180.H"
#include "CALCLIDX.H"
#include "CDRSUM.H"


#define C72_FLAGS_A829 (ring_flags_a829)   /* a829: flags, bit5 = no class */

#define C72_ROUTE_942E (call_mode_sel_code)   /* 942e */

#define C72_CLSIDX_942B (call_mode_arg_942b)  /* 942b: call_mode_arg_942b */








#undef SUB






























/* ---- functions this module calls ---- */
extern uint8_t cdr_pending_bank_busy(uint8_t bank);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
void call_class_idx_get(uint8_t *out);

void call_class_idx_get(uint8_t *out)
{
    if (C72_FLAGS_A829 & 0x20)
        *out = 0;
    else if (C72_ROUTE_942E != 0xff && C72_CLSIDX_942B < 0x0c)
        *out = C72_CLSIDX_942B;
    else
        *out = 0x0b;
}
