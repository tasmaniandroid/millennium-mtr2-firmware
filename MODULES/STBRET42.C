/* STBRET42.C -- Return-0xFFFF and return-0 stubs in bank 42.
 * 2 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CALL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "BLKQUEUE.H"
#include "STBRET42.H"

#ifdef BANK42_SRC_ALIASES

#endif

struct ctx_b42 { uint8_t *p1; uint16_t p2; struct t3_b42 x; struct t3_b42 y; };

/* ---- functions this module calls ---- */
extern uint8_t blkq_pop_head(uint8_t *ctl, uint8_t *tbl, uint8_t none);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void blkq_push_tail(uint8_t *ctl, uint8_t *tbl, uint8_t none, uint8_t id);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
void pchan_mgr_noop_stub(void);
uint16_t pchan_mgr_stub_ret0(uint16_t param_1);

void pchan_mgr_noop_stub(void)
{
}

uint16_t pchan_mgr_stub_ret0(uint16_t param_1)

{
  return 0;
}
