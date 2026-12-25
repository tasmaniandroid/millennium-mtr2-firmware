/* CRDOPRST.C -- Card op state reset: ready check, wrapper, rec12 table (bank 6F). Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 6f, logical 59F2-5A6E; 2 C function(s).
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



#include <STRING.H>







#include "CPUZ180.H"
#include "CRDOP6F.H"
#include "CRDOPRST.H"

#define REPLY_COPY_B1(req) _asm(_HL = ((req) + 1), "\tex\tde,hl", "\tld\thl,(_card_op_reply_buf)", "\tld\ta,(de)", "\tld\t(hl),a")



#define Q_P1P2(req)  (*(uint16_t *)((req) + 5 + 1 + 1))






/* ---- functions this module calls ---- */
extern uint16_t  swap_byte_pair();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
void card_op_state_reset_ready(void);
void card_op_state_reset_wrapper(void);

void card_op_state_reset_ready(void)
{
    card_op_reset_bitpos_b6f();
    card_prog_ticks = 1;
}

void card_op_state_reset_wrapper(void) { card_op_reset_bitpos_b6f(); }

/* b6f_rec12_tbl_59ff @ 6f:59ff-5a5f: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const struct b6f_rec12 b6f_rec12_tbl_59ff[8] = {
    { { 0x94, 0x78, 0x40, 0x41, 0x60, 0x00, 0x00, 0x00, 0x00 }, { 0x26, 0x82, 0xd4 } },
    { { 0x94, 0x78, 0x40, 0x41, 0x60, 0x00, 0x00, 0x00, 0x00 }, { 0x91, 0xc4, 0x52 } },
    { { 0x94, 0x78, 0x40, 0x41, 0x60, 0x00, 0x00, 0x00, 0x00 }, { 0x34, 0x19, 0x18 } },
    { { 0x94, 0x78, 0x40, 0x41, 0x60, 0x00, 0x00, 0x00, 0x00 }, { 0x59, 0x36, 0xa4 } },
    { { 0x94, 0x78, 0x40, 0x41, 0x60, 0x00, 0x00, 0x00, 0x00 }, { 0x42, 0x9f, 0xf7 } },
    { { 0x94, 0x78, 0x40, 0x41, 0x60, 0x00, 0x00, 0x00, 0x00 }, { 0x67, 0x3b, 0x2d } },
    { { 0x94, 0x78, 0x40, 0x41, 0x60, 0x00, 0x00, 0x00, 0x00 }, { 0x83, 0x26, 0x8e } },
    { { 0x94, 0x78, 0x40, 0x41, 0x60, 0x00, 0x00, 0x00, 0x00 }, { 0x75, 0xa3, 0x41 } },
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* b6f_tail_5a5f @ 6f:5a5f-5a6f: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t b6f_tail_5a5f[16] = { 0xe1, 0x0c, 0x5f, 0x6a, 0xa7, 0xe2, 0x5c, 0x53, 0xd3, 0xf7, 0xe4, 0xfb, 0x10, 0xec, 0xb5, 0xec };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)
