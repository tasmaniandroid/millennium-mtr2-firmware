/* PLKFRAME.C -- Protocol link layer: header verify, tx escape, stream process.
 * 13 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "PCHANREC.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "PCHANST.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "PCHAN.H"
#include "CALL.H"
#include "CARD.H"
#include "GLOBALS.H"

#define B4E_RECLOG(c) \
    *(b4e_b6_t *)&rec[0] = pchan_b.b4e_b6; \
    *(b4e_b6_t *)&rec[6] = *(b4e_b6_t *)evt; \
    event_log_post_alt(B4E_LOGMOD, c, 12, rec)

#define B4E_TXFAIL \
    event_log_post_alt(B4E_LOGMOD, 4, 6, &pchan_b.b4e_b6); \
    desc_pool_release(9, &h); \
    pchan_b_close_link()

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "BUFCHAIN.H"
#include "DSCPOOL.H"
#include "EVLOGPST.H"
#include "PCHBMAIN.H"
#include "PCHOPTHK.H"
#include "PERMSG.H"
#include "PLKFRAME.H"
/* prototypes from KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */

struct sm_rec {                     /* *sm_cba5 */
    uint8_t  reply_task;    /* +0 */
    uint16_t reply_mask;    /* +1 */
    uint8_t  unk_03[3];
    uint8_t  mode;          /* +6 */
    uint8_t  unk_07;
    uint8_t  asci_cfg;      /* +8 */
    struct sm_cfg *prof;    /* +9 */
    uint16_t pause_ticks;   /* +0xb */
    uint8_t  seq_0d[3];     /* +0d  [1],[2] -> 926a/926b */
    uint8_t  tx_10[3];      /* +10  [1],[2] -> 9262/9263 */
};

/* ---- functions this module calls ---- */
extern uint8_t bufchain_read_seq(uint8_t cls, uint32_t h, void *dst, uint16_t n);
extern uint8_t bufchain_write_seq(uint8_t cls, uint32_t h, const void *src, uint16_t n);
extern void event_log_post_alt();
extern void event_log_post_alt2(uint8_t a, uint8_t b, uint8_t c, void *d);
extern void task_set_flags(uint16_t a, uint16_t b, uint16_t c);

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
    r = desc_slot_get_field_0a(9, b4e_tx_pend_flag.f.h90.l);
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
    desc_lookup_set_deadline(9, h, 1, 0xffff);              /* 2.12: results not kept */
    bufchain_read_seq(9, h, &csum, 1);
    desc_lookup_set_deadline(9, h, 1, 0xffff);
    bufchain_write_seq(9, h, &csum, 1);
    pchan_b_submit_outq4(&h);
    pchan_b.f.rx_state = 2;
    task_set_flags(TASK_PCHAN_B, 2, pchan_b_tx_evt_flags);
    return 1;
}

