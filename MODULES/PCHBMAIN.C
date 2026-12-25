/* PCHBMAIN.C -- Protocol channel B: status/event/inq/outq templates, ops thunks.
 * Window 4b, logical 5000-6A32; 24 C function(s), 1 assembly routine(s).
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
#include "KERNEL.H"
#include "PCHAN.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "BLKQUEUE.H"
#include "BUFCHAIN.H"
#include "DSCPOOL.H"
#include "PCHBMAIN.H"
#include "PCHOPTHK.H"
/* prototypes from KIPC.H, PERMSG.H, PLKFRAME.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_evt_clear_locked(uint8_t task);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */




struct b4b_params { uint8_t kind; uint16_t stash; };

#include <STRING.H>











/* ---- functions this module calls ---- */
extern uint8_t bufchain_read_seq(uint8_t cls, uint32_t h, void *dst, uint16_t n);
extern uint8_t bufchain_write_seq(uint8_t cls, uint32_t h, const void *src, uint16_t n);
extern uint8_t desc_lookup_set_deadline(uint8_t cls, uint32_t h, uint8_t mode, int16_t delta);
extern uint32_t desc_pool_acquire(uint8_t cls);
extern void desc_pool_release(uint8_t cls, uint32_t *p);
extern void desc_pool_release_alt(uint8_t cls, uint32_t *p);
extern uint8_t desc_set_payload(uint8_t cls, uint32_t h, const uint8_t *src, uint8_t len);
extern uint16_t desc_slot_get_field_0a(uint8_t cls, uint32_t h);
extern void event_log_post_alt2(uint8_t module, uint8_t code, uint8_t len, const void *arg);
extern void event_log_post_alt(uint16_t a, uint16_t b, uint16_t c, void *d);
extern uint8_t  pchan_b_sess_event_disp();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint16_t  swap_byte_pair();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void task_clear_flags(uint8_t task, uint16_t val);
extern void task_set_flags(uint16_t a, uint16_t b, uint16_t c);
extern void task_signal_alt(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
void pchan_b_op_fwd_rd_chain_cmd(uint16_t a);
void b4b_wrap_36e8_5028(uint16_t arg1);
char pchan_b_enqueue_tx_and_signal(bufh_t *h, pchan_inq_t *q);
void pchan_b_queue_commit(uint32_t *vp, uint8_t *q);
void pchan_b_queue_drain(uint8_t *p);
uint8_t pchan_b_unescape_byte(uint8_t prefix, uint8_t c, uint8_t *out);
void pchan_b_unescape_buf(uint8_t *pend_flag, uint8_t *pend_byte, const uint8_t *src, uint16_t n, uint8_t *dst, uint16_t *cap);
uint32_t pchan_b_dequeue_next_rx(pchan_inq_t *q);
uint8_t pchan_b_rx_parse_header(pchan_evt_t *out);
void pchan_b_rx_commit_frame(uint16_t remaining, uint32_t h);
uint8_t pchan_b_rx_frame_decode(pchan_evt_t *out);
void pchan_b_state_init(uint8_t mode);
void pchan_b_clear_wait_flags(void);
void pchan_b_close_link(void);
void pchan_b_submit_outq3(bufh_t *h);
void pchan_b_submit_outq4(bufh_t *h);
void card_msg_0f09_send_wait_b(uint16_t code);
uint8_t pchan_b_open_request(uint8_t arg1, uint8_t arg2);
uint8_t pchan_b_params_fill_mode2(uint8_t mode, uint8_t *out);
uint8_t pchan_b_close_request(uint8_t arg1);
void pchan_b_flush_request(uint8_t arg1);
void pchan_b_send_queue3(bufh_t *h);
void pchan_b_send_queue4(bufh_t *h);
uint16_t pchan_b_task_main(void);

/* b_status_tmpl @ 4b:5000-5006: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const pchan_b_state_t b_status_tmpl = { 0x04, 0x0f, 0x06, 0x0f, 0x06, 0x00 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* pchan_b_ev_tmpl_5006 @ 4b:5006-500c: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const pchan_evt_t pchan_b_ev_tmpl_5006 = { 0x0f, 3, { 0, 0 } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* b_inq_tmpl @ 4b:500c-5012: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const pchan_inq_t b_inq_tmpl = { 0, 0, 0, 0 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void pchan_b_op_fwd_rd_chain_cmd(uint16_t a) { pchan_mgr_rd_chain_cmd_hdlr(a); }

void b4b_wrap_36e8_5028(uint16_t arg1)
{
    pchan_mgr_tx_line_or_drop(arg1);
}

/* b_outq_tmpl @ 4b:503e-5043: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const pchan_outq_t b_outq_tmpl = { 0, 0, 0 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* b_blk_tmpl_5043 @ 4b:5043-504d: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const b_blk10_t b_blk_tmpl_5043 = { { 0 } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* b_blk_tmpl_504d @ 4b:504d-5057: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const b_blk10_t b_blk_tmpl_504d = { { 0 } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* b_rx_tmpl_5057 @ 4b:5057-5062: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const b_rx_blk_t b_rx_tmpl_5057 = { { 0 } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* b4b_gap_5062 (4b:5062): hand-written routine in ASM\PCHBMAIN.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
void b4b_gap_5062()
{
#asm
	.include	"ASM\PCHBMAIN.ASI"
#endasm
}

char pchan_b_enqueue_tx_and_signal(bufh_t *h, pchan_inq_t *q)
{
    if (!svc6_enqueue_tail(BUF_CLASS, q->id, *(uint32_t *)h)) {
        event_log_post_alt2(PCHAN_B_LOGMOD, 3, 6, q);
        desc_pool_release(BUF_CLASS, h);
        *(uint32_t *)h = 0;
    } else {
        q->count++;
        if (!(q->signalled)) {
            task_signal(PCHAN_B_TASK, q->evmask);
            q->signalled = 1;
        }
    }
}

void pchan_b_queue_commit(uint32_t *vp, uint8_t *q)
{
    uint8_t r;
    if (q[2] != 0) {
        if (svc6_enqueue_tail(9, *(uint16_t *)q, *vp) == 0) {
            event_log_post_alt(0xa, 4, 5, q);
            desc_pool_release_alt(9, vp);
            *vp = 0;
        } else {
            q[2]++;
        }
        return;
    }
    r = ((uint8_t (*)(uint32_t *))(uintptr_t)*(uint16_t *)(q + 3))(vp);
    if (r != 0)
        return;
    if (*vp == 0) {
        event_log_post_alt(0xa, 0x1a, 5, q);
        return;
    }
    if (svc6_enqueue_tail(9, *(uint16_t *)q, *vp) == 0) {
        event_log_post_alt(0xa, 4, 5, q);
        desc_pool_release_alt(9, vp);
        *vp = 0;
    } else {
        q[2]++;
    }
}

void pchan_b_queue_drain(uint8_t *p)
{
    uint32_t acc;
    uint8_t  r;
    while (p[2] != 0) {
        acc = svc6_dequeue_head(9, *(uint16_t *)p);
        if (acc == 0) {
            event_log_post_alt(0xa, 0x1b, 5, p);
            pchan_b_close_link();
            return;
        }
        p[2]--;
        r = ((uint8_t (*)(uint32_t *))(uintptr_t)*(uint16_t *)(p + 3))(&acc);
        if (r != 0)
            continue;
        if (acc == 0) {
            event_log_post_alt(0xa, 0x1a, 5, p);
            continue;
        }
        if (svc6_enqueue_head(9, *(uint16_t *)p, acc) == 0) {
            event_log_post_alt(0xa, 7, 5, p);
            desc_pool_release_alt(9, &acc);
            return;
        }
        p[2]++;
        return;
    }
}

uint8_t pchan_b_unescape_byte(uint8_t prefix, uint8_t c, uint8_t *out)
{
    if (prefix == 0x1d) { *out = c - 0x40; return 1; }
    if (prefix == 0x1e) { *out = c - 0x80; return 1; }
    if (prefix == 0x1f) { *out = c + 0x40; return 1; }
    return 0;
}

void pchan_b_unescape_buf(uint8_t *pend_flag, uint8_t *pend_byte,
                          const uint8_t *src, uint16_t n, uint8_t *dst, uint16_t *cap)
{
    uint16_t i;
    const uint8_t *held;                 /* pointer to the held byte, or NULL */
    uint8_t out;

    if (*cap < n + 1U) {
        event_log_post_alt2(PCHAN_B_LOGMOD, 0x19, 2, cap);
        *cap = 0;
        return;
    }
    *cap = 0;
    if (*pend_flag) held = pend_byte; else held = 0;

    for (i = 0; i < n; src++, i++) {
        if (held == 0) {
            held = src;                  /* start holding */
            *pend_flag = 1; *pend_byte = *src;
        } else if (pchan_b_unescape_byte(*held, *src, &out)) {
            *dst++ = out; (*cap)++;
            held = 0; *pend_flag = 0;
        } else {
            *dst++ = *held; (*cap)++;
            held = src;
            *pend_flag = 1; *pend_byte = *src;
        }
    }
    if (*pend_flag && *pend_byte != 0x1d && *pend_byte != 0x1e && *pend_byte != 0x1f) {
        *dst = *pend_byte; (*cap)++;
        *pend_flag = 0;
    }
}

