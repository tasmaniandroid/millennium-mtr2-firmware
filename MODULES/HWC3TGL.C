/* HWC3TGL.C -- Port C3 bit1 toggle.
 * 1 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "PCHANST.H"
#include "APDUFN.H"
#include "HW.H"
#include "PCHAN.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "PCHBMAIN.H"

/* ---- functions this module calls ---- */
extern void desc_pool_release(uint8_t cls, uint32_t *p);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void event_log_post(uint8_t a, uint8_t b, uint8_t c, void *d);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void io_port_store_byte(uint16_t a, uint16_t b);
extern void pchan_b_close_link(void);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
void portc3_toggle_bit1(void);

void portc3_toggle_bit1(void)
{
    if (card_async_event_flag == 1) {
        card_c3_shadow |= 2;
        card_async_event_flag = 0;
    } else {
        card_c3_shadow &= 0xfd;
        card_async_event_flag = 1;
    }
    io_port_store_byte(0xc3, card_c3_shadow);
}
