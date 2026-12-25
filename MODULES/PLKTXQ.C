/* PLKTXQ.C -- Link tx queue reserve record.
 * Window 4e, logical 6C95-6D5B; 1 C function(s).
 */
#include "TYPES.H"
#include "TIMERREQ.H"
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
#include "PCHANST.H"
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
#include "HW.H"
#include "KERNEL.H"
#include "PCHAN.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "Z180.H"


#include <STRING.H>


#include "CPUZ180.H"
#include "HKDISP.H"
#include "KTIME.H"
#include "PCHBMAIN.H"





















/* ---- functions this module calls ---- */
extern void desc_pool_release(uint8_t cls, uint32_t *p);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void event_log_post(uint8_t a, uint8_t b, uint8_t c, void *d);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void pchan_b_close_link(void);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern uint8_t *range_clip_distance(uint16_t a_lo, uint16_t b_lo, uint16_t len, uint16_t thr, uint16_t b_len);

/* ---- functions defined in this module ---- */
uint8_t *link_txq_reserve_record(uint8_t len, uint8_t byte);

uint8_t *link_txq_reserve_record(uint8_t len, uint8_t byte)
{
    uint8_t *p;
    uint16_t n;
    if (b4e_abort_pending_flag)
        return 0;
    p = range_clip_distance(b4e_txq_write_ptr, b4e_txq_read_ptr, len + 3, 0x800, 0xc20b);
    n = len + 3;
    if (p) {
        plink_tx_queue_record_ptr = (uint16_t)p;
        *p++ = reg_hl_high_to_a(n);
        *p++ = reg_hl_low_to_a(n);
        *p++ = byte;
        plink_txq_record_len = len + 3;
        irq_disable();
        b4e_txq_pending_bytes += plink_txq_record_len;
        crit_exit_keep_ix();
    }
    return p;
}