uint32_t pchan_b_dequeue_next_rx(pchan_inq_t *q)
{
    uint32_t h;
    if (q->count == 0) { event_log_post_alt2(PCHAN_B_LOGMOD, 0x11, 6, q); return 0; }
    h = svc6_dequeue_head(BUF_CLASS, q->id);
    if (h == 0) {
        event_log_post_alt2(PCHAN_B_LOGMOD, 0x12, 6, q);
        pchan_b_close_link();
        return 0;
    }
    q->count--;
    q->signalled = 0;
    if (q->count != 0) { task_signal(PCHAN_B_TASK, q->evmask); q->signalled = 1; }
    return h;
}

uint8_t pchan_b_rx_parse_header(pchan_evt_t *out)
{
    uint32_t h;
    uint8_t hdr[5], body[4];

    h = pchan_b_dequeue_next_rx(&b_cmdq_in);
    if (h == 0) { event_log_post_alt2(PCHAN_B_LOGMOD, 6, 0, 0); return 0; }

    if (!bufchain_read_farmem(BUF_CLASS, h, 0, hdr, 5)) {
        event_log_post_alt2(PCHAN_B_LOGMOD, 0xb, 0, 0);
        desc_pool_release(BUF_CLASS, (bufh_t *)&h);
        return 0;
    }
    if (hdr[2] != 0 && hdr[2] != 4) {
        event_log_post_alt2(PCHAN_B_LOGMOD, 0x17, 5, hdr);
        desc_pool_release(BUF_CLASS, (bufh_t *)&h);
        return 0;
    }
    if (*(uint16_t *)&hdr[3] < 4) {
        event_log_post_alt2(PCHAN_B_LOGMOD, 0xf, 5, hdr);
        desc_pool_release(BUF_CLASS, (bufh_t *)&h);
        card_msg_0f09_send_wait_b(0x6700);
        return 0;
    }
    if (!bufchain_read_farmem(BUF_CLASS, h, 5, body, 4)) {
        event_log_post_alt2(PCHAN_B_LOGMOD, 9, 0, 0);
        desc_pool_release(BUF_CLASS, (bufh_t *)&h);
        card_msg_0f09_send_wait_b(0x6700);
        return 0;
    }
    switch (body[1]) {
    case 0xfa:
        out->code = PCHAN_B_EV_CMD_FA;
        out->kind = 0;
        *(uint32_t *)((uint8_t *)out + 2) = h;
        return 1;
    case 0xfb:
        out->code = PCHAN_B_EV_CMD_FB;
        out->kind = 0;
        *(uint32_t *)((uint8_t *)out + 2) = h;
        return 1;
    default:
        event_log_post_alt2(PCHAN_B_LOGMOD, 0x22, 4, body);
        desc_pool_release(BUF_CLASS, (bufh_t *)&h);
        card_msg_0f09_send_wait_b(0x6d00);
        return 0;
    }
}

