/* PLKABORT.C -- Link-layer abort by state (b4e_split_abort_by_state); bank-4E event handler (C00D). Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 4e, logical 6E27-7204; 2 C function(s).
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
#include "PLKABORT.H"
#include "PLKTAIL.H"





















/* ---- functions this module calls ---- */
extern void  b4e_stub_void_7300();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void desc_pool_release(uint8_t cls, uint32_t *p);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void event_log_post(uint8_t a, uint8_t b, uint8_t c, void *d);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void pchan_b_close_link(void);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void task_clear_flags();
extern void task_set_flags_cur(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
uint16_t pchan_b_event_hdlr(void);
void pchan_b_split_abort_by_state(void);

uint16_t pchan_b_event_hdlr(void)
{
    uint16_t n;
    uint8_t b;
    uint16_t w;
    if (event_grp23.w & 4) {
        if (b4e_abort_pending_flag) {
            b4e_stub_void_7300(0, 0, 0);
            return 0;
        }
        if (b4e_event_flag_c23d) {
            b4e_stub_void_7300(0, 0, 0);
        } else if (rx_ring_pop_record(&n, &b, &w)) {
            if (n > 3 || n == 3)
                b4e_stub_void_7300(n - 1 - 1 - 1, b, w);
            L_03_5fb4(n);
        } else
            plink_event_counter++;
    } else if (event_grp23.w & 2) {
        if (b4e_event_flag_c23d && plink_event_counter) {
            b4e_stub_void_7300(0, 0, 0);
        } else if (plink_event_counter) {
            rx_ring_pop_record(&n, &b, &w);
            b4e_stub_void_7300(n - 1 - 1 - 1, b, w);
            L_03_5fb4(n);
            plink_event_counter--;
        }
    } else if (event_grp23.w & 1) {
        if (b4e_abort_pending_flag) {
            b4e_stub_void_72f5(4);
            return 0;
        }
        plink_event_counter = 0;
        if (b03_gap_5587()) {
            task_set_flags_cur(1, 10);
            plink_reset_phase = 1;
        } else {
            b4e_stub_void_72f5(0);
            plink_reset_phase = 0;
        }
    } else if (event_grp23.w & 0x10) {
        L_03_5fd8();
        ret_stub_b4e_730b();
    } else if (event_grp23.w & 0x20) {
        if (b4e_abort_pending_flag) {
            b4e_stub_void_72d4(4);
            return 0;
        }
        b4e_stub_void_72d4(b4e_state_c239);
    } else if (event_grp23.w & 0x40) {
        if (b4e_abort_pending_flag) {
            b4e_stub_void_72f5(4);
            return 0;
        }
        b4e_stub_void_72df(0);
    } else if (event_grp23.w & 8) {
        if (b4e_state_c239 == 5) {
            b4e_stub_void_72df(b4e_state_c239);
            return 0;
        }
        if (b4e_state_c239) {
            if (plink_xfer_mode == 8) {
                plink_xfer_mode--;
                if (b4e_txq_pending_bytes >= 0x80)
                    L_03_5b51(0x80);
                else
                    L_03_5b51(b4e_txq_pending_bytes);
            } else
                b4e_stub_void_72df(b4e_state_c239);
            return 0;
        }
        if (plink_xfer_mode == 8 || plink_xfer_mode == 0 || b4e_txq_pending_bytes == 0) {
            if (plink_abort_state == 1) {
                L_03_5e4f();
                plink_abort_state = 3;
            } else
                b4e_stub_void_72df(b4e_state_c239);
        } else if (plink_xfer_mode != 0 && b4e_txq_pending_bytes != 0) {
            if (b4e_txq_pending_bytes >= 0x80)
                L_03_5b51(0x80);
            else
                L_03_5b51(b4e_txq_pending_bytes);
            plink_xfer_mode--;
        }
    } else if (event_grp23.w & 0x80) {
        b4e_stub_void_72ea(b4e_state_c239);
        plink_abort_state = 0;
    }
    if (plink_reset_phase == 1) {
        if (event_grp0.b.ctl_events & 1) {
            if (b03_gap_5587()) {
                task_set_flags_cur(1, 10);
                plink_reset_phase = 1;
            } else {
                b4e_stub_void_72f5(0);
                task_clear_flags(0x29, 1);
                plink_reset_phase = 0;
            }
        }
    }
    if (plink_reset_phase == 2) {
        if (event_grp0.b.ctl_events & 1) {
            if (L_03_5b05()) {
                task_set_flags_cur(1, 10);
                plink_reset_phase = 2;
            } else {
                task_clear_flags(0x29, 1);
                plink_reset_phase = 0;
            }
        }
    }
    return 0;
}

void pchan_b_split_abort_by_state(void)
{
    b4e_abort_pending_flag = 1;
    hook_table_reset_default();
    if (plink_abort_state == 2 || plink_abort_state == 1) {
        b4e_stub_void_72df(4);
    } else if (plink_reset_phase == 2) {
        b4e_stub_void_72d4(4);
        plink_reset_phase = 0;
    } else if (plink_abort_state == 3) {
        b4e_stub_void_72ea(4);
    } else if (plink_event_counter) {
        b4e_stub_void_7300(0, 0, 0);
    } else if (plink_reset_phase == 1) {
        b4e_stub_void_72f5(4);
        plink_reset_phase = 0;
    } else
        ret_stub_b4e_730b();
}
