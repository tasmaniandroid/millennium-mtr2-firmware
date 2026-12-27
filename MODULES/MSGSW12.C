/* MSGSW12.C -- Reply SW1/SW2 getters (BE/swapped).
 * 4 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "LRCSTATE.H"

/* ---- functions this module calls ---- */
extern void lrec_state_reset(uint8_t unused);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
uint8_t msg_reply_sw1_get(struct msg_reply_c72 *m);
uint8_t msg_reply_sw2_get(struct msg_reply_c72 *m);
uint16_t msg_reply_sw_get_be(struct msg_reply_c72 *m, uint8_t *sw1p, uint8_t *sw2p);
uint16_t msg_reply_sw_get_swapped(struct msg_reply_c72 *m, uint8_t *sw1p, uint8_t *sw2p);

uint8_t msg_reply_sw1_get(struct msg_reply_c72 *m) { return m->data[m->len - 2]; }

uint8_t msg_reply_sw2_get(struct msg_reply_c72 *m) { return m->data[m->len - 1]; }

uint16_t msg_reply_sw_get_be(struct msg_reply_c72 *m, uint8_t *sw1p, uint8_t *sw2p)
{
    uint16_t r;
    uint8_t a = msg_reply_sw1_get(m);
    uint8_t b = msg_reply_sw2_get(m);
    if (sw1p) *sw1p = a;
    if (sw2p) *sw2p = b;
    r = a;
    r = (r << 8) | b;
    return r;
}

uint16_t msg_reply_sw_get_swapped(struct msg_reply_c72 *m, uint8_t *sw1p, uint8_t *sw2p)
{
    uint16_t r;
    uint8_t a = msg_reply_sw1_get(m);
    uint8_t b = msg_reply_sw2_get(m);
    if (sw1p) *sw1p = a;
    if (sw2p) *sw2p = b;
    r = b;
    r = (r << 8) | a;
    return r;
}
