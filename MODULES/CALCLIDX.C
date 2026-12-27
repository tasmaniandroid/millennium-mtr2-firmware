/* CALCLIDX.C -- Call class index get.
 * 1 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "CALL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

#define C72_FLAGS_A829 (ring_flags_a829)   /* a829: flags, bit5 = no class */

#define C72_ROUTE_942E (call_mode_sel_code)   /* 942e */

#define C72_CLSIDX_942B (call_mode_arg_942b)  /* 942b: call_mode_arg_942b */

#include "CALCLIDX.H"
#include "CDRSUM.H"

/* ---- functions this module calls ---- */
extern uint8_t cdr_pending_bank_busy(uint8_t bank);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
void call_class_idx_get(uint8_t *out);

void call_class_idx_get(uint8_t *out)
{
    if (C72_FLAGS_A829 & 0x20)
        *out = 0;
    else if (C72_ROUTE_942E != 0xff && C72_CLSIDX_942B < 0x0c)
        *out = C72_CLSIDX_942B;
    else
        *out = 0x0b;
}
