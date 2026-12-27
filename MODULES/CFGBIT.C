/* CFGBIT.C -- Config aac7 bit tests.
 * 2 C function(s).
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
uint8_t cfg_aac7_bits12_test(void);
uint8_t cfg_aac7_bit0_test(void);

uint8_t cfg_aac7_bits12_test(void)
{
    if (rate_msg_option_flags & 6) return 1;
    return 0;
}

uint8_t cfg_aac7_bit0_test(void)
{
    if (rate_msg_option_flags & 1)
        return 1;
    return 0;
}
