/* DIGBPACK.C -- Digit buffer pack, pack-if-ready, enter alt-dial digits. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 3c, logical 6B8E-6C3F; 3 C function(s).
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
#include "DIGBPACK.H"
#include "DIGBUF.H"












#undef SUB






























/* ---- functions this module calls ---- */
extern uint8_t cdr_pending_bank_busy(uint8_t bank);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
void digit_buf_pack(void);
void digit_buf_pack_if_ready(void);
void call_enter_alt_dial_digits(void);

void digit_buf_pack(void)
{
    uint8_t i, j;
    uint8_t tmp[4];

    i = 0;
    while (call_card_digits_out[i] != 0) {
        i++;
        if (i >= 0x14)
            return;
    }
    digit_quad_copy_by_mode(tmp, call_alt_digit_src);
    for (j = 0; j < 4; j++)
        call_card_digits_out[i++] = tmp[j];
    call_card_digits_out[i] = 0;
}

void digit_buf_pack_if_ready(void)
{
    if (!digit_buf_populated_check()) {
        if (alt_digit_mode_flag) {
            if (*(uint32_t *)call_alt_digit_src)
                digit_buf_pack();
        }
    }
}

void call_enter_alt_dial_digits(void)
{
    if (digit_buf_populated_check()) dial_valid_flag_9476 = 8;
    else dial_valid_flag_9476 = 9;
    call_state = 0x0b;
}