void pchan_b_rx_commit_frame(uint16_t remaining, uint32_t h)
{
    uint16_t have = desc_slot_get_field_0a(9, h);
    uint16_t len = desc_slot_get_field_0c(9, h);
    uint8_t  status;
    uint8_t  failed;
    uint32_t nh;

    if (remaining == 0 && len == have) {
        desc_pool_release(BUF_CLASS, (bufh_t *)&h);
        return;
    }
    nh = desc_pool_acquire(9);
    failed = 0;
    if (!desc_lookup_set_deadline(9, h, 2, remaining))        failed = 1;
    if (!bufchain_copy_seq(9, h, 0xffff, nh))            failed = 1;
    if (!desc_index_valid_check(9, h, &status, 1))            failed = 1;
    if (!desc_set_payload(9, nh, &status, 1))          failed = 1;
    desc_pool_release(BUF_CLASS, (bufh_t *)&h);
    if (!svc6_enqueue_head(9, b_dataq_in.id, nh))       failed = 1;

    if (failed) {
        event_log_post_alt2(PCHAN_B_LOGMOD, 0x15, 0, 0);
        desc_pool_release(BUF_CLASS, (bufh_t *)&nh);
    } else {
        b_dataq_in.count++;
        if (!b_dataq_in.signalled) {
            task_signal(PCHAN_B_TASK, b_dataq_in.evmask);
            b_dataq_in.signalled = 1;
        }
    }
}

