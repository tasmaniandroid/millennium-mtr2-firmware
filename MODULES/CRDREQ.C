/* CRDREQ.C -- Card request handler (b5d_card_req_handler, formerly gap 0x74ed); bank-5D slot activate. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 5d, logical 7474-763F; 2 C function(s).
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
#include "KIPC.H"
#include "TRCRING.H"











#pragma pack(push, 1)

struct card_req { uint8_t id, ins, mode; uint16_t len; uint8_t data[5]; };

#pragma pack(pop)




/* ---- functions this module calls ---- */
extern void card_set_rate_table_ptr_far(struct card_slot *s, uint8_t idx);

/* ---- functions defined in this module ---- */
uint8_t card_slot_activate_report(struct card_slot *arg1, uint16_t arg2);
uint16_t card_req_handler(const struct card_req *req, uint8_t *reply);

uint8_t card_slot_activate_report(struct card_slot *arg1, uint16_t arg2)
{
    card_set_rate_table_ptr_far(&card_op_status_slot.f, 1);
    *(uint16_t *)0x8f45 = 0x7641;
    if ((arg2 & 2) && slot_activate(arg1)) {
        if (card_slot_ready(arg1)) {
            card_reply_status(SW_OK);
            return 0;
        }
        if (card_slot_ready(arg1)) {
            card_reply_status(0x9540);
            return 1;
        }
    }
    card_reply_status(SW_NOT_READY);
    return 1;
}

uint16_t card_req_handler(const struct card_req *req, uint8_t *reply)
{
    if (card_op_pending == 0) {
        card_op_reply_buf = reply;
        *card_op_reply_buf = desc_state_lookup();
        card_op_reply_buf[1] = req->id;
        card_op_reply_buf[2] = 1;
        *(uint16_t *)(void *)(card_op_reply_buf + 3) = 0;
        if (req->mode == 0 && req->data[1] == 0xd0) {                 /* vendor D0 = reset/activate */
            if (*(const uint16_t *)(const void *)&req->data[2] != 0) return SW_WRONG_P1P2;
            if (req->len != 5 || ((const uint8_t *)req)[9] != 0) return SW_WRONG_LEN;
            if (card_slot_ready(&card_op_status_slot.f)) {
                task_signal(0x23, 0x100);
                card_set_rate_table_ptr(&card_op_status_slot.f, 1);
                card_op_status_slot.f.op_cb.fn = (uint16_t (*)(struct card_slot *, uint8_t))0x7474;
                card_op_pending = 0x73f4;
                return SW_PENDING;
            }
            return SW_NOT_READY;
        }
        if (card_slot_ready(&card_op_status_slot.f)) {
            if (card_slot_request_build(&card_op_status_slot.f, req->ins, req->id, req->len, req->data)) {
                card_set_rate_table_ptr(&card_op_status_slot.f, 1);
                card_op_status_slot.f.op_cb.fn = (uint16_t (*)(struct card_slot *, uint8_t))0x73f8;
                card_op_pending = 0x73f4;
                return SW_PENDING;
            }
            return SW_SEND_FAIL;
        }
        return SW_NOT_READY;
    }
    return SW_SEND_FAIL;
}
