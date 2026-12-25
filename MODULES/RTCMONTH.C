/* RTCMONTH.C -- Month abbreviation copy.
 * Window 06, logical 5B78-5C5C; 1 C function(s).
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
#include "EEPROM.H"
#include "GLOBALS.H"
#include "Z180.H"
#include "FARFETCH.H"






#include <STRING.H>

struct ptab;








struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };




/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
uint8_t month_abbrev_copy(uint8_t *dst, uint8_t n, uint8_t x);

uint8_t month_abbrev_copy(uint8_t *dst, uint8_t n, uint8_t x)
{
    uint8_t buf[20];
    uint8_t *q;
    uint8_t *p;
    p = month_abbrev_tbl;
    dst[4] = 0;
    if (n == 0 || n > 12) {
        memset(dst, 0x20, 3);
        return 0;
    }
    if (--n > 5) {
        p++;
        n -= 6;
    }
    far_lang_msg_rows_fetch(buf, p, x, 1);
    q = buf + (uint8_t)(n * 3);
    dst[0] = *q++;
    dst[1] = *q++;
    dst[2] = *q++;
    return 1;
}
