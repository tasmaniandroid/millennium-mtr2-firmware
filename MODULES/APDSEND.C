/* APDSEND.C -- APDU send/build/get-response/select and slot request build.
 * Window 5a, logical 63DA-6760; 6 C function(s).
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
#include "HW.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "Z180.H"




#include "CPUZ180.H"
#include "APDSEND.H"
#include "CRDCALL.H"

struct card_htab { card_handler_fn rx, err, tx, done, abort; };  /* the slot+0x12 engine table */






struct q5a_cs {
    uint8_t id; uint8_t b1; uint8_t pad2[0x10]; uint16_t eng;    /* +0x12 engine table ptr */
    uint8_t pad14[0x276 - 0x14]; uint16_t cb276;
    uint8_t pad278[0x281 - 0x278]; uint8_t cnt281;
};



/* ---- functions this module calls ---- */
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
uint8_t card_apdu_send(struct card_slot *s, uint8_t cla, uint8_t ins, uint8_t p1, uint8_t p2, uint16_t lc, const uint8_t *data, uint16_t le);
uint8_t *card_apdu_build(struct card_slot *s, uint8_t cla, uint8_t ins, uint8_t p1, uint8_t p2, uint16_t lc, uint16_t le);
uint8_t card_slot_request_build(struct card_slot *s, uint8_t b0, uint8_t b1, uint16_t len, const uint8_t *data);
void card_apdu_get_response(uint16_t a, uint16_t b);
uint8_t card_apdu_hdr_build_c0(uint8_t *c, uint8_t p1, uint8_t p2);
uint8_t card_apdu_select(struct card_slot *s, uint8_t p1, uint8_t p2, uint16_t lc, const uint8_t *data, uint16_t le);

uint8_t card_apdu_send(struct card_slot *s, uint8_t cla, uint8_t ins, uint8_t p1, uint8_t p2, uint16_t lc, const uint8_t *data, uint16_t le)
{
    uint8_t *buf;
    if ((buf = (uint8_t *)card_slot_claim_ctx(s)) != 0) {
        *(uint16_t *)(void *)(buf + 2) = lc + 5 + (le ? (lc ? (int8_t)1 : (int8_t)0) : (int8_t)0);
        *(buf + 4) = cla;
        *(buf + 4 + 1) = ins;
        *(buf + 4 + 1 + 1) = p1;
        *(buf + 4 + 1 + 1 + 1) = p2;
        *(buf + 4 + 4) = lc ? lc : le;
        (buf + 4 + 4)[lc + 1] = le;
        if (lc != 0)
            memcpy(buf + 4 + 4 + 1, data, lc);
        card_call_slot_cb_274(s);
        return 1;
    }
    return 0;
}

uint8_t *card_apdu_build(struct card_slot *s, uint8_t cla, uint8_t ins, uint8_t p1, uint8_t p2, uint16_t lc, uint16_t le)
{
    uint8_t *buf;
    if ((buf = (uint8_t *)card_slot_claim_ctx(s)) != 0) {
        *(uint16_t *)(void *)(buf + 2) = lc + 5 + (le ? (lc ? (int8_t)1 : (int8_t)0) : (int8_t)0);
        *(buf + 4) = cla;
        *(buf + 4 + 1) = ins;
        *(buf + 4 + 1 + 1) = p1;
        *(buf + 4 + 1 + 1 + 1) = p2;
        *(buf + 4 + 4) = lc ? lc : le;
        (buf + 4 + 4)[lc + 1] = le;
        return buf + 4 + 4 + 1;
    }
    return 0;
}

uint8_t card_slot_request_build(struct card_slot *s, uint8_t b0, uint8_t b1, uint16_t len, const uint8_t *data)
{
    struct card_req_buf *r;
    if ((r = (struct card_req_buf *)card_slot_claim_ctx(s)) != 0) {
        r->b0 = b0;
        r->b1 = b1;
        r->len = len;
        if (len != 0)
            memcpy(r->data, data, len);
        card_call_slot_cb_274(s);
        return 1;
    }
    return 0;
}

void card_apdu_get_response(uint16_t a, uint16_t b)
{
    card_apdu_send((struct card_slot *)a, 0, 0xc0, 0, 0, 0, 0, b);
}

uint8_t card_apdu_hdr_build_c0(uint8_t *c, uint8_t p1, uint8_t p2)
{
    struct q5a_hdr *p = (struct q5a_hdr *)(*(uint16_t *)(c + 7) + 4);
    *(uint16_t *)(*(uint16_t *)(c + 7) + 2) = 5;
    p->b0 = p1;
    p->b1 = 0xc0;
    p->b2 = 0;
    p->b3 = 0;
    p->b4[0] = p2;
    p->b4[1] = p2;
    return 1;
}

uint8_t card_apdu_select(struct card_slot *s, uint8_t p1, uint8_t p2, uint16_t lc, const uint8_t *data, uint16_t le)
{
    return card_apdu_send(s, 0, 0xa4, p1, p2, lc, data, le);
}
