/* SVCHDL.C -- Service handle validate and slot find-free.
 * Window 42, logical 6123-62C8; 2 C function(s).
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
#include "SVCHDL.H"








#ifdef BANK42_SRC_ALIASES







#endif









struct ctx_b42 { uint8_t *p1; uint16_t p2; struct t3_b42 x; struct t3_b42 y; };





/* ---- functions this module calls ---- */
extern uint8_t blkq_pop_head(uint8_t *ctl, uint8_t *tbl, uint8_t none);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
void blkq_push_tail(uint8_t *ctl, uint8_t *tbl, uint8_t none, uint8_t id);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void event_log_post(uint8_t a, uint8_t b, uint8_t c, const void *d);

/* ---- functions defined in this module ---- */
struct svc5_entry *svc_handle_validate(uint8_t cls, uint16_t handle, uint8_t maxid, uint8_t mod, uint8_t errbase);
uint16_t svc_slot_find_free(uint8_t cls, uint8_t maxid, uint8_t mod, uint8_t errbase);

struct svc5_entry *svc_handle_validate(uint8_t cls, uint16_t handle, uint8_t maxid, uint8_t mod, uint8_t errbase)
{
    union svc_h s;
    struct svc5_entry *e;
    s.w = handle;
    if (!desc_pool_gate(mod, cls)) return 0;
    e = (errbase == 0x22) ? (struct svc5_entry *)&class_rec2.svc5_entry[s.b.id] : (struct svc5_entry *)&class_rec4.svc6_entry[s.b.id];
    if (s.w == 0 || s.b.id > maxid || s.b.tag != e->tag) {
        event_log_post(mod, errbase, 2, &s);
        return 0;
    }
    if (cls != e->owner) {
        event_log_post(mod, errbase + 1, 1, &cls);
        return 0;
    }
    return e;
}

uint16_t svc_slot_find_free(uint8_t cls, uint8_t maxid, uint8_t mod, uint8_t errbase)
{
    union svc_h h;
    struct svc5_entry *e;
    uint16_t i;
    if (desc_pool_gate(mod, cls)) {
        for (i = 0; i <= maxid; i++) {
            if (errbase == 0x21) e = (struct svc5_entry *)&class_rec2.svc5_entry[i];
            else e = (struct svc5_entry *)&class_rec4.svc6_entry[i];
            if (e->owner == SVC_FREE) {
                e->owner = cls;
                h.b.tag = e->tag = desc_tag_counter;
                h.b.id = i;
                desc_tag_counter_incr();
                return h.w;
            }
        }
        event_log_post(mod, errbase, 1, &cls);
    }
    return 0;
}
