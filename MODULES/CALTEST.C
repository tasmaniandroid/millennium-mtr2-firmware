/* CALTEST.C -- Call state/flag tests, return 0xFFFF stubs, a8b2 negative check.
 * 1 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CALL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "LRCSTATE.H"

/* ---- functions this module calls ---- */
extern void lrec_state_reset(uint8_t unused);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
uint8_t call_state_is_1_or_estab(void);

uint8_t call_state_is_1_or_estab(void)
{
    uint8_t r = 0;
    if (call_state == 1 || call_state == 0x64)   /* 2.12: the 2.11 state 13 is 0x64 */
        r = 1;
    return r;
}
