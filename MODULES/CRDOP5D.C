/* CRDOP5D.C -- Card op callbacks: state clear variants, response set, verify, command dispatch f0, ret stubs.
 * Window 5d, logical 7640-7935; 15 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_card_op_nop_ret
	.public	_ret_stub_b5d_78a9
	.public	_card_cmd_dispatch_f0
	.public	_card_op_state_clear_far_b
	.public	_card_op_state_clear
	.public	_card_op_state_clear_far_a
	.public	_card_op_state_clr_alt_far_b
	.public	_card_op_state_clear_alt
	.public	_card_op_state_clr_alt_far_a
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
#include "GLOBALS.H"
#include "CDR.H"
#include "Z180.H"
#include "APDSEND.H"
#include "CARDIO.H"
#include "CRDATR.H"
#include "CRDCMD.H"
#include "CRDOP5D.H"
#include "KIPC.H"
#include "TRCRING.H"











#pragma pack(push, 1)

struct card_req { uint8_t id, ins, mode; uint16_t len; uint8_t data[5]; };

#pragma pack(pop)




/* ---- functions this module calls ---- */
extern void card_slot_reply_build(const void *msg, uint16_t sw);
extern void cmd_table_step_by_mode(uint16_t arg);

/* ---- functions defined in this module ---- */
void card_op_nop_ret(void);
uint8_t card_op_cb_stub_return_zero(uint16_t arg);
uint8_t card_call_op_cb_27c_b(struct card_slot *s, uint16_t other);
void card_op_state_clear(void);
void card_op_state_clear_far_a(void);
void card_op_state_clear_far_b(void);
uint16_t card_op_cb_return_pending(void);
uint8_t card_response_set_simple_bits(struct card_slot *s, uint16_t ev);
uint8_t card_slot_verify_response_set(struct card_slot *s, uint16_t ev);
uint16_t card_cmd_dispatch_f0(const struct card_req *req, uint8_t *reply);
void ret_stub_b5d_78a9(void);
uint8_t card_call_op_cb_27c_c(struct card_slot *s, uint16_t other);
void card_op_state_clear_alt(void);
void card_op_state_clr_alt_far_a(void);
void card_op_state_clr_alt_far_b(void);

void card_op_nop_ret(void) { }

uint8_t card_op_cb_stub_return_zero(uint16_t arg) { return 0; }

uint8_t card_call_op_cb_27c_b(struct card_slot *s, uint16_t other)
{ if (s->op_cb.w) ((void (*)(struct card_slot *, uint16_t))s->op_cb.w)(s, other); return 0; }

void card_op_state_clear(void)       { card_op_pending = 0; }

void card_op_state_clear_far_a(void) { card_op_state_clear(); }

void card_op_state_clear_far_b(void) { card_op_state_clear(); }

uint16_t card_op_cb_return_pending(void) { return SW_PENDING; }   /* 769d: op_cb stub */

uint8_t card_response_set_simple_bits(struct card_slot *s, uint16_t ev)   /* 76a1 */
{
    if (ev & 1)
        card_slot_reply_build((uint8_t *)s + 0x170, 0xff00);
    else if (ev & 4) {
        cmd_table_step_by_mode(2);
        card_reply_status(SW_REPLY_BUSY);
    }
    return 0;
}

uint8_t card_slot_verify_response_set(struct card_slot *s, uint16_t ev)
{
    if ((ev & 2) && slot_activate(s)) {
        if (card_slot_ready(s)) { card_reply_status(SW_OK);   return 0; }
        if (card_slot_ready(s)) { card_reply_status(0x9701);  return 1; }
    }
    card_reply_status(SW_NOT_PRESENT);
    return 1;
}

uint16_t card_cmd_dispatch_f0(const struct card_req *req, uint8_t *reply)
{
    if (card_op_pending == 0) {
        card_op_reply_buf = reply;
        *card_op_reply_buf = desc_state_lookup();
        card_op_reply_buf[1] = req->id;
        card_op_reply_buf[2] = 1;
        *(uint16_t *)(void *)(card_op_reply_buf + 3) = 0;
        if (req->mode == 0 && req->data[1] == 0xd0) {
            if (*(const uint16_t *)(const void *)&req->data[2] != 0) return SW_WRONG_P1P2;
            if (req->len != 5 || ((const uint8_t *)req)[9] != 0) return SW_WRONG_LEN;
            task_signal(0x25, 0x100);
            card_set_rate_table_ptr(card_cur_slot.p, 0);
            card_cur_slot.p->op_cb.w = (uint16_t)card_slot_verify_response_set;                   /* := card_slot_verify_response_set */
            card_op_pending = 0x769d;
            return SW_PENDING;
        }
        if (card_slot_ready(card_cur_slot.p)) {
            if (card_slot_request_build(card_cur_slot.p, req->ins, req->id, req->len, req->data)) {
                card_set_rate_table_ptr(card_cur_slot.p, 0);
                card_cur_slot.p->op_cb.w = (uint16_t)card_response_set_simple_bits;               /* := card_response_set_simple_bits */
                card_op_pending = 0x769d;
                return SW_PENDING;
            }
            return SW_SEND_FAIL;
        }
        return SW_NOT_PRESENT;
    }
    return SW_SEND_FAIL;
}

/* ret_stub_b5d_78a9: a ret routine between card routines -- the ROM places it here (link order kept) */

void ret_stub_b5d_78a9(void) { }

uint8_t card_call_op_cb_27c_c(struct card_slot *s, uint16_t other)
{ if (s->op_cb.w) ((void (*)(struct card_slot *, uint16_t))s->op_cb.w)(s, other); return 0; }

void card_op_state_clear_alt(void)       { card_op_pending = 0; }

void card_op_state_clr_alt_far_a(void) { card_op_state_clear_alt(); }

void card_op_state_clr_alt_far_b(void) { card_op_state_clear_alt(); }
