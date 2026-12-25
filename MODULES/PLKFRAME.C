/* PLKFRAME.C -- Protocol link layer: header verify, tx escape, stream process.
 * Window 4e, logical 5000-6C23; 13 C function(s).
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
#include "Z180.H"


#include <STRING.H>


#include "CPUZ180.H"
#include "BUFCHAIN.H"
#include "EVTLOG.H"
#include "PCHBMAIN.H"
#include "PCHOPTHK.H"
#include "PLKFRAME.H"









#define B4E_RECLOG(c) \
    *(b4e_b6_t *)&rec[0] = pchan_b.b4e_b6; \
    *(b4e_b6_t *)&rec[6] = *(b4e_b6_t *)evt; \
    event_log_post_alt(B4E_LOGMOD, c, 12, rec)

#define B4E_TXFAIL \
    event_log_post_alt(B4E_LOGMOD, 4, 6, &pchan_b.b4e_b6); \
    desc_pool_release(9, &h); \
    pchan_b_close_link()















/* ---- functions this module calls ---- */
extern uint8_t bufchain_read_seq(uint8_t cls, uint32_t h, void *dst, uint16_t n);
extern uint8_t bufchain_write_seq(uint8_t cls, uint32_t h, const void *src, uint16_t n);
extern uint8_t desc_lookup_set_deadline(uint8_t cls, uint32_t h, uint8_t mode, int16_t delta);
extern uint32_t desc_pool_acquire(uint8_t cls);
extern void desc_pool_release(uint8_t cls, uint32_t *p);
extern uint16_t desc_slot_get_field_0a_alt(uint8_t cls, uint32_t h);
extern void event_log_post_alt();
extern void event_log_post_alt2(uint8_t a, uint8_t b, uint8_t c, void *d);
extern uint16_t  swap_byte_pair();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void task_clear_flags();
extern void task_set_flags();

/* ---- functions defined in this module ---- */
void pchan_b_read_hdr_verify5(uint32_t h, uint8_t x, uint16_t off);
uint8_t link_tx_escape_byte(uint8_t b, uint8_t *o1, uint8_t *o2);
void link_tx_escape_copy(uint8_t *src, uint16_t n, uint8_t *dst, uint16_t *outlen);
uint8_t pchan_b_tx_stream_proc_large(void);
void pchan_b_tx_flow_release_owner(void);
void desc_request_submit(uint8_t req_byte);
uint8_t pchan_b_rx_pull_respond(uint8_t flag);
void pchan_b_rx_flow_ack_peer(void);
uint8_t pchan_b_sess_cmd0_hdlr(pchan_evt_t *evt);
uint8_t pchan_b_sess_cmd1_hdlr_large(b4e_evt2_t *evt);
uint8_t pchan_b_sess_cmd1_rx_large(b4e_evt2_t *evt);
uint8_t pchan_b_sess_cmd3_4_close(pchan_evt_t *evt);
uint8_t pchan_b_sess_event_disp(b4e_evt2_t *evt);

