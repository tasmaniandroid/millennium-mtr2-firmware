/* UTLFMT32.C -- Small bank-00 helpers: gap block and u32 decimal formatter.
 * Window 00, logical 6403-67EC; 1 C function(s), 1 assembly routine(s).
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
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void * memset();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
uint8_t fmt_u32_to_decimal_buf(uint8_t *dst, uint8_t outlen, int32_t val, uint8_t flags, uint8_t minw, uint8_t prec);

/* delay_loop_hl (00:6403): ROM: 00:6403 (was b00_gap_6403) -- hand assembly, ASM\UTLFMT32.ASI */
#asm
	.cseg
	.include	"ASM\UTLFMT32.ASI"
#endasm

uint8_t fmt_u32_to_decimal_buf(uint8_t *dst, uint8_t outlen, int32_t val, uint8_t flags, uint8_t minw, uint8_t prec)
{
    uint32_t T;
    uint8_t buf[14];
    uint8_t pos;
    uint8_t *q;
    uint8_t n;
    uint8_t b17;
    uint8_t b18;
    uint8_t fill;
    ldiv_t2 r;

    T = val;
    pos = 14;
    fill = (flags & 2) ? 0x30 : 0;
    memset(buf, fill, pos);
    if (val < 0)
        T = -T;
    if (T != 0)
        buf[--pos] = fill + (uint8_t)(T % 10);
    val = T / 10;
    while (0 < val && 0 < pos) {
        r = ldiv(val, 10);
        val = r.quot;
        buf[--pos] = (uint8_t)r.rem + fill;
    }
    n = 14 - pos;
    if (flags & 2) {
        while (n < minw)
            n++;
        if (prec != 0) {
            while (n <= prec)
                n++;
            memcpy(buf, buf + 1, 14 - prec);
            q = &buf[13 - prec];
            *q = 0x2e;
            n++;
        }
        if (flags & 0x10) {
            if (prec != 0) {
                b17 = n - (prec + 1);
                q = q - 4;
            } else {
                b17 = n;
                q = buf + 10;
            }
            while (b17 > 3) {
                memcpy(buf, buf + 1, q - buf);
                *q = 0x2c;
                q = q - 4;
                b17 = b17 - 3;
                n++;
            }
        }
        b18 = n;
    } else if (flags & 4) {
        uint8_t *p2;
        b18 = n;
        b17 = n = (n + 1) >> 1;
        p2 = q = buf + 13;
        while (b17--) {
            if (flags & 8) {
                if (*p2 == 0)
                    *p2 = 0x0a;
                if (*(p2 - 1) == 0)
                    *(p2 - 1) = 0x0a;
            }
            *q = (*(p2 - 1) << 4) | *p2;
            q--;
            p2 -= 2;
        }
    }
    pos = 14 - n;
    if (n > outlen)
        n = outlen;
    if ((flags & 0x22) == 0x22)
        fill = 0x20;
    if (flags & 1) {
        memset(dst, fill, outlen);
        memcpy(dst, buf + pos, n);
    } else {
        memset(dst, fill, outlen);
        memcpy(dst + (uint8_t)(outlen - n), buf + pos, n);
    }
    return b18;
}