uint8_t pchan_b_rx_frame_decode(pchan_evt_t *out)
{
    uint32_t h;
    uint8_t  status;
    uint16_t len;
    uint16_t pos;

    h = pchan_b_dequeue_next_rx(&b_dataq_in);
    if (h == 0) { event_log_post_alt2(PCHAN_B_LOGMOD, 5, 0, 0); return 0; }
    if (!desc_lookup_set_deadline(9, h, 0, 0)) {
        event_log_post_alt2(PCHAN_B_LOGMOD, 0xd, 0, 0);
        desc_pool_release(BUF_CLASS, (bufh_t *)&h);
        return 0;
    }
    len = desc_slot_get_field_0a(9, h);
    if (len == 0) {
        event_log_post_alt2(PCHAN_B_LOGMOD, 0x10, 0, 0);
        desc_pool_release(BUF_CLASS, (bufh_t *)&h);
        return 0;
    }
    if (!desc_index_valid_check(9, h, &status, 1)) {
        event_log_post_alt2(PCHAN_B_LOGMOD, 8, 0, 0);
        desc_pool_release(BUF_CLASS, (bufh_t *)&h);
        return 0;
    }
    if (b_rx_state != 0 && status != 0) {
        event_log_post_alt2(PCHAN_B_LOGMOD, 0x14, 1, &status);
        b_rx_err = 1;
    }

    pos = 0;
    while (pos < len) {
        uint8_t  chunk[0x20];
        uint16_t n;
        uint8_t  i;
        uint8_t *p;

        if (len - pos > 0x20) n = 0x20; else n = len - pos;
        if (!bufchain_read_seq(9, h, chunk, n)) {
            event_log_post_alt2(PCHAN_B_LOGMOD, 10, 0, 0);
            desc_pool_release(BUF_CLASS, (bufh_t *)&h);
            return 0;
        }
        pos += n;
        i = 0;
        p = chunk;

        while (i < n) {
            switch (b_rx_state) {
            case 0:
                while (i < n) {
                    if (*p == 0x02) {
                        b_rx_state = 1;
                        b_frame_h.l = desc_pool_acquire(9);
                        i++; p++;
                        if (status != 0) { event_log_post_alt2(PCHAN_B_LOGMOD, 0x14, 1, &status); b_rx_err = 1; }
                        break;
                    }
                    if (*p == 0x05) { i++; pchan_b_rx_commit_frame(-(n - i), h); out->code = PCHAN_B_EV_ENQ; return 1; }
                    if (*p == 0x06) { i++; pchan_b_rx_commit_frame(-(n - i), h); out->code = PCHAN_B_EV_ACK; return 1; }
                    if (*p == 0x15) { i++; pchan_b_rx_commit_frame(-(n - i), h); out->code = PCHAN_B_EV_NAK; return 1; }
                    if (*p == 0x04) { i++; pchan_b_rx_commit_frame(-(n - i), h); out->code = PCHAN_B_EV_EOT; return 1; }
                    i++; p++;
                }
                break;
            case 1: {
                uint8_t *start;
                uint8_t  cnt;
                uint8_t  tmp[0x21];
                uint16_t cap;

                start = p;
                cnt = 0;
                while (i < n) {
                    b_bcc ^= *p;
                    if (*p == 0x17 || *p == 0x03 || *p == 0x04) {
                        b_rx_state = 2;
                        b_term = *p;
                        i++; p++;
                        break;
                    }
                    cnt++; i++; p++;
                    b_rx_count++;
                    if (b_rx_count > 0xfd) {
                        pchan_b_rx_commit_frame(-(n - i), h);
                        if (b_frame_h.l != 0) desc_pool_release(BUF_CLASS, &b_frame_h.h);
                        *(b_rx_blk_t *)&b_rx_state = b_rx_tmpl_5057;
                        out->code = PCHAN_B_EV_BAD_FRAME;
                        return 1;
                    }
                }
                cap = 0x21;
                pchan_b_unescape_buf(&b_esc_pending, &b_esc_byte, start, cnt, tmp, &cap);
                if (cap != 0) {
                    if (!bufchain_write_seq(9, b_frame_h.l, tmp, cap)) {
                        event_log_post_alt2(PCHAN_B_LOGMOD, 0xe, 2, &cap);
                        b_rx_err = 1;
                    }
                }
                if (b_rx_state != 2) break;
                if (i >= n) break;
            }
            case 2:
                if (b_bcc != *p || b_esc_pending != 0 || b_rx_err != 0) {
                    i++;
                    pchan_b_rx_commit_frame(-(n - i), h);
                    if (b_frame_h.l != 0) desc_pool_release(BUF_CLASS, &b_frame_h.h);
                    *(b_rx_blk_t *)&b_rx_state = b_rx_tmpl_5057;
                    out->code = PCHAN_B_EV_BAD_FRAME;
                } else {
                    i++;
                    pchan_b_rx_commit_frame(-(n - i), h);
                    if (b_term == 0x17)      out->code = PCHAN_B_EV_FRAME_ETB;
                    else if (b_term == 0x03) out->code = PCHAN_B_EV_FRAME_ETX;
                    else                     out->code = PCHAN_B_EV_FRAME_EOT;
                    out->kind = 2;
                    *(uint32_t *)((uint8_t *)out + 2) = b_frame_h.l;
                    *(b_rx_blk_t *)&b_rx_state = b_rx_tmpl_5057;
                }
                return 1;
            default:
                event_log_post_alt2(PCHAN_B_LOGMOD, 0x1e, 1, &b_rx_state);
                pchan_b_rx_commit_frame(-(n - i), h);
                if (b_frame_h.l != 0) desc_pool_release(BUF_CLASS, &b_frame_h.h);
                *(b_rx_blk_t *)&b_rx_state = b_rx_tmpl_5057;
                return 0;
            }
        }
    }
    desc_pool_release(BUF_CLASS, (bufh_t *)&h);
    return 0;
}

