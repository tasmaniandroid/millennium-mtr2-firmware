/* CRDOP6C.C -- Card op poll/reset callbacks (bank 6C).
 * Window 6c, logical 788A-794A; 5 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_card_op_poll
	.public	_card_op_reset_wrapper
	.public	_card_op_reset_bitpos
	.public	_card_op_reset_prog_ticks_1
#endasm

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
#include "PROMPT.H"
#include "GLOBALS.H"
#include "Z180.H"



#include "CPUZ180.H"
#include "CARDIO.H"
#include "CRDATR.H"
#include "CRDCMD.H"
#include "CRDOP6C.H"
#include "CRDT1.H"










#include <STRING.H>







#define REPLY_COPY_B1(req) _asm(_HL = ((req) + 1), "\tex\tde,hl", "\tld\thl,(_card_op_reply_buf)", "\tld\ta,(de)", "\tld\t(hl),a")



#define Q_P1P2(req)  (*(uint16_t *)((req) + 5 + 1 + 1))









#pragma pack(push, 1)

struct card_req { uint8_t id, ins, mode; uint16_t len; uint8_t data[5]; };

#pragma pack(pop)




#undef card_t1_send_r_block

/* ---- functions this module calls ---- */
extern uint16_t  swap_byte_pair();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
void card_op_poll(void);
uint8_t card_call_op_cb_27c_b_b6c(struct card_slot *s, uint16_t other);
void card_op_reset_bitpos(void);
void card_op_reset_prog_ticks_1(void);
void card_op_reset_wrapper(void);

void card_op_poll(void)
{
    uint16_t r;
    if (card_op_pending == 0)
        return;
    switch (r = ((uint16_t (*)(void))(uintptr_t)card_op_pending)()) {  /* keep result in HL across the store */
    case 0xff00:
        card_set_rate_table_ptr((struct card_slot *)card_op_status_slot.raw, 4);
        *(uint16_t *)(uintptr_t)0x8f45 = 0;
        break;
    case SW_PENDING:
        break;
    default:
        card_reply_status(r);
        card_set_rate_table_ptr((struct card_slot *)card_op_status_slot.raw, 4);
        *(uint16_t *)(uintptr_t)0x8f45 = 0;
        break;
    }
}

uint8_t card_call_op_cb_27c_b_b6c(struct card_slot *s, uint16_t other)
{ if (s->op_cb.w) ((void (*)(struct card_slot *, uint16_t))s->op_cb.w)(s, other); return 0; }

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