void pchan_b_tx_flow_release_owner(void)
{
    uint16_t r;
    if (b4e_tx_pend_flag.f.pending_flag) {
        if (b4e_tx_pend_flag.f.h90.l == 0)
            r = 0;
        else
            r = desc_slot_get_field_0a(9, b4e_tx_pend_flag.f.h90.l);
        if (b4e_tx_pend_flag.f.tx_hold_flag == 0 && r < pchan_b_tx_threshold_b) {
            pchan_b_send_status_word(0x9000);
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
        r = desc_slot_get_field_0a(9, b4e_hold.f.h8a.l);
    if (r < b4e_hold.f.rx_low_threshold && flag == 0)
        return 1;
    h = desc_pool_acquire(9);
    if (r == 0) {
        A.unk_00 = PCHAN_SESS_NONE;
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
        B.unk_00 = PCHAN_SESS_NONE;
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
    task_clear_flags(TASK_PCHAN_B, 3);
    return 1;
}

void pchan_b_rx_flow_ack_peer(void)
{
    uint16_t r;
    if (b4e_hold.f.rx_pending_flag) {
        if (b4e_hold.f.h8a.l == 0)
            r = 0;
        else
            r = desc_slot_get_field_0a(9, b4e_hold.f.h8a.l);
        if (b4e_hold.f.rx_flow_off_flag == 0) {
            if (r < pchan_b_rx_threshold) {
                desc_request_submit(6);
                pchan_b.f.rx_state = 3;
                b4e_hold.f.rx_pending_flag = 0;
                task_set_flags(TASK_PCHAN_B, 2, pchan_b_rx_evt_flags_2);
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
                task_set_flags(TASK_PCHAN_B, 4, pchan_b_rx_evt_flags_4);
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
    uint8_t ret = 0;   /* 2.12: single exit, result byte (highest frame slot) set on every path */
    uint8_t rec[12];
    switch (evt->code) {
    case 0:
        pchan_b.b4e_b6.b[1] = evt->code;
        *(b4e_b6_t *)&rec[0] = pchan_b.b4e_b6;
        *(b4e_b6_t *)&rec[6] = *(b4e_b6_t *)evt;
        event_log_post_alt(B4E_LOGMOD, 3, 12, rec);
        pchan_b_close_link();
        ret = 0;
        break;
    case 0xb:
        pchan_b.b4e_b6.b[3] = evt->code;
        task_clear_flags(TASK_PCHAN_B, 1);
        pchan_mgr_status_evt_hdlr(0);
        pchan_b.b4e_b6 = b4e_tmpl_5000;
        pchan_b.b4e_b6.b[0] = 1;
        ret = 1;
        break;
    case 4:
    case 0xe:
        if (evt->code == 4)
            pchan_b.b4e_b6.b[1] = evt->code;
        else
            pchan_b.b4e_b6.b[3] = evt->code;
        task_clear_flags(TASK_PCHAN_B, 1);
        if (evt->code != 0xe) {
            desc_request_submit(4);
            pchan_b.f.rx_state = 5;
        }
        pchan_b.b4e_b6 = b4e_tmpl_5000;
        pchan_b.b4e_b6.b[0] = 3;
        task_set_flags(TASK_PCHAN_B, 4, pchan_b_rx_evt_flags_4);
        ret = 1;
        break;
    default:
        *(b4e_b6_t *)&rec[0] = pchan_b.b4e_b6;
        *(b4e_b6_t *)&rec[6] = *(b4e_b6_t *)evt;
        event_log_post_alt(B4E_LOGMOD, 0x12, 12, rec);
        if (evt->code == 5 || evt->code == 6) {
            pchan_b_read_hdr_verify5(*(uint32_t *)((uint8_t *)evt + 2), 4, 10);
            pchan_b_send_status_word(0x970f);   /* ISO status word to the peer */
        }
        ret = 1;
        break;
    }
    return ret;
}

uint8_t pchan_b_sess_cmd1_hdlr_large(b4e_evt2_t *evt)
{
    uint8_t ok;
    uint8_t b;
    uint32_t h2;
    b4e_hdrh_t hdr;
    uint8_t rec[12];
    uint8_t ret = 0;   /* 2.12: single exit, result byte (lowest frame slot) set on every path */
    switch (evt->code) {
    case 1:
        pchan_b.b4e_b6.b[1] = evt->code;
        desc_request_submit(4);
        pchan_b.f.rx_state = 5;
        pchan_b.b4e_b6 = b4e_tmpl_5000;
        pchan_b.b4e_b6.b[0] = 3;
        task_set_flags(TASK_PCHAN_B, 4, pchan_b_rx_evt_flags_4);
        ret = 1;
        break;
    case 5:
        pchan_b.b4e_b6.b[1] = evt->code;
        if (!bufchain_read_farmem(9, evt->h, 0, &hdr, 15)) {
            B4E_RECLOG(0xf);
            pchan_b_read_hdr_verify5(evt->h, 4, 10);
            pchan_b_send_status_word(0x6f00);
            pchan_b.f.tx_aux_flag = 0;
            ret = 1;
            break;
        }
        if (hdr.kind_02 != 4) {
            B4E_RECLOG(0xe);
            pchan_b_read_hdr_verify5(evt->h, 4, 10);
            pchan_b_send_status_word(0x6f00);
            pchan_b.f.tx_aux_flag = 0;
            ret = 1;
            break;
        }
        if (hdr.body_len != 10) {
            B4E_RECLOG(0x10);
            pchan_b_read_hdr_verify5(evt->h, 4, 10);
            pchan_b_send_status_word(0x6700);
            pchan_b.f.tx_aux_flag = 0;
            ret = 1;
            break;
        }
        if (0 == desc_slot_get_field_0a(9, hdr.h)) {
            B4E_RECLOG(0xd);
            pchan_b_read_hdr_verify5(evt->h, 4, 10);
            pchan_b_send_status_word(0x6f00);
            pchan_b.f.tx_aux_flag = 0;
            ret = 1;
            break;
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
            ret = 0;
            break;
        }
        if (!pchan_b_tx_stream_proc_large()) {
            ret = 0;
            break;
        }
        pchan_b_tx_flow_release_owner();
        ret = 1;
        break;
    case 0xc:
        pchan_b.b4e_b6.b[3] = evt->code;
        if (b4e_tx_pend_flag.f.h94.l == 0) {
            B4E_RECLOG(0x11);
            ret = 1;
            break;
        }
        task_clear_flags(TASK_PCHAN_B, 2);
        pchan_b.f.rx_frame_count = 0;
        desc_pool_release(9, &b4e_tx_pend_flag.f.h94.l);
        b4e_tx_pend_flag.f.h94.l = 0;
        if (b4e_tx_pend_flag.f.tx_hold_flag != 0 && b4e_tx_pend_flag.f.h90.l == 0) {
            pchan_b_send_status_word(0x9000);
            pchan_b.f.tx_aux_flag = 0;
            b4e_tx_pend_flag.f.pending_flag = 0;
            b4e_tx_pend_flag.f = b4e_tmpl_5006;
            pchan_b.b4e_b6 = b4e_tmpl_5000;
            pchan_b.b4e_b6.b[0] = 2;
            task_set_flags(TASK_PCHAN_B, 2, pchan_b_rx_evt_flags_2);
            ret = 1;
            break;
        }
        if (!pchan_b_tx_stream_proc_large()) {
            ret = 0;
            break;
        }
        pchan_b_tx_flow_release_owner();
        ret = 1;
        break;
    case 0xd:
        pchan_b.b4e_b6.b[3] = evt->code;
        if (b4e_tx_pend_flag.f.h94.l == 0) {
            B4E_RECLOG(0x11);
            ret = 1;
            break;
        }
        task_clear_flags(TASK_PCHAN_B, 2);
        if (pchan_b.f.rx_frame_count < pchan_b_rx_count_max) {
            pchan_b.f.rx_frame_count++;
            h2 = desc_pool_acquire(9);
            if (!bufchain_write_stream_ext(9, b4e_tx_pend_flag.f.h94.l, 0, 0xffff, h2, 0)) {
                B4E_RECLOG(1);
                desc_pool_release(9, &h2);
                pchan_b_close_link();
                return 0;   /* the one direct exit (the ROM skips the result byte here) */
            }
            desc_lookup_set_deadline(9, h2, 1, 0xffff);              /* 2.12: results not kept */
            bufchain_read_seq(9, h2, &b, 1);
            desc_lookup_set_deadline(9, h2, 1, 0xffff);
            bufchain_write_seq(9, h2, &b, 1);
            pchan_b_submit_outq4(&h2);
            pchan_b.f.rx_state = 2;
            task_set_flags(TASK_PCHAN_B, 2, pchan_b_tx_evt_flags);
        } else {
            desc_request_submit(4);
            pchan_b.f.rx_state = 5;
            pchan_b.b4e_b6 = b4e_tmpl_5000;
            pchan_b.b4e_b6.b[0] = 3;
            task_set_flags(TASK_PCHAN_B, 4, pchan_b_rx_evt_flags_4);
        }
        ret = 1;
        break;
    case 4:
    case 0xe:
        if (evt->code == 4)
            pchan_b.b4e_b6.b[1] = evt->code;
        else
            pchan_b.b4e_b6.b[3] = evt->code;
        task_clear_flags(TASK_PCHAN_B, 2);
        if (evt->code != 0xe) {
            desc_request_submit(4);
            pchan_b.f.rx_state = 5;
        }
        pchan_b.b4e_b6 = b4e_tmpl_5000;
        pchan_b.b4e_b6.b[0] = 3;
        task_set_flags(TASK_PCHAN_B, 4, pchan_b_rx_evt_flags_4);
        ret = 1;
        break;
    default:
        B4E_RECLOG(0x12);
        if (evt->code == 6) {
            pchan_b_read_hdr_verify5(evt->h, 4, 10);
            pchan_b_send_status_word(0x970f);   /* ISO status word to the peer */
        }
        ret = 1;
        break;
    }
    return ret;
}

uint8_t pchan_b_sess_cmd1_rx_large(b4e_evt2_t *evt)
{
    uint8_t ok;
    uint8_t x;
    uint8_t ret = 0;   /* 2.12: single exit, result byte set on every path */
    b4e_hdr15_t hdr;
    uint8_t rec[12];
    switch (evt->code) {
    case 1:
        pchan_b.b4e_b6.b[1] = evt->code;
        task_clear_flags(TASK_PCHAN_B, 3);
        desc_request_submit(4);
        pchan_b.f.rx_state = 5;
        pchan_b.b4e_b6 = b4e_tmpl_5000;
        pchan_b.b4e_b6.b[0] = 3;
        task_set_flags(TASK_PCHAN_B, 4, pchan_b_rx_evt_flags_4);
        ret = 1;
        break;
    case 2:
        pchan_b.b4e_b6.b[1] = evt->code;
        if (!pchan_b_rx_pull_respond(1)) {
            event_log_post_alt(B4E_LOGMOD, 0x13, 0, 0);
            ret = 0;
            break;
        }
        pchan_b_rx_flow_ack_peer();
        ret = 1;
        break;
    case 6:
        pchan_b.b4e_b6.b[1] = evt->code;
        if (!bufchain_read_farmem(9, evt->h, 0, &hdr, 15)) {
            B4E_RECLOG(10);
            pchan_b_send_status_word(0x6f00);
            pchan_b.f.tx_aux_flag = 1;
            ret = 1;
            break;
        }
        if (hdr.body_len != 10) {
            event_log_post_alt(B4E_LOGMOD, 11, 15, &hdr);
            pchan_b_send_status_word(0x6700);
            pchan_b.f.tx_aux_flag = 1;
            ret = 1;
            break;
        }
        if (hdr.thr_0a > pchan_b_rx_threshold || hdr.lim_0c > pchan_b_rx_limit) {
            event_log_post_alt(B4E_LOGMOD, 9, 15, &hdr);
            pchan_b_send_status_word(0x6f00);
            pchan_b.f.tx_aux_flag = 1;
            ret = 1;
            break;
        }
        b4e_hold.f.hold_flag = 1;
        b4e_hold.f.rx_low_threshold = hdr.thr_0a;
        if (hdr.lim_0c == 0) {
            x = 1;
        } else {
            task_set_flags(TASK_PCHAN_B, 3, hdr.lim_0c);
            x = 0;
        }
        if (!pchan_b_rx_pull_respond(x)) {
            ret = 0;
            break;
        }
        pchan_b_rx_flow_ack_peer();
        ret = 1;
        break;
    case 7:
    case 8:
    case 9:
        pchan_b.b4e_b6.b[3] = evt->code;
        if (b4e_hold.f.rx_pending_flag) {
            B4E_RECLOG(0x11);
            ret = 1;
            break;
        }
        task_clear_flags(TASK_PCHAN_B, 2);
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
            ret = 0;
            break;
        }
        if (!pchan_b_rx_pull_respond(0)) {
            ret = 0;
            break;
        }
        pchan_b_rx_flow_ack_peer();
        ret = 1;
        break;
    case 10:
        pchan_b.b4e_b6.b[3] = evt->code;
        if (b4e_hold.f.rx_pending_flag) {
            B4E_RECLOG(0x11);
            ret = 1;
            break;
        }
        task_clear_flags(TASK_PCHAN_B, 2);
        if (pchan_b.f.rx_frame_count < pchan_b_rx_count_max_alt) {
            pchan_b.f.rx_frame_count++;
            desc_request_submit(0x15);
            pchan_b.f.rx_state = 4;
            task_set_flags(TASK_PCHAN_B, 2, pchan_b_rx_evt_flags_2);
        } else {
            desc_request_submit(4);
            pchan_b.f.rx_state = 5;
            pchan_b.b4e_b6 = b4e_tmpl_5000;
            pchan_b.b4e_b6.b[0] = 3;
            task_set_flags(TASK_PCHAN_B, 4, pchan_b_rx_evt_flags_4);
        }
        ret = 1;
        break;
    case 4:
    case 0xe:
        if (evt->code == 4)
            pchan_b.b4e_b6.b[1] = evt->code;
        else
            pchan_b.b4e_b6.b[3] = evt->code;
        task_clear_flags(TASK_PCHAN_B, 2);
        task_clear_flags(TASK_PCHAN_B, 3);
        if (evt->code != 0xe) {
            desc_request_submit(4);
            pchan_b.f.rx_state = 5;
        }
        pchan_b.b4e_b6 = b4e_tmpl_5000;
        pchan_b.b4e_b6.b[0] = 3;
        task_set_flags(TASK_PCHAN_B, 4, pchan_b_rx_evt_flags_4);
        ret = 1;
        break;
    default:
        B4E_RECLOG(0x12);
        if (evt->code == 5) {
            pchan_b_read_hdr_verify5(evt->h, 4, 10);
            pchan_b_send_status_word(0x970f);   /* ISO status word to the peer */
        }
        ret = 1;
        break;
    }
    return ret;
}

uint8_t pchan_b_sess_cmd3_4_close(pchan_evt_t *evt)
{
    uint8_t rec[12];   /* the pchan_b_state_tbl dispatch table is the data row after this function */
    uint8_t ret = 0;   /* 2.12: single exit, result byte (lowest frame slot) set on every path */
    switch (evt->code) {
    case 3:
        pchan_b.f.close_code = evt->code;
        pchan_b_state_init(4);
        pchan_b_clear_wait_flags();
        pchan_mgr_status_evt_hdlr(2);
        ret = 0;
        break;
    case 4:
    case 0xe:
        ret = 1;
        break;
    default:
        *(pchan_b_state_t *)&rec[0] = pchan_b.f;
        *(b4e_b6_t *)&rec[6] = *(b4e_b6_t *)evt;
        event_log_post_alt(B4E_LOGMOD, 0x12, 12, rec);
        if (evt->code == 5 || evt->code == 6) {
            pchan_b_read_hdr_verify5(*(uint32_t *)((uint8_t *)evt + 2), 4, 10);
            pchan_b_send_status_word(0x970f);   /* ISO status word to the peer (2.11 source spelled it as a RAM address) */
        }
        ret = 1;
        break;
    }
    return ret;
}

/* pchan_b_state_tbl @ 4e:6baf-6bb7: typed data at its ROM position (bank CODE) */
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
