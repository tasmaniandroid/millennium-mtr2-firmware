/* SVC5OWN.C -- Service-5 owner id set/get and descriptor slot owner clear.
 * Window 42, logical 634B-64B0; 3 C function(s).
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








#ifdef BANK42_SRC_ALIASES







#endif









struct ctx_b42 { uint8_t *p1; uint16_t p2; struct t3_b42 x; struct t3_b42 y; };





/* ---- functions this module calls ---- */
extern uint8_t blkq_pop_head(uint8_t *ctl, uint8_t *tbl, uint8_t none);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
void blkq_push_tail(uint8_t *ctl, uint8_t *tbl, uint8_t none, uint8_t id);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
struct svc5_entry *svc_handle_validate(uint8_t cls, uint16_t handle, uint8_t maxid, uint8_t mod, uint8_t errbase);

/* ---- functions defined in this module ---- */
uint8_t svc5_set_owner_id(uint8_t cls, uint16_t sh, uint32_t h);
uint8_t desc_slot_clear_owner_id(uint8_t cls, uint32_t h);
uint16_t svc5_get_owner_id(uint8_t cls, uint32_t h);

uint8_t svc5_set_owner_id(uint8_t cls, uint16_t sh, uint32_t h)
{
    uint16_t s = sh;
    struct chain_desc *d;
    uint8_t tmp;
    if (!svc_handle_validate(cls, sh, 0x13, 5, 0x22) || !(d = desc_pool_lookup_valid32(5, cls, h, &tmp, 7))) return 0;
    d->link = (uint8_t)s;
    return 1;
}

/* desc_slot_clear_owner_id: a desc routine between svc5 routines -- the ROM places it here (link order kept) */

uint8_t desc_slot_clear_owner_id(uint8_t cls, uint32_t h)
{
    uint8_t tmp;
    struct chain_desc *d;
    if (!(d = desc_pool_lookup_valid32(5, cls, h, &tmp, 1))) return 0;
    if (d->link != 0x14) d->link = 0x14;
    return 1;
}

uint16_t svc5_get_owner_id(uint8_t cls, uint32_t h)
{
    uint16_t r;
    uint8_t tmp;
    struct chain_desc *d;
    if (!(d = desc_pool_lookup_valid32(5, cls, h, &tmp, 1)) || d->link == 0x14) return 0;
    ((uint8_t *)&r)[0] = d->link;
    ((uint8_t *)&r)[1] = class_rec2.svc5_entry[d->link].tag;
    return r;
}
