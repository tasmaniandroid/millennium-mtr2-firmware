/* BMPB4C1.C -- Bitmap B4C1 bit test.
 * 1 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "NCCRECS.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
uint8_t bitmap_b4c1_test_bit(uint16_t x);

uint8_t bitmap_b4c1_test_bit(uint16_t x)
{
    uint8_t b = x & 0x7f;
    uint8_t mask;
    uint8_t idx;
    uint8_t *p;
    uint8_t r;
    idx = (b & 0x7f) >> 3;
    mask = 1 << (b & 7);
    p = (uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base + idx;
    if (*p & mask) r = 1; else r = 0;
    return r;
}