/* b4e_tmpl_5000 @ 4e:5000-5006: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const b4e_b6_t b4e_tmpl_5000 = { { 0x04, 0x0f, 0x06, 0x0f, 0x06, 0x00 } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* b4e_tmpl_5006 @ 4e:5006-5010: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const b4e_txp_t b4e_tmpl_5006 = { { 0 } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* b4e_tmpl_5010 @ 4e:5010-501a: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const b4e_hold_t b4e_tmpl_5010 = { { 0 } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void pchan_b_read_hdr_verify5(uint32_t h, uint8_t x, uint16_t off)
{
    uint8_t b[4];
    uint8_t hdr[5];
    if (bufchain_read_farmem(9, h, 0, hdr, 5) && hdr[2] == x) {
        if (bufchain_read_farmem(9, h, off, b, 4))
            desc_pool_release(9, b);
    }
}

uint8_t link_tx_escape_byte(uint8_t b, uint8_t *o1, uint8_t *o2)
{
    if ((b >= 2 && b <= 6) || b == 0x15 || b == 0x17 || (b >= 0x1d && b <= 0x1f)) {
        *o1 = 0x1d;
        *o2 = b + 0x40;
        return 1;
    }
    if (b >= 0xc0 && b <= 0xff) {
        *o1 = 0x1e;
        *o2 = b + 0x80;
        return 1;
    }
    if (b >= 0x80 && b <= 0xbf) {
        *o1 = 0x1f;
        *o2 = b + 0xc0;
        return 1;
    }
    return 0;
}

void link_tx_escape_copy(uint8_t *src, uint16_t n, uint8_t *dst, uint16_t *outlen)
{
    uint16_t i;
    uint8_t o1, o2;
    if (*outlen < n * 2) {
        event_log_post_alt(B4E_LOGMOD, 8, 2, outlen);
        *outlen = 0;
        return;
    }
    *outlen = 0;
    for (i = 0; i < n; i++) {
        if (link_tx_escape_byte(*src, &o1, &o2)) {
            *dst++ = o1;
            *dst++ = o2;
            *outlen += 2;
        } else {
            *dst++ = *src;
            *outlen += 1;
        }
        src++;
    }
}

uint8_t pchan_b_tx_stream_proc_large(void)
{
    uint8_t ok;
    uint8_t k;
    uint8_t flag3;
    uint8_t typ;
    uint8_t csum;
    uint16_t chunk;
    uint16_t pos;
    uint16_t done;
    uint16_t outlen;
    uint8_t raw[32];
    uint16_t m;
    uint16_t lim;
    uint8_t enc[64];
    uint16_t elen;
    uint16_t r;
    uint32_t h2;
    uint32_t h;
    if (b4e_tx_pend_flag.f.h90.l == 0 || b4e_tx_pend_flag.f.h94.l != 0)
        return 1;
    r = desc_slot_get_field_0a_alt(9, b4e_tx_pend_flag.f.h90.l);
    if (b4e_tx_pend_flag.f.tx_hold_flag == 0 && r < pchan_b_tx_threshold_a)
        return 1;
    h = desc_pool_acquire(9);
    flag3 = 2;
    if (!bufchain_write_from_farmem(9, h, 0, &flag3, 1)) {
        B4E_TXFAIL;
        return 0;
    }
    if (!desc_lookup_set_deadline(9, b4e_tx_pend_flag.f.h90.l, 0, 0)) {
        B4E_TXFAIL;
        return 0;
    }
    if (r > 0xfd)
        chunk = 0xfd;
    else
        chunk = r;
    pos = 0;
    done = 0;
    outlen = 0;
    csum = 0;
    while (pos < chunk) {
        if (chunk - pos > 0x20)
            m = 0x20;
        else
            m = chunk - pos;
        lim = (0xfd - outlen) >> 1;
        if (m > lim)
            m = lim;
        if (m == 0)
            break;
        if (!bufchain_read_seq(9, b4e_tx_pend_flag.f.h90.l, raw, m)) {
            B4E_TXFAIL;
            return 0;
        }
        pos += m;
        elen = 0x40;
        link_tx_escape_copy(raw, m, enc, &elen);
        if (!bufchain_write_seq(9, h, enc, elen)) {
            B4E_TXFAIL;
            return 0;
        }
        done += m;
        outlen += elen;
        for (k = 0; k < elen; k++)
            csum ^= enc[k];
    }
    if (done < r) {
        h2 = desc_pool_acquire(9);
        if (!bufchain_write_stream_ext(9, b4e_tx_pend_flag.f.h90.l, done, 0xffff, h2, 0)) {
            event_log_post_alt(B4E_LOGMOD, 4, 6, &pchan_b.b4e_b6);
            desc_pool_release(9, &h);
            desc_pool_release(9, &h2);
            pchan_b_close_link();
            return 0;
        }
        desc_pool_release(9, &b4e_tx_pend_flag.f.h90.l);
        b4e_tx_pend_flag.f.h90.l = h2;
        typ = 0x17;
    } else {
        desc_pool_release(9, &b4e_tx_pend_flag.f.h90.l);
        b4e_tx_pend_flag.f.h90.l = 0;
        if (b4e_tx_pend_flag.f.tx_hold_flag)
            typ = 3;
        else
            typ = 0x17;
    }
    csum ^= typ;
    if (!bufchain_write_seq(9, h, &typ, 1) || !bufchain_write_seq(9, h, &csum, 1)) {
        B4E_TXFAIL;
        return 0;
    }
    b4e_tx_pend_flag.f.h94.l = desc_pool_acquire(9);
    if (!bufchain_write_stream_ext(9, h, 0, 0xffff, b4e_tx_pend_flag.f.h94.l, 0)) {
        B4E_TXFAIL;
        return 0;
    }
    ok = desc_lookup_set_deadline(9, h, 1, 0xffff);
    ok = bufchain_read_seq(9, h, &csum, 1);
    ok = desc_lookup_set_deadline(9, h, 1, 0xffff);
    ok = bufchain_write_seq(9, h, &csum, 1);
    pchan_b_submit_outq4(&h);
    pchan_b.f.rx_state = 2;
    task_set_flags(0x35, 2, pchan_b_tx_evt_flags);
    return 1;
}

void pchan_b_tx_flow_release_owner(void)
{
    uint16_t r;
    if (b4e_tx_pend_flag.f.pending_flag) {
        if (b4e_tx_pend_flag.f.h90.l == 0)
            r = 0;
        else
            r = desc_slot_get_field_0a_alt(9, b4e_tx_pend_flag.f.h90.l);
        if (b4e_tx_pend_flag.f.tx_hold_flag == 0 && r < pchan_b_tx_threshold_b) {
            card_msg_0f09_send_wait_b(0x9000);
            pchan_b.f.tx_aux_flag = 0;
            b4e_tx_pend_flag.f.pending_flag = 0;
        }
    }
}

/* desc_request_submit: a desc routine between pchan routines -- the ROM places it here (link order kept) */

