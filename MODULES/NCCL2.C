/* NCCL2.C -- NCC layer-2 task step, rx record dispatch, tx frame finalise, reset.
 * Window 1e, logical 6977-7192; 5 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
struct ncc_rec_hdr;
extern void provision_table_write(struct ncc_rec_hdr *rec, uint16_t a, uint16_t b, uint16_t c, uint32_t d);
extern void ncc_diag_inc();
extern void line_event_notify(uint8_t);
extern uint8_t ncc_tx_record_build();
extern uint8_t ncc_link_event_alt(uint16_t ev, uint8_t code, uint8_t sub);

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
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "PERIPH.H"
#include "Z180.H"
#include "HWBOOT.H"
#include "NCCL2.H"
#include "NCCSESS.H"
#include "PERTXQ.H"
/* prototypes from KIPC.H, LINEND.H, SIONCC1.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void asci1_tx_int_enable(void);
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_evt_clear_locked(uint8_t task);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flag40(uint8_t task);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */











/* ---- functions this module calls ---- */

extern void asci1_set_rate_cfg_alt2(uint16_t a);
extern void asci1_set_rate_cfg(uint8_t);
extern uint8_t crc16_table_calc(uint16_t len, const uint8_t *data, uint8_t *out2);
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void task_clear_flags_lo4_all(uint8_t);
extern void task_set_flags_cur();

/* ---- functions defined in this module ---- */
uint16_t ncc_l2_task_step_main(void);
void ncc_l2_rx_dispatch_recs(void);
void ncc_l2_tx_finalize_frame(void);
void ncc_conn_update(void);
void ncc_l2_reset(void);

