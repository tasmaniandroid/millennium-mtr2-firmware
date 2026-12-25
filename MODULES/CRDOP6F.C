/* CRDOP6F.C -- Card op complete callbacks and bit-position reset (bank 6F). Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 6f, logical 593E-59F1; 3 C function(s).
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
#include "CARDIO.H"
#include "CRDATR.H"
#include "CRDCMD.H"
#include "CRDOP6F.H"

#define REPLY_COPY_B1(req) _asm(_HL = ((req) + 1), "\tex\tde,hl", "\tld\thl,(_card_op_reply_buf)", "\tld\ta,(de)", "\tld\t(hl),a")



#define Q_P1P2(req)  (*(uint16_t *)((req) + 5 + 1 + 1))




/* ---- functions this module calls ---- */
extern void card_set_rate_table_ptr(struct card_slot *s, uint8_t idx);
extern uint16_t  swap_byte_pair();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
void card_op_complete(void);
uint8_t card_call_op_cb_27c_d(uint8_t *s, uint16_t other);
void card_op_reset_bitpos_b6f(void);

void card_op_complete(void)
{
    uint16_t rv;

    if (card_op_pending) {
        switch (rv = ((uint16_t (*)(void))card_op_pending)()) {
        case 0xff00:
            card_set_rate_table_ptr(&card_op_status_slot.f, 4);
            card_op_status_slot.f.op_cb.fn = 0;
            break;
        default:
            card_reply_status(rv);
            card_set_rate_table_ptr(&card_op_status_slot.f, 4);
            card_op_status_slot.f.op_cb.fn = 0;
            break;
        case SW_PENDING:
            break;
        }
    }
}

uint8_t card_call_op_cb_27c_d(uint8_t *s, uint16_t other)
{
    if (*(uint16_t *)(s + 0x27c))
        ((void (*)(uint8_t *, uint16_t))(*(uint16_t *)(s + 0x27c)))(s, other);
    return 0;
}

void card_op_reset_bitpos_b6f(void)
{
    card_op_pending = 0;
    card_bit_pos = 0xffff;
}
