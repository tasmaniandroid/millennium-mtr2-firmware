/* STBCL8FC.C -- Bank-54 stub: clears variable 0x8fc6 (clear_8fc6_stub).
 * Window 54, logical 7133-7137; 1 C function(s).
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
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"


#include <STRING.H>


#include "CPUZ180.H"
#include "STBCL8FC.H"







/* ---- functions this module calls ---- */
extern uint8_t timer_slot_start(uint8_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t e, uint32_t *f);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
void clear_8fc6_stub(void);

void clear_8fc6_stub(void) { *(unsigned char *)0x8fc6 = 0; }
