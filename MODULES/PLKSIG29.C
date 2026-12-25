/* PLKSIG29.C -- Link-layer task-29 signal functions 01/04/10 (b4e_split_signal_29_*); link-layer reset to mode 8 (b4e_split_reset_to_mode8). Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 4e, logical 6C24-6C94; 4 C function(s).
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
extern void task_set_flags_cur(uint16_t a, uint16_t b);
extern void task_signal();

/* ---- functions defined in this module ---- */
void pchan_b_split_sig29_01(void);
void pchan_b_split_sig29_04(void);
void pchan_b_split_sig29_10(void);
void pchan_b_split_reset_mode8(void);

void pchan_b_split_sig29_01(void)
{
    plink_abort_state = 0;
    task_signal(0x29, 1);
}

void pchan_b_split_sig29_04(void)
{
    task_signal(0x29, 4);
}

void pchan_b_split_sig29_10(void)
{
    task_signal(0x29, 0x10);
}

void pchan_b_split_reset_mode8(void)
{
    plink_abort_state = 0;
    plink_tx_queue_record_ptr = 0;
    plink_xfer_mode = 8;
    if (b4e_abort_pending_flag) {
        task_signal(0x29, 0x20);
    } else if (L_03_5b05()) {
        task_set_flags_cur(1, 10);
        plink_reset_phase = 2;
    } else
        plink_reset_phase = 0;
}