uint16_t ncc_l2_task_step_main(void)
{
    uint8_t r, do_tx, ok;

    if (event_grp23.b.queue_events & 4)
        ncc_conn_update();
    ncc_l2_flags.w |= (event_grp23.w & 0xfff8) | (event_grp0.b.ctl_events & 7);
    if ((event_grp23.b.queue_events & 0xc0) && ncc_conn_seen == 0) {
        ncc_conn_seen = 1;
        line_event_notify(7);
    }
    if (event_grp0.b.ctl_events & 0x20) { ncc_link_event_alt(0x80, 0, 0); return 0; }
    if (event_grp0.b.ctl_events & 0x10) { ncc_link_event_alt(0x100, 0, 0); return 0; }
    if (ncc_l2_flags.b.ncc_l2_status & 0x40) {
        if (ncc_l2_flags.b.lo & 4) { ncc_link_event_alt(1, 0, 0); return 0; }
        return 0;
    }
    if (ncc_l2_flags.b.lo & 0x20) {
        task_clear_flags(5, 1);
        ncc_l2_flags.b.lo &= 0xce;
        if (ncc_tx_frame[8] & 0x38) {
            if (ncc_tx_frame[8] & 0x20) {
                task_set_flags_cur(3, ncc_l2_timeouts);
                ncc_l2_flags.b.ncc_l2_status |= 0x40;
                return 0;
            }
        } else {
            task_set_flags_cur(2, ncc_connect_tmo);
        }
    }
    if (ncc_l2_flags.b.lo & 1) {
        if (ncc_l2_flags.b.lo & 8) { ncc_link_event_alt(0x8000, 0, 0); return 0; }
        ncc_l2_flags.b.lo &= 0xee;
    }
    if (ncc_l2_flags.b.lo & 8)
        return 0;
    if (ncc_l2_flags.b.lo & 0x80) {
        ncc_rx_seq_cur = ncc_rx_frame_ptr[8] & 3;
        if ((uint16_t)ncc_l2_flags.b.ncc_l2_status & 0x80) {
            ncc_l2_flags.b.ncc_l2_status |= 2;
            ncc_l2_flags.b.lo &= 0x7f;
            ncc_rx_frame_ptr[6] &= 0x7f;
        } else if (ncc_rx_seq_cur == ncc_rx_next_seq) {
            ncc_l2_flags.b.ncc_l2_status |= 1;
            ncc_rx_next_seq = (ncc_rx_next_seq + 1) & 3;
            ncc_rx_frame_accepted_ptr = ncc_rx_frame_ptr;
        } else {
            ncc_l2_flags.b.lo &= 0x7f;
            ncc_rx_frame_ptr[6] &= 0x7f;
            if (!(ncc_rx_frame_ptr[8] & 4)) {
                ncc_l2_flags.b.ncc_l2_status |= 2;
                ncc_rx_error_code = 8;
            } else if (++ncc_rx_retry_count > 3) {
                r = ncc_link_event_alt(0x20, 0, ncc_rx_retry_count);
                if (r == 0x10) return 0;
                if (r == 4) ncc_l2_flags.b.ncc_l2_status |= 4;
                else        ncc_l2_flags.b.ncc_l2_status |= 1;
            } else {
                ncc_l2_flags.b.ncc_l2_status |= 1;
            }
        }
    }
    if (ncc_l2_flags.b.lo & 0x40) {
        ok = 1;
        ncc_l2_flags.b.ncc_l2_status &= 0xf7;
        if (ncc_rx_ack_flags & 8) {
            ncc_l2_flags.b.lo &= 0xbf;
            if ((ncc_rx_ack_flags & 3) == ncc_tx_seq) {
                ncc_tx_seq = (ncc_tx_seq + 1) & 3;
                ncc_l2_flags.b.ncc_l2_status |= 0x10;
            } else {
                ok = 0;
            }
        }
        if (ok) {
            task_clear_flags(5, 2);
            ncc_l2_flags.b.lo &= 0xfd;
        }
        if (ncc_rx_ack_flags & 0x20) { ncc_link_event_alt(0x10, 0, 0); return 0; }
    }
    if (ncc_l2_flags.b.lo & 0x43) {
        ncc_l2_flags.b.lo &= 0xac;
        if (++line_event_notify_enable >= 3) {
            r = ncc_link_event_alt(0x200, 0, line_event_notify_enable);
            if (r == 0x10) return 0;
            if (r == 4) ncc_l2_flags.b.ncc_l2_status |= 4;
        }
        if (!(ncc_l2_flags.b.ncc_l2_status & 4))
            ncc_l2_flags.b.ncc_l2_status |= 0x20;
    }
    if (ncc_l2_flags.b.lo & 0x10) { ncc_l2_rx_dispatch_recs(); return 0; }
    do_tx = 1;
    if (ncc_l2_flags.b.ncc_l2_status & 7) {
        ncc_ctl_frame_buf.ncc_tx_flags = 0;
        ncc_tx_frame = (uint8_t *)&ncc_ctl_frame_buf;
        if (ncc_l2_flags.b.ncc_l2_status & 2) {
            ncc_ctl_frame_buf.ncc_tx_flags = ncc_rx_seq_cur | 0x10;
            if (!((uint16_t)ncc_l2_flags.b.ncc_l2_status & 0x80)) {
                r = ncc_link_event_alt(2, ncc_rx_error_code, ++ncc_nack_count);
                if (r == 0x10) return 0;
                if (r == 4) ncc_l2_flags.b.ncc_l2_status |= 4;
            }
        } else if (ncc_l2_flags.b.ncc_l2_status & 1) {
            ncc_nack_count = 0;
            ncc_ctl_frame_buf.ncc_tx_flags = ncc_rx_seq_cur | 8;
            if (ncc_l2_ctrl & 1) {
                if (!(ncc_call_req_pend & 0x0704)) {
                    ncc_l2_flags.b.ncc_l2_status |= 4;
                    ncc_l2_ctrl &= 0xfe;
                } else {
                    task_set_flags(6, 4, ncc_l2_timeouts);
                }
                ncc_l2_ctrl &= 0xfd;
            }
        }
        if (ncc_l2_flags.b.ncc_l2_status & 4)
            ncc_ctl_frame_buf.ncc_tx_flags |= 0x20;
        ncc_l2_flags.b.ncc_l2_status &= 0xf8;
    } else if (ncc_l2_flags.b.ncc_l2_status & 0x20) {
        ncc_tx_frame = (uint8_t *)&ncc_data_frame_buf;
        ncc_data_frame_buf.ncc_data_flags |= 4;
        ncc_l2_flags.b.ncc_l2_status &= 0xdf;
        ncc_diag_inc((uint16_t *)&startup_rec_b2db_buf[80]);
    } else if ((ncc_l2_flags.b.ncc_l2_status & 0x18) == 0x10) {
        ncc_tx_frame = (uint8_t *)&ncc_data_frame_buf;
        ncc_l2_flags.b.ncc_l2_status &= 0xef;
        ncc_data_frame_buf.ncc_tx_len = 0x0a;
        msg_record_buf_ptr.p = ((uint8_t *)&ncc_data_frame_buf + 15);
        while ((r = ncc_tx_record_build()) == 0xff)
            ;
        if (r & 1) {
            ncc_data_frame_buf.ncc_data_flags = ncc_tx_seq;
            line_event_notify_enable = 0;
            if (r & 2)
                ncc_l2_ctrl |= 7;
        } else if (r & 4) {
            ncc_tx_frame = (uint8_t *)&ncc_ctl_frame_buf;
            ncc_ctl_frame_buf.ncc_tx_flags = 0x20;
        } else {
            do_tx = 0;
        }
    } else {
        do_tx = 0;
    }
    if (do_tx) {
        if (ncc_tx_frame[8] & 0x20)
            ncc_l2_flags.b.lo |= 8;
        ncc_l2_tx_finalize_frame();
    }
    ncc_l2_rx_dispatch_recs();
    return 0;
}

