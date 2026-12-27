/* STBCL8FC.C -- Bank-54 stub: clears variable 0x8fc6 (clear_8fc6_stub).
 * 1 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "STBCL8FC.H"

/* ---- functions this module calls ---- */
extern uint8_t timer_slot_start(uint8_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t e, uint32_t *f);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
void clear_8fc6_stub(void);

void clear_8fc6_stub(void) { periph_fault_debounced_bits = 0; }