void desc_request_submit(uint8_t req_byte)
{
    uint32_t h;

    h = desc_pool_acquire(9);
    if (bufchain_write_from_farmem(9, h, 0, &req_byte, 1) == 0) {
        event_log_post_alt2(0xB, 5, 1, &req_byte);
        desc_pool_release(9, &h);
    } else {
        pchan_b_submit_outq4(&h);
    }
}

uint8_t pchan_b_rx_pull_respond(uint8_t flag)
{
    uint16_t r;
    uint32_t h;
    b4e_msgA_t A;
    b4e_msgB_t B;
    if (b4e_hold.f.hold_flag == 0)
        return 1;
    if (b4e_hold.f.h8a.l == 0)
        r = 0;
    else
        r = desc_slot_get_field_0a_alt(9, b4e_hold.f.h8a.l);
    if (r < b4e_hold.f.rx_low_threshold && flag == 0)
        return 1;
    h = desc_pool_acquire(9);
    if (r == 0) {
        A.unk_00 = 0xf;
        A.cls_01 = 9;
        A.kind_02 = 1;
        A.body_len = 3;
        A.flag_05 = (b4e_hold.f.rx_flow_off_flag == 0);
        A.sw_06 = swap_byte_pair(0x9000);
        if (!bufchain_write_from_farmem(9, h, 0, &A, 8)) {
            event_log_post_alt(B4E_LOGMOD, 6, 6, &pchan_b.b4e_b6);
            desc_pool_release(9, &h);
            pchan_b_close_link();
            return 0;
        }
    } else {
        B.unk_00 = 0xf;
        B.cls_01 = 9;
        B.kind_02 = 5;
        B.body_len = 7;
        B.rx_len_05 = b4e_hold.f.h8a.l;
        B.flag_09 = (b4e_hold.f.rx_flow_off_flag == 0);
        B.sw_0a = swap_byte_pair(0x9000);
        b4e_hold.f.h8a.l = 0;
        if (!bufchain_write_from_farmem(9, h, 0, &B, 12)) {
            event_log_post_alt(B4E_LOGMOD, 6, 6, &pchan_b.b4e_b6);
            pchan_b_read_hdr_verify5(h, 5, 5);
            desc_pool_release(9, &h);
            pchan_b_close_link();
            return 0;
        }
    }
    pchan_b_submit_outq3(&h);
    pchan_b.f.tx_aux_flag = 1;
    b4e_hold.f.hold_flag = 0;
    task_clear_flags(0x35, 3);
    return 1;
}

