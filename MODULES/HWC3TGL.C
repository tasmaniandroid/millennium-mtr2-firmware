/* HWC3TGL.C -- Port C3 bit1 toggle.
 * Window 4e, logical 7581-75B3; 1 C function(s).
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
#include "PCHANST.H"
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
#include "PCHAN.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "Z180.H"


#include <STRING.H>


#include "CPUZ180.H"
#include "PCHBMAIN.H"





















/* ---- functions this module calls ---- */
extern void desc_pool_release(uint8_t cls, uint32_t *p);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void event_log_post(uint8_t a, uint8_t b, uint8_t c, void *d);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void io_port_store_byte(uint16_t a, uint16_t b);
extern void pchan_b_close_link(void);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
void portc3_toggle_bit1(void);

void portc3_toggle_bit1(void)
{
    if (card_async_event_flag == 1) {
        card_c3_shadow |= 2;
        card_async_event_flag = 0;
    } else {
        card_c3_shadow &= 0xfd;
        card_async_event_flag = 1;
    }
    io_port_store_byte(0xc3, card_c3_shadow);
}
