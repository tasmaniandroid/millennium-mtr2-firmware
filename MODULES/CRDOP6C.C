/* CRDOP6C.C -- Card op poll/reset callbacks (bank 6C).
 * 3 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDTYPS.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

#include "CRDOP6C.H"
#include "PERMSG.H"

#define REPLY_COPY_B1(req) _asm(_HL = ((req) + 1), "\tex\tde,hl", "\tld\thl,(_card_op_reply_buf)", "\tld\ta,(de)", "\tld\t(hl),a")

#define Q_P1P2(req)  (*(uint16_t *)((req) + 5 + 1 + 1))

#pragma pack(push, 1)

struct card_req { uint8_t id, ins, mode; uint16_t len; uint8_t data[5]; };

#pragma pack(pop)

/* ---- functions this module calls ---- */
extern uint16_t swap_byte_pair(uint16_t v);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
void card_op_reset_bitpos(void);
void card_op_reset_prog_ticks_1(void);
void card_op_reset_wrapper(void);

void card_op_reset_bitpos(void)
{
    card_op_pending = 0;
    card_bit_pos = 0xffff;
}

void card_op_reset_prog_ticks_1(void)
{
    card_op_reset_bitpos();
    card_prog_ticks = 1;
}

void card_op_reset_wrapper(void)
{
    card_op_reset_bitpos();
}