void pchan_b_rx_flow_ack_peer(void)
{
    uint16_t r;
    if (b4e_hold.f.rx_pending_flag) {
        if (b4e_hold.f.h8a.l == 0)
            r = 0;
        else
            r = desc_slot_get_field_0a_alt(9, b4e_hold.f.h8a.l);
        if (b4e_hold.f.rx_flow_off_flag == 0) {
            if (r < pchan_b_rx_threshold) {
                desc_request_submit(6);
                pchan_b.f.rx_state = 3;
                b4e_hold.f.rx_pending_flag = 0;
                task_set_flags(0x35, 2, pchan_b_rx_evt_flags_2);
            }
        } else if (r == 0) {
            desc_request_submit(6);
            pchan_b.f.rx_state = 3;
            b4e_hold.f.rx_pending_flag = 0;
            if (b4e_hold.f.rx_ack_flag) {
                desc_request_submit(4);
                pchan_b.f.rx_state = 5;
                pchan_b.b4e_b6 = b4e_tmpl_5000;
                pchan_b.b4e_b6.b[0] = 3;
                task_set_flags(0x35, 4, pchan_b_rx_evt_flags_4);
            } else {
                b4e_hold.f = b4e_tmpl_5010;
                pchan_b.b4e_b6 = b4e_tmpl_5000;
                pchan_b.b4e_b6.b[0] = 1;
            }
        }
    }
}

uint8_t pchan_b_sess_cmd0_hdlr(pchan_evt_t *evt)
{
    uint8_t rec[12];
    switch (evt->code) {
    case 0:
        pchan_b.b4e_b6.b[1] = evt->code;
        *(b4e_b6_t *)&rec[0] = pchan_b.b4e_b6;
        *(b4e_b6_t *)&rec[6] = *(b4e_b6_t *)evt;
        event_log_post_alt(B4E_LOGMOD, 3, 12, rec);
        pchan_b_close_link();
        return 0;
    case 0xb:
        pchan_b.b4e_b6.b[3] = evt->code;
        task_clear_flags(0x35, 1);
        pchan_mgr_status_evt_hdlr(0);
        pchan_b.b4e_b6 = b4e_tmpl_5000;
        pchan_b.b4e_b6.b[0] = 1;
        return 1;
    case 4:
    case 0xe:
        if (evt->code == 4)
            pchan_b.b4e_b6.b[1] = evt->code;
        else
            pchan_b.b4e_b6.b[3] = evt->code;
        task_clear_flags(0x35, 1);
        if (evt->code != 0xe) {
            desc_request_submit(4);
            pchan_b.f.rx_state = 5;
        }
        pchan_b.b4e_b6 = b4e_tmpl_5000;
        pchan_b.b4e_b6.b[0] = 3;
        task_set_flags(0x35, 4, pchan_b_rx_evt_flags_4);
        return 1;
    default:
        *(b4e_b6_t *)&rec[0] = pchan_b.b4e_b6;
        *(b4e_b6_t *)&rec[6] = *(b4e_b6_t *)evt;
        event_log_post_alt(B4E_LOGMOD, 0x12, 12, rec);
        if (evt->code == 5 || evt->code == 6) {
            pchan_b_read_hdr_verify5(*(uint32_t *)((uint8_t *)evt + 2), 4, 10);
            card_msg_0f09_send_wait_b(0x970f);
        }
        return 1;
    }
}

