/* CALMSGAP.C -- Call message append control char.
 * Window 54, logical 62F2-637F; 1 C function(s).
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
#include "CALMSGAP.H"







/* ---- functions this module calls ---- */
extern uint8_t timer_slot_start(uint8_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t e, uint32_t *f);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
void call_msg_append_ctl_char(void);

void call_msg_append_ctl_char(void)
{
    uint8_t i;
    uint8_t sel;
    uint8_t ch;

    i = 0;
    sel = card_type_tbl.m54_rec[card_type_idx].in.f & 0x0f;
    while (((uint8_t *)&call_msg_digit_buf)[i] != 0)
        i++;
    if (i >= 0x19)
        sel = 0;
    switch (sel) {
    case 0: ch = 0; break;
    case 1: ch = 0x0c; break;
    case 3: ch = 0x0b; break;
    default: ch = 0; break;
    }
    strncat((char *)(uint8_t *)&call_msg_digit_buf, (char *)&ch, 1);
}
