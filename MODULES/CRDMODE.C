/* CRDMODE.C -- Bank-5D mode action (0x73f8); card op stub ff06 (0x73f4). Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 5d, logical 73F4-7473; 2 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void card_reply_status(uint16_t v);
extern void card_slot_reply_build(uint8_t *p, uint16_t v);

#include "TCB.H"
#include "SLOTTAB.H"
#include "REC33.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "PCHANREC.H"
#include "NCCRING.H"
#include "NCCQUEUE.H"
#include "DESCBLK.H"
#include "CARDTYPS.H"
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
#include "HW.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "Z180.H"
#include "CARDIO.H"
#include "CRDATR.H"











#pragma pack(push, 1)

struct card_req { uint8_t id, ins, mode; uint16_t len; uint8_t data[5]; };

#pragma pack(pop)




/* ---- functions this module calls ---- */


/* ---- functions defined in this module ---- */
uint16_t card_op_cb_return_pending_b(void);
uint8_t card_mode_action_by_flags(uint8_t *arg1, uint16_t arg2);

uint16_t card_op_cb_return_pending_b(void) { return SW_PENDING; }

uint8_t card_mode_action_by_flags(uint8_t *arg1, uint16_t arg2)
{
    if (arg2 & 1) {
        card_slot_reply_build(arg1 + 0x170, 0xff00);
    } else if (arg2 & 4) {
        card_reply_status(SW_REPLY_BUSY);
    } else if (arg2 & 8) {
        card_reply_status(SW_NOT_READY);
    } else {
        return 0;
    }
    card_set_rate_table_ptr(&card_op_status_slot.f, 1);
    *(uint16_t *)0x8f45 = 0x7641;
    return 0;
}