uint8_t pchan_b_sess_cmd1_hdlr_large(b4e_evt2_t *evt)
{
    uint8_t res;
    uint8_t ok;
    uint8_t b;
    uint32_t h2;
    b4e_hdrh_t hdr;
    uint8_t rec[12];
    switch (evt->code) {
    case 1:
        pchan_b.b4e_b6.b[1] = evt->code;
        desc_request_submit(4);
        pchan_b.f.rx_state = 5;
        pchan_b.b4e_b6 = b4e_tmpl_5000;
        pchan_b.b4e_b6.b[0] = 3;
        task_set_flags(0x35, 4, pchan_b_rx_evt_flags_4);
        return 1;
    case 5:
        pchan_b.b4e_b6.b[1] = evt->code;
        if (!bufchain_read_farmem(9, evt->h, 0, &hdr, 15)) {
            B4E_RECLOG(0xf);
            pchan_b_read_hdr_verify5(evt->h, 4, 10);
            card_msg_0f09_send_wait_b(0x6f00);
            pchan_b.f.tx_aux_flag = 0;
            return 1;
        }
        if (hdr.kind_02 != 4) {
            B4E_RECLOG(0xe);
            pchan_b_read_hdr_verify5(evt->h, 4, 10);
            card_msg_0f09_send_wait_b(0x6f00);
            pchan_b.f.tx_aux_flag = 0;
            return 1;
        }
        if (hdr.body_len != 10) {
            B4E_RECLOG(0x10);
            pchan_b_read_hdr_verify5(evt->h, 4, 10);
            card_msg_0f09_send_wait_b(0x6700);
            pchan_b.f.tx_aux_flag = 0;
            return 1;
        }
        if (0 == desc_slot_get_field_0a_alt(9, hdr.h)) {
            B4E_RECLOG(0xd);
            pchan_b_read_hdr_verify5(evt->h, 4, 10);
            card_msg_0f09_send_wait_b(0x6f00);
            pchan_b.f.tx_aux_flag = 0;
            return 1;
        }
        b4e_tx_pend_flag.f.pending_flag = 1;
        b4e_tx_pend_flag.f.tx_hold_flag = (hdr.unk_0e == 0);
        if (b4e_tx_pend_flag.f.h90.l == 0)
            b4e_tx_pend_flag.f.h90.l = desc_pool_acquire(9);
        ok = 0;
        if (!desc_lookup_set_deadline(9, hdr.h, 0, 0))
            ok = 1;
        if (!desc_lookup_set_deadline(9, b4e_tx_pend_flag.f.h90.l, 1, 0))
            ok = 1;
        if (!bufchain_copy_seq(9, hdr.h, 0xffff, b4e_tx_pend_flag.f.h90.l))
            ok = 1;
        desc_pool_release(9, &hdr.h);
        if (ok) {
            B4E_RECLOG(0xc);
            pchan_b_close_link();
            return 0;
        }
        if (!pchan_b_tx_stream_proc_large())
            return 0;
        pchan_b_tx_flow_release_owner();
        return 1;
    case 0xc:
        pchan_b.b4e_b6.b[3] = evt->code;
        if (b4e_tx_pend_flag.f.h94.l == 0) {
            B4E_RECLOG(0x11);
            return 1;
        }
        task_clear_flags(0x35, 2);
        pchan_b.f.rx_frame_count = 0;
        desc_pool_release(9, &b4e_tx_pend_flag.f.h94.l);
        b4e_tx_pend_flag.f.h94.l = 0;
        if (b4e_tx_pend_flag.f.tx_hold_flag != 0 && b4e_tx_pend_flag.f.h90.l == 0) {
            card_msg_0f09_send_wait_b(0x9000);
            pchan_b.f.tx_aux_flag = 0;
            b4e_tx_pend_flag.f.pending_flag = 0;
            b4e_tx_pend_flag.f = b4e_tmpl_5006;
            pchan_b.b4e_b6 = b4e_tmpl_5000;
            pchan_b.b4e_b6.b[0] = 2;
            task_set_flags(0x35, 2, pchan_b_rx_evt_flags_2);
            return 1;
        }
        if (!pchan_b_tx_stream_proc_large())
            return 0;
        pchan_b_tx_flow_release_owner();
        return 1;
    case 0xd:
        pchan_b.b4e_b6.b[3] = evt->code;
        if (b4e_tx_pend_flag.f.h94.l == 0) {
            B4E_RECLOG(0x11);
            return 1;
        }
        task_clear_flags(0x35, 2);
        if (pchan_b.f.rx_frame_count < pchan_b_rx_count_max) {
            pchan_b.f.rx_frame_count++;
            h2 = desc_pool_acquire(9);
            if (!bufchain_write_stream_ext(9, b4e_tx_pend_flag.f.h94.l, 0, 0xffff, h2, 0)) {
                B4E_RECLOG(1);
                desc_pool_release(9, &h2);
                pchan_b_close_link();
                return 0;
            }
            res = desc_lookup_set_deadline(9, h2, 1, 0xffff);
            res = bufchain_read_seq(9, h2, &b, 1);
            res = desc_lookup_set_deadline(9, h2, 1, 0xffff);
            res = bufchain_write_seq(9, h2, &b, 1);
            pchan_b_submit_outq4(&h2);
            pchan_b.f.rx_state = 2;
            task_set_flags(0x35, 2, pchan_b_tx_evt_flags);
        } else {
            desc_request_submit(4);
            pchan_b.f.rx_state = 5;
            pchan_b.b4e_b6 = b4e_tmpl_5000;
            pchan_b.b4e_b6.b[0] = 3;
            task_set_flags(0x35, 4, pchan_b_rx_evt_flags_4);
        }
        return 1;
    case 4:
    case 0xe:
        if (evt->code == 4)
            pchan_b.b4e_b6.b[1] = evt->code;
        else
            pchan_b.b4e_b6.b[3] = evt->code;
        task_clear_flags(0x35, 2);
        if (evt->code != 0xe) {
            desc_request_submit(4);
            pchan_b.f.rx_state = 5;
        }
        pchan_b.b4e_b6 = b4e_tmpl_5000;
        pchan_b.b4e_b6.b[0] = 3;
        task_set_flags(0x35, 4, pchan_b_rx_evt_flags_4);
        return 1;
    default:
        B4E_RECLOG(0x12);
        if (evt->code == 6) {
            pchan_b_read_hdr_verify5(evt->h, 4, 10);
            card_msg_0f09_send_wait_b(0x970f);
        }
        return 1;
    }
}

