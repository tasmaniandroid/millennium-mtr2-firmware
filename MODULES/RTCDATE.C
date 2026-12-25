/* RTCDATE.C -- Warm-jump DLA, gap, RTC date compare and date-to-struct read.
 * Window 72, logical 6C17-6DBF; 4 C function(s), 1 assembly routine(s).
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




#include <STRING.H>



#undef rhw_hdr

/* ---- functions this module calls ---- */
extern uint8_t  rtc_epoch_to_datetime();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
void periph_empty_stub_e(void);
uint8_t date_compare_vs_rtc_a(const uint16_t *d);
uint8_t date_compare_vs_rtc_b(const uint16_t *d);
uint8_t rtc_read_date_to_struct(struct w72_date *p);

/* dla_warm_jump (72:6c17) -- hand assembly, ASM\RTCDATE.ASI */
#asm
	.cseg
	.include	"ASM\RTCDATE.ASI"
#endasm

void periph_empty_stub_e(void) { }

uint8_t date_compare_vs_rtc_a(const uint16_t *d)   /* 6c35 */
{
    uint8_t r = 1;
    uint16_t y = rtc_date_time_bytes.raw[0] + 1900;
    if (*d > y
        || (*d == y && ((const uint8_t *)d)[2] > rtc_date_time_bytes.raw[1])
        || (*d == y && ((const uint8_t *)d)[2] == rtc_date_time_bytes.raw[1] && ((const uint8_t *)d)[3] >= rtc_date_time_bytes.raw[2]))
        r = 0;
    return r;
}

uint8_t date_compare_vs_rtc_b(const uint16_t *d)
{
    uint8_t r = 1;
    uint16_t y = rtc_date_time_bytes.raw[0] + 1900;
    if (*d > y
        || (*d == y && ((const uint8_t *)d)[2] > rtc_date_time_bytes.raw[1])
        || (*d == y && ((const uint8_t *)d)[2] == rtc_date_time_bytes.raw[1] && ((const uint8_t *)d)[3] > rtc_date_time_bytes.raw[2]))
        r = 0;
    return r;
}

uint8_t rtc_read_date_to_struct(struct w72_date *p)
{
    uint8_t buf[6];
    uint8_t st;
    st = rtc_epoch_to_datetime((uint32_t *)&dl_schedule_timer_arg, buf);
    p->year = buf[0] + 0x076c;
    memcpy(p->f, &buf[1], 5);
    return st;
}
