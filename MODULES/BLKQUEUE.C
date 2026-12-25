/* BLKQUEUE.C -- Block queue push/pop head/tail and service-6 queue create/enqueue.
 * Window 42, logical 64B1-68C2; 10 C function(s).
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
#include "BLKQUEUE.H"
#include "DSCPOOL.H"
#include "KTIME.H"
#include "SVCHDL.H"








#ifdef BANK42_SRC_ALIASES







#endif









struct ctx_b42 { uint8_t *p1; uint16_t p2; struct t3_b42 x; struct t3_b42 y; };






/* ---- functions this module calls ---- */
struct svc5_entry *svc_handle_validate(uint8_t cls, uint16_t handle, uint8_t maxid, uint8_t mod, uint8_t errbase);

/* ---- functions defined in this module ---- */
void blkq_push_tail(uint8_t *ctl, uint8_t *tbl, uint8_t none, uint8_t id);
void blkq_push_head(uint8_t *ctl, uint8_t *tbl, uint8_t none, uint8_t id);
uint8_t blkq_pop_head(uint8_t *ctl, uint8_t *tbl, uint8_t none);
uint8_t svc6_enqueue_with(uint8_t cls, uint16_t qid, uint32_t h, blkq_push_fn push);
uint16_t svc6_queue_create(uint8_t cls);
uint8_t svc6_enqueue_tail(uint8_t cls, uint16_t qid, uint32_t h);
uint8_t svc6_enqueue_head(uint8_t cls, uint16_t qid, uint32_t h);
uint32_t svc6_dequeue_head(uint8_t cls, uint16_t qid);
void svc6_drain_queue(uint8_t cls, uint16_t qid);
void svc6_handle_reset(uint8_t cls, uint16_t *handle);

/* svc6_entry_template @ 42:64b1-64b5: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t svc6_entry_template[4] = { 0x0f, 0x00, 0x64, 0x64 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void blkq_push_tail(uint8_t *ctl, uint8_t *tbl, uint8_t none, uint8_t id)       /* 64b5 */
{
    if (((struct blkq_ctl *)ctl)->tail == none) {          /* empty: id is head and tail */
        ((struct blkq_ctl *)ctl)->head = id;
        ((struct blkq_ctl *)ctl)->tail = id;
    } else {                                               /* link after the old tail */
        tbl[((struct blkq_ctl *)ctl)->tail] = id;
        ((struct blkq_ctl *)ctl)->tail = id;
    }
}

void blkq_push_head(uint8_t *ctl, uint8_t *tbl, uint8_t none, uint8_t id)       /* 6506 */
{
    if (((struct blkq_ctl *)ctl)->head == none) {
        ((struct blkq_ctl *)ctl)->head = id;
        ((struct blkq_ctl *)ctl)->tail = id;
    } else {
        tbl[id] = ((struct blkq_ctl *)ctl)->head;
        ((struct blkq_ctl *)ctl)->head = id;
    }
}

uint8_t blkq_pop_head(uint8_t *ctl, uint8_t *tbl, uint8_t none)                 /* 6556 */
{
    uint8_t id;
    if (((struct blkq_ctl *)ctl)->head == none) return none;   /* empty */
    id = ((struct blkq_ctl *)ctl)->head;
    ((struct blkq_ctl *)ctl)->head = tbl[id];
    if (((struct blkq_ctl *)ctl)->head == none) ((struct blkq_ctl *)ctl)->tail = none;  /* queue became empty */
    else                                        tbl[id] = none;                          /* detach popped node */
    return id;
}

uint8_t svc6_enqueue_with(uint8_t cls, uint16_t qid, uint32_t h, blkq_push_fn push)
{
    uint32_t hh = h;
    struct chain_desc *d;
    struct svc6_entry *q;
    uint8_t tmp;
    if (!(q = (struct svc6_entry *)svc_handle_validate(cls, qid, 0x13, 6, 0x25)) || !(d = desc_pool_lookup_valid32(6, cls, h, &tmp, 0x47)))
        return 0;
    push(&q->head, desc_pool_table.desc_free_ids, 100, (uint8_t)hh);
    d->pending = 1;
    return 1;
}

uint16_t svc6_queue_create(uint8_t cls)
{
    return svc_slot_find_free(cls, 0x13, 6, 0x24);          /* args read from ROM push order (667b): 0x13, 6 slots, 0x24 */
}

uint8_t svc6_enqueue_tail(uint8_t cls, uint16_t qid, uint32_t h)       /* 66a0 */
{ return svc6_enqueue_with(cls, qid, h, blkq_push_tail); }

uint8_t svc6_enqueue_head(uint8_t cls, uint16_t qid, uint32_t h)       /* 66d3 */
{ return svc6_enqueue_with(cls, qid, h, blkq_push_head); }

uint32_t svc6_dequeue_head(uint8_t cls, uint16_t qid)
{
    struct b42_dqh out;
    uint8_t id;
    uint8_t tmp;
    struct chain_desc *d;
    uint8_t *q;
    if (!(q = (uint8_t *)svc_handle_validate(cls, qid, 0x13, 6, 0x25))) return 0;
    if (Q_NONE == (id = blkq_pop_head(q + 2, desc_pool_table.desc_free_ids, Q_NONE))) return 0;
    if (!(d = find_slot_by_id(id, &tmp))) {                                               /* vanished: put it back */
        blkq_push_head(q + 2, desc_pool_table.desc_free_ids, Q_NONE, id);
        return 0;
    }
    out.id = id;
    out.tag = d->tag;
    out.gen = d->gen;
    d->pending = 0;
    desc_stamp_now(&d->stamp);
    return *(uint32_t *)&out;
}

void svc6_drain_queue(uint8_t cls, uint16_t qid)
{
    uint8_t *q;
    uint8_t id;
    if ((q = (uint8_t *)svc_handle_validate(cls, qid, 0x13, 6, 0x25))) {
        for (;;) {
            if (Q_NONE == (id = blkq_pop_head(q + 2, desc_pool_table.desc_free_ids, Q_NONE))) break;
            desc_free_slot(id, 0);
        }
    }
}

void svc6_handle_reset(uint8_t cls, uint16_t *handle)
{
    uint16_t qid;
    uint8_t *q;
    qid = *handle;
    *handle = 0;
    if ((q = (uint8_t *)svc_handle_validate(cls, qid, 0x13, 6, 0x25)))
        *(struct svc6_entry *)q = *(struct svc6_entry *)svc6_entry_template;
}
