/* EVTMORE.C -- Event need-more check. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 2a, logical 6B3F-6B6E; 1 C function(s).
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
#include "EVTMORE.H"
#include "KSCHED.H"





/* ---- functions this module calls ---- */
extern void periph_txq_put_char(uint8_t code);

/* ---- functions defined in this module ---- */
void event_need_more(void);

void event_need_more(void)
{
    extern void context_push(uint8_t task, uint16_t events, uint8_t arg);
    periph_txq_put_char(0x2d);
    periph_txq_put_char(0x36);
    periph_txq_put_char(0x40);
    context_push(0x10, 8, 0);                 /* 032a(0x10, 8, 0) */
    call_state = 3;                            /* ld a,3; ld (952a),a -- A=3 is the store, not a return */
}
