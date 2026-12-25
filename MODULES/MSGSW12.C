/* MSGSW12.C -- Reply SW1/SW2 getters (BE/swapped).
 * Window 75, logical 7807-794B; 4 C function(s).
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
#include "CALL.H"




#include "CPUZ180.H"
#include "LRCSTATE.H"









/* ---- functions this module calls ---- */
void lrec_state_reset(uint8_t unused);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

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
