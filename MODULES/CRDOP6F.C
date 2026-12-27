/* CRDOP6F.C -- Card op complete callbacks and bit-position reset (bank 6F). Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * 3 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"

#define REPLY_COPY_B1(req) _asm(_HL = ((req) + 1), "\tex\tde,hl", "\tld\thl,(_card_op_reply_buf)", "\tld\ta,(de)", "\tld\t(hl),a")

#define Q_P1P2(req)  (*(uint16_t *)((req) + 5 + 1 + 1))

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CARDIO.H"
#include "CRDATR.H"
#include "CRDCMD.H"
#include "CRDOP6F.H"

/* ---- functions this module calls ---- */
extern void card_set_rate_table_ptr(struct card_slot *s, uint8_t idx);
extern uint16_t  swap_byte_pair();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
void card_op_complete_b6f(void);
uint8_t card_call_op_cb_27c_d(uint8_t *s, uint16_t other);
void card_op_reset_bitpos_b6f(void);

void card_op_complete_b6f(void)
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
