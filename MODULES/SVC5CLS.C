/* SVC5CLS.C -- Service-5 close handle; service-5 slot find-free. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 42, logical 62C9-634A; 2 C function(s).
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
struct svc5_entry *svc_handle_validate(uint8_t cls, uint16_t handle, uint8_t maxid, uint8_t mod, uint8_t errbase);

/* ---- functions defined in this module ---- */
uint16_t svc5_slot_find_free(uint8_t cls);
void svc5_close_handle(uint8_t cls, uint16_t *hp);

uint16_t svc5_slot_find_free(uint8_t cls)
{
    return svc_slot_find_free(cls, 0x13, 5, 0x21);
}

void svc5_close_handle(uint8_t cls, uint16_t *hp)
{
    uint16_t h = *hp;
    *hp = 0;
    if (svc_handle_validate(cls, h, 0x13, 5, 0x22))
        desc_pool_free_by_owner((uint8_t)h, 1);
}