void pchan_b_state_init(uint8_t mode)
{
    uint16_t id;

    switch (mode) {
    case 0:
    case 1:
    case 2:
        pchan_b.f = b_status_tmpl;
        b_cmdq_in = b_inq_tmpl;
        b_cmdq_in.id = svc6_queue_create(BUF_CLASS);
        b_cmdq_in.evmask = 2;
        b_dataq_in = b_inq_tmpl;
        b_dataq_in.id = svc6_queue_create(BUF_CLASS);
        b_dataq_in.evmask = 4;
        b_outq3 = b_outq_tmpl;
        b_outq3.id = svc6_queue_create(BUF_CLASS);
        b_outq3.deliver = (uint16_t)pchan_b_op_fwd_rd_chain_cmd;
        b_outq4 = b_outq_tmpl;
        b_outq4.id = svc6_queue_create(BUF_CLASS);
        b_outq4.deliver = (uint16_t)b4b_wrap_36e8_5028;
        b4e_tx_pend_flag.blk10 = b_blk_tmpl_5043;
        b4e_hold.blk10 = b_blk_tmpl_504d;
        *(b_rx_blk_t *)&b_rx_state = b_rx_tmpl_5057;
        break;
    default:
        event_log_post_alt2(PCHAN_B_LOGMOD, 0x20, 1, &mode);
    case 3:
    case 4:
        pchan_b.f = b_status_tmpl;
        b4b_gap_5062(b_cmdq_in.id, 4, 10);
        id = b_cmdq_in.id;
        b_cmdq_in = b_inq_tmpl;
        b_cmdq_in.id = id;
        b_cmdq_in.evmask = 2;
        svc6_drain_queue(9, b_dataq_in.id);
        id = b_dataq_in.id;
        b_dataq_in = b_inq_tmpl;
        b_dataq_in.id = id;
        b_dataq_in.evmask = 4;
        b4b_gap_5062(b_outq3.id, 5, 5);
        id = b_outq3.id;
        b_outq3 = b_outq_tmpl;
        b_outq3.id = id;
        b_outq3.deliver = (uint16_t)pchan_b_op_fwd_rd_chain_cmd;
        svc6_drain_queue(9, b_outq4.id);
        id = b_outq4.id;
        b_outq4 = b_outq_tmpl;
        b_outq4.id = id;
        b_outq4.deliver = (uint16_t)b4b_wrap_36e8_5028;
        if (b4e_tx_pend_flag.f.h90.l != 0) desc_pool_release(BUF_CLASS, &b4e_tx_pend_flag.f.h90.h);
        if (b4e_tx_pend_flag.f.h94.l != 0) desc_pool_release(BUF_CLASS, &b4e_tx_pend_flag.f.h94.h);
        b4e_tx_pend_flag.blk10 = b_blk_tmpl_5043;
        if (b4e_hold.f.h8a.l != 0) desc_pool_release(BUF_CLASS, &b4e_hold.f.h8a.h);
        b4e_hold.blk10 = b_blk_tmpl_504d;
        if (b_frame_h.l != 0) desc_pool_release(BUF_CLASS, &b_frame_h.h);
        *(b_rx_blk_t *)&b_rx_state = b_rx_tmpl_5057;
        break;
    }
}