uint8_t pchan_b_sess_cmd1_rx_large(b4e_evt2_t *evt)
{
    uint8_t ok;
    uint8_t x;
    b4e_hdr15_t hdr;
    uint8_t rec[12];
    switch (evt->code) {
    case 1:
        pchan_b.b4e_b6.b[1] = evt->code;
        task_clear_flags(0x35, 3);
        desc_request_submit(4);
        pchan_b.f.rx_state = 5;
        pchan_b.b4e_b6 = b4e_tmpl_5000;
        pchan_b.b4e_b6.b[0] = 3;
        task_set_flags(0x35, 4, pchan_b_rx_evt_flags_4);
        return 1;
    case 2:
        pchan_b.b4e_b6.b[1] = evt->code;
        if (!pchan_b_rx_pull_respond(1)) {
            event_log_post_alt(B4E_LOGMOD, 0x13, 0, 0);
            return 0;
        }
        pchan_b_rx_flow_ack_peer();
        return 1;
    case 6:
        pchan_b.b4e_b6.b[1] = evt->code;
        if (!bufchain_read_farmem(9, evt->h, 0, &hdr, 15)) {
            B4E_RECLOG(10);
            card_msg_0f09_send_wait_b(0x6f00);
            pchan_b.f.tx_aux_flag = 1;
            return 1;
        }
        if (hdr.body_len != 10) {
            event_log_post_alt(B4E_LOGMOD, 11, 15, &hdr);
            card_msg_0f09_send_wait_b(0x6700);
            pchan_b.f.tx_aux_flag = 1;
            return 1;
        }
        if (hdr.thr_0a > pchan_b_rx_threshold || hdr.lim_0c > pchan_b_rx_limit) {
            event_log_post_alt(B4E_LOGMOD, 9, 15, &hdr);
            card_msg_0f09_send_wait_b(0x6f00);
            pchan_b.f.tx_aux_flag = 1;
            return 1;
        }
        b4e_hold.f.hold_flag = 1;
        b4e_hold.f.rx_low_threshold = hdr.thr_0a;
        if (hdr.lim_0c == 0) {
            x = 1;
        } else {
            task_set_flags(0x35, 3, hdr.lim_0c);
            x = 0;
        }
        if (!pchan_b_rx_pull_respond(x))
            return 0;
        pchan_b_rx_flow_ack_peer();
        return 1;
    case 7:
    case 8:
    case 9:
        pchan_b.b4e_b6.b[3] = evt->code;
        if (b4e_hold.f.rx_pending_flag) {
            B4E_RECLOG(0x11);
            return 1;
        }
        task_clear_flags(0x35, 2);
        pchan_b.f.rx_frame_count = 0;
        b4e_hold.f.rx_pending_flag = 1;
        if (evt->code != 7) {
            b4e_hold.f.rx_flow_off_flag = 1;
            if (evt->code == 9)
                b4e_hold.f.rx_ack_flag = 1;
        }
        if (b4e_hold.f.h8a.l == 0)
            b4e_hold.f.h8a.l = desc_pool_acquire(9);
        ok = 0;
        if (!desc_lookup_set_deadline(9, evt->h, 0, 0))
            ok = 1;
        if (!desc_lookup_set_deadline(9, b4e_hold.f.h8a.l, 1, 0))
            ok = 1;
        if (!bufchain_copy_seq(9, evt->h, 0xffff, b4e_hold.f.h8a.l))
            ok = 1;
        desc_pool_release(9, &evt->h);
        evt->h = 0;
        if (ok) {
            B4E_RECLOG(2);
            pchan_b_close_link();
            return 0;
        }
        if (!pchan_b_rx_pull_respond(0))
            return 0;
        pchan_b_rx_flow_ack_peer();
        return 1;
    case 10:
        pchan_b.b4e_b6.b[3] = evt->code;
        if (b4e_hold.f.rx_pending_flag) {
            B4E_RECLOG(0x11);
            return 1;
        }
        task_clear_flags(0x35, 2);
        if (pchan_b.f.rx_frame_count < pchan_b_rx_count_max_alt) {
            pchan_b.f.rx_frame_count++;
            desc_request_submit(0x15);
            pchan_b.f.rx_state = 4;
            task_set_flags(0x35, 2, pchan_b_rx_evt_flags_2);
        } else {
            desc_request_submit(4);
            pchan_b.f.rx_state = 5;
            pchan_b.b4e_b6 = b4e_tmpl_5000;
            pchan_b.b4e_b6.b[0] = 3;
            task_set_flags(0x35, 4, pchan_b_rx_evt_flags_4);
        }
        return 1;
    case 4:
    case 0xe:
        if (evt->code == 4)
            pchan_b.b4e_b6.b[1] = evt->code;
        else
            pchan_b.b4e_b6.b[3] = evt->code;
        task_clear_flags(0x35, 2);
        task_clear_flags(0x35, 3);
        if (evt->code != 0xe) {
            desc_request_submit(4);
            pchan_b.f.rx_state = 5;
        }
        pchan_b.b4e_b6 = b4e_tmpl_5000;
        pchan_b.b4e_b6.b[0] = 3;
        task_set_flags(0x35, 4, pchan_b_rx_evt_flags_4);
        return 1;
    default:
        B4E_RECLOG(0x12);
        if (evt->code == 5) {
            pchan_b_read_hdr_verify5(evt->h, 4, 10);
            card_msg_0f09_send_wait_b(0x970f);
        }
        return 1;
    }
}