void ncc_l2_rx_dispatch_recs(void)
{
    int16_t n;

    if (ncc_l2_flags.b.lo & 0x80) {
        line_event_suppress_flag = 1;
        ncc_l2_flags.b.lo &= 0x7f;
        ncc_rx_bytes_left = (uint8_t)(ncc_rx_frame_accepted_ptr[9] - 10);
        ncc_rx_data_ptr = ncc_rx_frame_accepted_ptr + 15;
        while (ncc_rx_bytes_left != 0 && !((uint16_t)ncc_l2_flags.b.ncc_l2_status & 0x80)) {
            if (ncc_rx_record_len == 0) {
                if (*ncc_rx_data_ptr > 0x9b ||
                    (ncc_rx_record_desc_ptr = tbl_entry_find_by_key(*ncc_rx_data_ptr)) == 0) {
                    ncc_link_event_alt(2, 9, 0);
                    ncc_l2_flags.b.ncc_l2_status = (uint16_t)ncc_l2_flags.b.ncc_l2_status | 0x84;
                    if (!(ncc_l2_flags.b.lo & 0x10))
                        task_set_flag40(5);
                    return;
                }
                ncc_rx_record_len = *(uint16_t *)(ncc_rx_record_desc_ptr + 2);
            }
            if (ncc_rx_record_len > ncc_rx_bytes_left)
                n = ncc_rx_bytes_left;
            else
                n = ncc_rx_record_len;
            ncc_rx_record_len -= n;
            if (ncc_rx_record_len != 0 && !(ncc_rx_record_desc_ptr[1] & 0x40)) {
                ncc_link_event_alt(2, 0x0a, 0);
                ncc_l2_flags.b.ncc_l2_status = (uint16_t)ncc_l2_flags.b.ncc_l2_status | 0x84;
                if (!(ncc_l2_flags.b.lo & 0x10))
                    task_set_flag40(5);
                return;
            }
            provision_table_write(ncc_rx_record_desc_ptr, ncc_rx_data_ptr, n, ncc_rx_record_len,
                        *(uint32_t *)(ncc_rx_frame_accepted_ptr + 2));
            ncc_rx_bytes_left -= n;
            ncc_rx_data_ptr += n;
        }
        ncc_rx_frame_accepted_ptr[6] &= 0x7f;
    }
}

void ncc_l2_tx_finalize_frame(void)
{
    uint8_t *p;

    asci1_b03_tx_count.sw = (int16_t)ncc_tx_frame[9] + 1;
    if (asci1_b03_tx_count.sw > 0x0b) {
        memcpy(((uint8_t *)&ncc_data_frame_buf + 10), ncc_terminal_id.raw, 5);
        ncc_l2_flags.b.ncc_l2_status |= 8;
    }
    p = (asci1_b03_tx_count.sw - 6) + (ncc_tx_frame + 10);
    if (crc16_table_calc(asci1_b03_tx_count.sw - 3, ncc_tx_frame + 7, p) != 0)
        error_report(0x0d97);
    msg_record_buf_ptr.p = ncc_tx_frame + 7;
    p += 2;
    *p = 3;
    ncc_l2_flags.b.lo |= 0x10;
    task_set_flags_cur(1, ncc_tx_kick_arg);
    asci1_tx_int_enable();
}

void ncc_conn_update(void)
{
    ncc_slot_index = 0;
    ncc_slot_ptr = ncc_slots_8124;
    while (ncc_slot_index < 3) {
        ncc_slot_ptr[6] = ncc_slot_index;
        ncc_slot_index++;
        ncc_slot_ptr += 0x107;
    }
    ncc_slot_ptr = ncc_slots_8124;
    ncc_tx_seq = ncc_rx_next_seq = 0;
    ncc_l2_flags.w = ncc_l2_ctrl = 0;
    ncc_rx_record_len = 0;
    asci1_b03_tx_abort = 0;
    ncc_conn_seen = 0;
    ncc_rx_state = 0;
    ncc_nack_count = line_event_notify_enable = ncc_rx_retry_count = 0;
    memcpy(ncc_terminal_id.raw, craft_tel_number_rec.raw, 5);
    if (ncc_speed_flag) {
        ncc_tx_kick_arg = 0x190;
        ncc_connect_tmo = 0x3e8;
        ncc_l2_timeouts = 0x0a;
    } else {
        ncc_tx_kick_arg = 0x640;
        ncc_connect_tmo = 0xfa0;
        ncc_l2_timeouts = 0x28;
    }
    ncc_conn_cfg_copy = ncc_cfg_param;
    asci1_b03_tx_param = ncc_cfg_asci1_tx_param;
    asci1_set_rate_cfg_alt2(1);
    dla_handoff_pending_b.b.lo = 1;
}

void ncc_l2_reset(void)
{
    if (ncc_l2_flags.b.lo & 0x10) {                   /* a tx was in flight                  */
        asci1_b03_tx_abort  = 1;
        asci1_b03_tx_cur = 0;
    }
    asci1_set_rate_cfg(0);                              /* line/modem control (hang up)        */
    ncc_l2_flags.w = 0;               /* flags (8655) + status (8656) as one word */
    ncc_l2_ctrl = 0;                               /* 8654                                */
    task_clear_flags_lo4_all(5);                         /* ram:0668(5)                     */
    task_evt_clear_locked(5);
    ncc_rx_state = RX_IDLE;
    dla_handoff_pending_b.b.lo = 0;                /* b9ed                                */
}