void pchan_b_clear_wait_flags(void)
{
    task_clear_flags(PCHAN_B_TASK, 1);
    task_clear_flags(PCHAN_B_TASK, 2);
    task_clear_flags(PCHAN_B_TASK, 4);
    task_evt_clear_locked(PCHAN_B_TASK);
}

void pchan_b_close_link(void)
{
    pchan_b_state_init(4);
    pchan_b_clear_wait_flags();
    pchan_mgr_status_evt_hdlr(2);
}

void pchan_b_submit_outq3(bufh_t *h) { pchan_b_queue_commit((uint32_t *)h, (uint8_t *)&b_outq3); }

void pchan_b_submit_outq4(bufh_t *h) { pchan_b_queue_commit((uint32_t *)h, (uint8_t *)&b_outq4); }

/* card_msg_0f09_send_wait_b: a card routine between pchan routines -- the ROM places it here (link order kept) */

void card_msg_0f09_send_wait_b(uint16_t code)
{
    uint8_t  msg[7];
    uint32_t h;

    msg[0] = 0x0f; msg[1] = 0x09; msg[2] = 0x01;
    *(uint16_t *)&msg[3] = 2;
    *(uint16_t *)&msg[5] = swap_byte_pair(code);
    h = desc_pool_acquire(BUF_CLASS);
    if (!bufchain_write_from_farmem(BUF_CLASS, h, 0, msg, 7)) {
        event_log_post_alt2(PCHAN_B_LOGMOD, 0xc, 2, &code);
        desc_pool_release(BUF_CLASS, (bufh_t *)&h);
        pchan_b_close_link();
        return;
    }
    pchan_b_queue_commit((uint32_t *)(bufh_t *)&h, (uint8_t *)&b_outq3);
}

uint8_t pchan_b_open_request(uint8_t arg1, uint8_t arg2)
{
    pchan_b_state_init(arg1);
    pchan_b_clear_wait_flags();
    if (arg1 != 3)
        return 0;
    if (arg2 != 2) {
        event_log_post_alt(0xa, 0x23, 1, &arg2);
        return 1;
    }
    pchan_b.f.session_state = 0;
    task_set_flags(0x35, 1, *(uint16_t *)0xb680);
    return 2;
}