uint8_t pchan_b_sess_cmd3_4_close(pchan_evt_t *evt)
{
    uint8_t rec[12];   /* the pchan_b_state_tbl dispatch table is a data row at 6b2c (used by the next fn) */
    switch (evt->code) {
    case 3:
        pchan_b.f.close_code = evt->code;
        pchan_b_state_init(4);
        pchan_b_clear_wait_flags();
        pchan_mgr_status_evt_hdlr(2);
        return 0;
    case 4:
    case 0xe:
        return 1;
    default:
        *(pchan_b_state_t *)&rec[0] = pchan_b.f;
        *(b4e_b6_t *)&rec[6] = *(b4e_b6_t *)evt;
        event_log_post_alt(B4E_LOGMOD, 0x12, 12, rec);
        if (evt->code == 5 || evt->code == 6) {
            pchan_b_read_hdr_verify5(*(uint32_t *)((uint8_t *)evt + 2), 4, 10);
            card_msg_0f09_send_wait_b(0x970f);
        }
        return 1;
    }
}

/* pchan_b_state_tbl @ 4e:6b2c-6b34: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const b4e_sfn_t pchan_b_state_tbl[4] = {
    (b4e_sfn_t)pchan_b_sess_cmd0_hdlr, (b4e_sfn_t)pchan_b_sess_cmd1_hdlr_large,
    (b4e_sfn_t)pchan_b_sess_cmd1_rx_large, (b4e_sfn_t)pchan_b_sess_cmd3_4_close
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

uint8_t pchan_b_sess_event_disp(b4e_evt2_t *evt)
{
    uint8_t res;
    uint8_t rec[12];
    if (pchan_b.b4e_b6.b[0] > 3) {
        *(b4e_b6_t *)&rec[0] = pchan_b.b4e_b6;
        *(b4e_b6_t *)&rec[6] = *(b4e_b6_t *)evt;
        event_log_post_alt(B4E_LOGMOD, 7, 12, rec);
        pchan_b_close_link();
        if (evt->h != 0) {
            desc_pool_release(9, &evt->h);
            evt->h = 0;
        }
        return 0;
    }
    res = pchan_b_state_tbl[pchan_b.b4e_b6.b[0]](evt);
    if (evt->h != 0) {
        desc_pool_release(9, &evt->h);
        evt->h = 0;
    }
    return res;
}
