/* STBRET03.C -- Bank-03 return-value stub functions (ret / ret0).
 * 3 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "HW.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void bank03_stub_ret_6009(void);
uint16_t bank03_stub_ret0_600a(uint16_t param_1);
uint16_t bank03_stub_ret0_6018(uint16_t param_1);

/* extra public names on the next item's entry (the ROM has one veneer per name) */
#asm
_hook_noop_at_hw_init::
_hook_noop_isr_asci_tail::
_hook_noop_isr_dtmf_poll::
#endasm

void bank03_stub_ret_6009(void) { }

uint16_t bank03_stub_ret0_600a(uint16_t param_1)

{
  return 0;
}

uint16_t bank03_stub_ret0_6018(uint16_t param_1)

{
  return 0;
}
