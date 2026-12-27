/* EVLOGPST.C -- Event log post.
 * 1 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CALL.H"
#include "CDR.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

#include "CDRSUM.H"
#include "EVLOGPST.H"
#include "EVTLOG.H"
#include "TBLCOPY.H"

/* ---- functions this module calls ---- */
extern uint8_t cdr_pending_bank_busy(uint8_t bank);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
uint8_t *event_log_post(uint8_t code, uint8_t subcode, uint16_t payload_len, const void *payload);

uint8_t *event_log_post(uint8_t code, uint8_t subcode, uint16_t payload_len, const void *payload) /* non-void: ROM leaves HL (tail-return sites); discard-site callers declare the void call form */
{
    uint8_t  rec[0x20];
    uint8_t *pr;
    uint8_t  i;
    uint8_t  n;
    uint8_t *w;
    const uint8_t *p;
    extern void event_timestamp_encode_bcd();
    extern void dma_block_copy_farmem();

    rec[0] = 1;            /* record tag                     */
    rec[1] = code;
    rec[2] = subcode;
    event_timestamp_encode_bcd(rec + 3);
    if (payload_len > 0x13) {
        rec[0xb] = 1;
        rec[0xc] = 0x13;
    } else {
        rec[0xb] = 0;
        rec[0xc] = (uint8_t)payload_len;
    }
    i = 1;
    n = rec[0xc];
    w = rec + 0xd;
    p = payload;
    while (i <= n) { *w++ = *p++; i++; }          /* copy payload   */
    while (i <= 0x13) { *w++ = 0xff; i++; }       /* pad with 0xff  */

    pr = rec;
    dma_block_copy_farmem((uint32_t)(uint16_t)(((uint16_t)event_ring_next_slot << 5) + 0x8000) + event_ring_phys_base_01c5,
                (uint32_t)(uint16_t)pr + phys_ram_base, 0x20L);
    if (event_ring_next_slot < 99)
        event_ring_next_slot++;
    else
        event_ring_next_slot = 0;
}
