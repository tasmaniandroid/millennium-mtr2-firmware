/* RTCCMP.C -- Wrap-aware u32 compare for RTC values (rtc_u32_compare_wrap).
 * Window 00, logical 50BF-5108; 1 C function(s).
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
#include "DT6.H"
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
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "Z180.H"









#include "CPUZ180.H"
#include "RTCCAL.H"












/* ---- functions this module calls ---- */
uint8_t date_leap_year_offset(uint8_t year);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void desc_stamp_now(uint32_t *out);

/* ---- functions defined in this module ---- */
uint32_t rtc_u32_compare_wrap(uint32_t *stamp);

uint32_t rtc_u32_compare_wrap(uint32_t *stamp)
{
    uint32_t t;
    desc_stamp_now(&t);
    t = t - *stamp;
    return t;
}