uint8_t pchan_b_params_fill_mode2(uint8_t mode, uint8_t *out)
{
    if (mode == 2) {
        ((struct b4b_params *)out)->kind = 0x14;
        ((struct b4b_params *)out)->stash = 0x0101;
        return 0;
    }
    return 1;
}

uint8_t pchan_b_close_request(uint8_t arg1)
{
    if (pchan_b.f.session_state == 4) {
        event_log_post_alt(0xa, 1, 1, &arg1);
        return 0;
    }
    if (arg1 == 0) {
        task_signal_alt(0x35, 1);
        return 2;
    }
    if (arg1 > 1)
        event_log_post_alt(0xa, 0x13, 1, &arg1);
    pchan_b_state_init(4);
    pchan_b_clear_wait_flags();
    return 0;
}

void pchan_b_flush_request(uint8_t arg1)
{
    if (pchan_b.f.session_state == 4) {
        event_log_post_alt(0xa, 2, 1, &arg1);
    } else {
        switch (arg1) {
        case 3: pchan_b_queue_drain((uint8_t *)&b_outq3); break;
        case 4: pchan_b_queue_drain((uint8_t *)&b_outq4); break;
        default: event_log_post_alt(0xa, 0x1f, 1, &arg1); break;
        }
    }
}

void pchan_b_send_queue3(bufh_t *h)
{
    if (!h || *(uint32_t *)h == 0) { event_log_post_alt2(PCHAN_B_LOGMOD, 0x18, 0, 0); return; }
    if (pchan_b.f.session_state == PCHAN_B_CLOSED) {
        event_log_post_alt2(PCHAN_B_LOGMOD, 0x1d, 0, 0);
        desc_pool_release(BUF_CLASS, h); *(uint32_t *)h = 0;
        return;
    }
    pchan_b_enqueue_tx_and_signal(h, &b_cmdq_in);
}

void pchan_b_send_queue4(bufh_t *h)
{
    if (!h || *(uint32_t *)h == 0) { event_log_post_alt2(PCHAN_B_LOGMOD, 0x16, 0, 0); return; }
    if (pchan_b.f.session_state == PCHAN_B_CLOSED) {
        event_log_post_alt2(PCHAN_B_LOGMOD, 0x1c, 0, 0);
        desc_pool_release(BUF_CLASS, h); *(uint32_t *)h = 0;
        return;
    }
    pchan_b_enqueue_tx_and_signal(h, &b_dataq_in);
}

uint16_t pchan_b_task_main(void)
{
    uint8_t     rec[10];
    uint8_t     unhandled = 1;
    pchan_evt_t ev;

#define B_EV(cond, c) if (cond) { unhandled = 0; ev = pchan_b_ev_tmpl_5006; ev.code = (c); if (!pchan_b_sess_event_disp(&ev)) return 0; }

    B_EV(event_grp0.b.ctl_events & 1, 0)
    B_EV(event_grp0.b.ctl_events & 2, 1)
    B_EV(event_grp0.b.ctl_events & 4, 2)
    B_EV(event_grp0.b.ctl_events & 8, 3)
    B_EV(event_grp23.w & 1, 4)
    if (event_grp23.w & 0x02) {
        unhandled = 0;
        ev = pchan_b_ev_tmpl_5006;
        if (pchan_b_rx_parse_header(&ev) && !pchan_b_sess_event_disp(&ev)) return 0;
    }
    if (event_grp23.w & 0x04) {
        unhandled = 0;
        ev = pchan_b_ev_tmpl_5006;
        if (pchan_b_rx_frame_decode(&ev) && !pchan_b_sess_event_disp(&ev)) return 0;
    }
    if (unhandled) {
        *(uint16_t *)&rec[0] = event_grp23.w;
        rec[2] = event_grp0.b.ctl_events; rec[3] = event_grp0.b.line_call_status_flags; rec[4] = pchan_b.f.session_state;
        event_log_post_alt2(PCHAN_B_LOGMOD, 0x21, 5, rec);
    }
    return 0;
#undef B_EV
}
