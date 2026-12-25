/* PLKXFRBG.C -- Link transfer begin: start transfer of Xc223 length and set tx state (b4e_split_6df6; role inferred from asm, unnamed); link rx end: commit received length, signal task 29 or clear (b4e_split_6d5c; role inferred from asm, unnamed). Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 4e, logical 6D5C-6E26; 2 C function(s).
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
#include "PCHBMAIN.H"





















/* ---- functions this module calls ---- */
extern void desc_pool_release(uint8_t cls, uint32_t *p);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void event_log_post(uint8_t a, uint8_t b, uint8_t c, void *d);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void pchan_b_close_link(void);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void task_signal();

/* ---- functions defined in this module ---- */
void b4e_split_6d5c(void);
void b4e_split_6df6(void);

void b4e_split_6d5c(void)
{
    if (plink_txq_record_len == 0)
        return;
    if (plink_tx_queue_record_ptr) {
        b4e_txq_write_ptr = plink_txq_record_len + plink_tx_queue_record_ptr;
        if (b4e_txq_write_ptr >= 0xca0b)
            b4e_txq_write_mark = b4e_txq_write_ptr;
    }
    plink_txq_record_len = 0;
    if (b4e_abort_pending_flag) {
        task_signal(0x29, 0x40);
    } else if (plink_xfer_mode == 8 && b4e_txq_pending_bytes >= 0x400) {
        L_03_5b51(0x400);
        plink_abort_state = 2;
    } else if (plink_xfer_mode < 8 && b4e_txq_pending_bytes >= 0x80) {
        L_03_5b51(0x80);
        plink_abort_state = 2;
        plink_xfer_mode = 0;
    } else
        task_signal(0x29, 0x40);
}

void b4e_split_6df6(void)
{
    if (b4e_txq_pending_bytes) {
        L_03_5b51(b4e_txq_pending_bytes);
        if (b4e_txq_pending_bytes <= 0x80)
            plink_xfer_mode = 1;
        plink_abort_state = 1;
    } else {
        L_03_5e4f();
        plink_abort_state = 3;
    }
}
