/* SATINC.C -- Saturating u8/u16/u32 increments.
 * Window 72, logical 6DC0-6E56; 3 C function(s).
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
#include "NVSTORE.H"
#include "GLOBALS.H"
#include "SATINC.H"




#include <STRING.H>



#undef rhw_hdr

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void u8_inc_saturate(uint8_t *p);
void u16_inc_saturate(uint16_t *p);
void u32_inc_saturate(uint32_t *p);

void u8_inc_saturate(uint8_t *p)
{
    if (*p < 0xff)
        *p = *p + 1;
}

void u16_inc_saturate(uint16_t *p)
{
    if (*p < 0xffff)
        *p = *p + 1;
}

void u32_inc_saturate(uint32_t *p)
{
    if (*p < 0xffffffffUL)
        *p = *p + 1;
}
