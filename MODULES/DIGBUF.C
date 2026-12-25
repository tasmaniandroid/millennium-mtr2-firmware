/* DIGBUF.C -- Digit buffer: quad copy, populated check. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 3c, logical 6B13-6B8D; 2 C function(s).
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
#include "CDRSUM.H"
#include "DIGBUF.H"





#define C72_MODE_C655 (alt_digit_mode_flag)    /* c655 */







#undef SUB






























/* ---- functions this module calls ---- */
extern uint8_t cdr_pending_bank_busy(uint8_t bank);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
void digit_quad_copy_by_mode(uint8_t *d8, const uint8_t *s8);
uint8_t digit_buf_populated_check(void);

void digit_quad_copy_by_mode(uint8_t *d8, const uint8_t *s8)
{
    if (C72_MODE_C655 == 2) {
        *(uint16_t *)d8 = *(uint16_t *)(s8 + 2);
        *(uint16_t *)(d8 + 2) = *(uint16_t *)s8;
    } else {
        *(uint32_t *)d8 = *(uint32_t *)s8;
    }
}

uint8_t digit_buf_populated_check(void)
{
    return (alt_digit_mode_flag && alt_digit_timer_ticks && *(uint32_t *)call_alt_digit_src) ? 1 : 0;
}
