/* SATINC.C -- Saturating u8/u16/u32 increments.
 * 3 C function(s).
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
#include "SATINC.H"

/* ---- functions this module calls ---- */
extern void lrec_state_reset(uint8_t unused);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
void u8_inc_saturate(uint8_t *p);
void u16_inc_saturate(uint16_t *p);
void u32_inc_saturate(uint32_t *p);

void u8_inc_saturate(uint8_t *p)
{
    if (*p < 0xff)
        *p = *p + 1;
}

void u16_inc_saturate(uint16_t *p)
{
    if (*p < 0xffff)
        *p = *p + 1;
}

void u32_inc_saturate(uint32_t *p)
{
    if (*p < 0xffffffffUL)
        *p = *p + 1;
}
