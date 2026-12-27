/* PCHASESS.C -- Protocol channel A session start-up, stream window send and session commands.
 * 7 C function(s).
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
#include "CARD.H"
#include "GLOBALS.H"
#include "BUFCHAIN.H"
#include "DSCPOOL.H"
#include "PCHASESS.H"
#include "PCHOPTHK.H"
/* prototypes from EVLOGPST.H, KIPC.H, PCHAMAIN.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void pchan_a_build_data_frame(uint8_t mode, uint8_t end_char, uint8_t want_xon, bufh_t *payload);
extern void pchan_a_clear_wait_flags(void);
extern void pchan_a_close_link(void);
extern void pchan_a_cmd_04_and_data(bufh_t *file_info);
extern void pchan_a_cmd_08_no_args(void);
extern void pchan_a_cmd_0b_4args(const uint8_t a[4]);
extern void pchan_a_cmd_10_no_args(void);
extern void pchan_a_cmd_send_tmpl_259(void);
extern void pchan_a_cmd_send_tmpl_25c(void);
extern void pchan_a_purge_outq4(void);
extern void pchan_a_send_status_word(uint16_t code);
extern void pchan_a_send_zrqinit_hex(void);
extern void pchan_a_state_init(uint8_t mode);

typedef union { uint32_t l; uint8_t b[4]; } b48_u32_t;

typedef struct { pchan_a_state_t a; b48_hdr6_t b; } b48_rec12_t;

typedef union { uint16_t w; uint8_t b[2]; } b48_u16_t;

typedef struct { uint8_t x[3]; uint16_t w; } b48_p3w_t;

#define B48_FILL_REC() rec.a = pchan_a.f; rec.b = *(b48_hdr6_t *)evt

typedef b48_hdr6_t b48_b6_t;

typedef union { uint32_t l; uint8_t b[4]; } b48_u32u_t;

/* ---- functions this module calls ---- */
extern void event_log_post();
extern void pchan_a_cmd_03_4args(uint8_t *p);
extern void pchan_a_cmd_0a_4args(uint8_t *a);
extern void task_clear_flags(int a, int b);
extern void task_set_flags(int a, int b, int c);
extern void task_signal(int a, int b);

/* ---- functions defined in this module ---- */
uint8_t pchan_a_stream_window_send(void);
uint8_t pchan_a_session_startup_handler(b48_evt32_t *evt);
uint8_t pchan_a_sess_cmd5_7_hdlr(b48_evt32_t *evt);
uint8_t pchan_a_sess_cmd2_hdlr_large(b48_evt32_t *evt);
uint8_t pchan_a_sess_cmd_sw_hdr_cp(b48_evt32_t *evt);
uint8_t pchan_session_cmd3_close(b48_evt32_t *evt);
uint8_t pchan_a_sess_event_disp(b48_evt32_t *evt);

/* pchan_a_sess_hdr_init @ 48:5000-5006: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const b48_hdr6_t pchan_a_sess_hdr_init = { { 0x05, 0x14, 0x13, 0x14, 0x13, 0x00 } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* pchan_a_req_pad_init @ 48:5006-5008: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const b48_hdr2_t pchan_a_req_pad_init = { { 0x00, 0x00 } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

uint8_t pchan_a_stream_window_send(void)
{
    uint8_t ok;
    uint16_t rem;
    uint16_t len6;
    uint16_t sz;
    uint16_t n;
    uint32_t h1;
    uint32_t h2;
    b48_u32_t t;
    uint8_t a[4];

    if (a_session_blk.win_sent >= a_session_blk.stream_window_max)
        return 1;
    len6 = desc_slot_get_field_0a(9, a_session_blk.h4b.l);
    if (a_session_blk.stream_hold_flag == 0) {
        if (len6 < a_session_blk.stream_window_size + a_session_blk.stream_window_count)
            return 0;
    }
    if (a_session_blk.win_sent == 0) {
        t.l = a_session_blk.tx_stream_pos;
        a[0] = t.b[0];
        a[1] = t.b[1];
        a[2] = t.b[2];
        a[3] = t.b[3];
        pchan_a_cmd_0a_4args(a);
        pchan_a.f.cmd_state = 0x0b;
    }
    rem = a_session_blk.stream_window_max - a_session_blk.win_sent;
    n = a_session_blk.stream_window_size;
    if (n > rem)
        n = rem;
    if (n > len6)
        n = len6;
    h1 = desc_pool_acquire(9);
    h2 = desc_pool_acquire(9);
    ok = 0;
    if (!bufchain_write_stream_ext(9, a_session_blk.h4b.l, 0, n, h1, 0))
        ok = 1;
    if (len6 > n) {
        if (!bufchain_write_stream_ext(9, a_session_blk.h4b.l, n, len6 - n, h2, 0))
            ok = 1;
    }
    if (ok) {
        event_log_post(9, 3, 6, &pchan_a.f);
        desc_pool_release(9, &h1);
        desc_pool_release(9, &h2);
        pchan_a_close_link();
        return 2;
    }
    desc_pool_release(9, &a_session_blk.h4b.l);
    a_session_blk.h4b.l = h2;
    ok = 0;
    sz = desc_slot_get_field_0a(9, a_session_blk.h4f.l);
    if (!bufchain_write_stream_ext(9, h1, 0, n, a_session_blk.h4f.l, sz)) {
        event_log_post(9, 6, 6, &pchan_a.f);
        pchan_a_close_link();
        return 2;
    }
    a_session_blk.tx_stream_pos += n;
    a_session_blk.win_sent += n;
    if (0 == desc_slot_get_field_0a(9, a_session_blk.h4b.l)) {
        pchan_a_build_data_frame(0, 0x68, 0, &h1);
        pchan_a.f.cmd_state = 0x0c;
        t.l = a_session_blk.tx_stream_pos;
        a[0] = t.b[0];
        a[1] = t.b[1];
        a[2] = t.b[2];
        a[3] = t.b[3];
        pchan_a_cmd_0b_4args(a);
        pchan_a.f.cmd_state = 0x10;
        task_set_flags(TASK_PCHAN_A, 3, pchan_a_task_evt_flags_3);
        return 1;
    }
    if (a_session_blk.win_sent < a_session_blk.stream_window_max) {
        pchan_a_build_data_frame(0, 0x69, 0, &h1);
        pchan_a.f.cmd_state = 0x0d;
        if (a_session_blk.stream_hold_flag != 0 || len6 > a_session_blk.stream_window_size) {
            if (a_session_blk.send_started_flag == 0) {
                task_signal(TASK_PCHAN_A, 4);
                a_session_blk.send_started_flag = 1;
            }
            return 1;
        }
        return 0;
    }
    pchan_a_build_data_frame(0, 0x6b, 0, &h1);
    pchan_a.f.cmd_state = 0x0f;
    task_set_flags(TASK_PCHAN_A, 3, pchan_a_task_evt_flags_3);
    return 1;
}

uint8_t pchan_a_session_startup_handler(b48_evt32_t *evt)
{
    b48_rec12_t rec;
    uint8_t buf[5];
    b48_u16_t u;
    uint8_t flags;

    uint8_t ret = 0;

    switch (evt->code) {
    case 4:
        pchan_a.f.close_code_a = evt->code;
        task_set_flags(TASK_PCHAN_A, 1, pchan_a_task_evt_flags_1);
        ret = 1; break;
    case 0:
        pchan_a.f.close_code_a = evt->code;
        pchan_a_cmd_send_tmpl_259();
        pchan_a.f.cmd_state = 6;
        pchan_a_send_zrqinit_hex();
        pchan_a.f.cmd_state = 7;
        task_set_flags(TASK_PCHAN_A, 2, pchan_a_task_evt_flags_2);
        ret = 1; break;
    case 1:
        pchan_a.f.close_code_a = evt->code;
        if (pchan_a.f.retry_count < pchan_a_session_limit_a) {
            pchan_a.f.retry_count++;
            pchan_a_cmd_send_tmpl_259();
            pchan_a.f.cmd_state = 6;
            pchan_a_send_zrqinit_hex();
            pchan_a.f.cmd_state = 7;
            task_set_flags(TASK_PCHAN_A, 2, pchan_a_task_evt_flags_2);
            ret = 1; break;
        }
        rec.a = pchan_a.f;
        rec.b = *(b48_hdr6_t *)evt;
        event_log_post(9, 0x0f, 12, &rec);
        pchan_a_close_link();
        ret = 0; break;
    case 0x13:
        pchan_a.f.close_code_b = evt->code;
        if (evt->kind != 3) {
            rec.a = pchan_a.f;
            rec.b = *(b48_hdr6_t *)evt;
            event_log_post(9, 1, 12, &rec);
            ret = 1; break;
        }
        if (!bufchain_read_farmem(9, evt->h, 0, buf, 5)) {
            rec.a = pchan_a.f;
            rec.b = *(b48_hdr6_t *)evt;
            event_log_post(9, 7, 12, &rec);
            ret = 1; break;
        }
        pchan_a_cmd_03_4args(&buf[1]);
        pchan_a.f.cmd_state = 8;
        ret = 1; break;
    case 0x0b:
        pchan_a.f.close_code_b = evt->code;
        if (evt->kind != 3) {
            rec.a = pchan_a.f;
            rec.b = *(b48_hdr6_t *)evt;
            event_log_post(9, 1, 12, &rec);
            ret = 1; break;
        }
        if (!bufchain_read_farmem(9, evt->h, 0, buf, 5)) {
            rec.a = pchan_a.f;
            rec.b = *(b48_hdr6_t *)evt;
            event_log_post(9, 7, 12, &rec);
            ret = 1; break;
        }
        u.b[0] = buf[1];
        u.b[1] = buf[2];
        if (u.w == 0 || u.w > pchan_a_window_max)
            a_session_blk.stream_window_max = pchan_a_window_max;
        else
            a_session_blk.stream_window_max = u.w;
        a_session_blk.stream_window_size = a_session_blk.stream_window_max / pchan_a_window_divisor_a;
        a_session_blk.stream_window_max = pchan_a_window_divisor_a * a_session_blk.stream_window_size;
        a_session_blk.stream_window_count = a_session_blk.stream_window_size / pchan_a_window_divisor_b;
        if (a_session_blk.stream_window_max == 0 || a_session_blk.stream_window_size == 0 || a_session_blk.stream_window_count == 0) {
            event_log_post(9, 0x16, 0x22, &a_session_blk.stream_window_max);
            ret = 1; break;
        }
        flags = buf[4];
        a_session_blk.opt_flag_bit0 = flags & 0x01;
        a_session_blk.opt_flag_bit1 = flags & 0x02;
        a_session_blk.escape_ctl = flags & 0x40;
        task_clear_flags(TASK_PCHAN_A, 2);
        pchan_mgr_status_evt_hdlr(0);
        pchan_a.hdr6 = pchan_a_sess_hdr_init;
        pchan_a.f.session_state = 1;
        ret = 1; break;
    case 0x0e:
        pchan_a.f.close_code_b = evt->code;
        ret = 1; break;
    case 5:
    case 0x0a:
    case 0x0f:
    case 0x12:
        if (evt->code == 5)
            pchan_a.f.close_code_a = evt->code;
        else
            pchan_a.f.close_code_b = evt->code;
        if (evt->code == 0x0a) {
            pchan_a_cmd_10_no_args();
            pchan_a.f.cmd_state = 0x11;
        }
        task_clear_flags(TASK_PCHAN_A, 2);
        pchan_a.hdr6 = pchan_a_sess_hdr_init;
        pchan_a.f.session_state = 4;
        pchan_a_cmd_08_no_args();
        pchan_a.f.cmd_state = 0x0a;
        task_set_flags(TASK_PCHAN_A, 4, pchan_a_task_evt_flags_4);
        ret = 1; break;
    default:
        rec.a = pchan_a.f;
        rec.b = *(b48_hdr6_t *)evt;
        event_log_post(9, 0x1b, 12, &rec);
        if (evt->code == 7 || evt->code == 8 || evt->code == 9)
            pchan_a_send_status_word(0x970f);
        ret = 1; break;
    }
    return ret;
}

uint8_t pchan_a_sess_cmd5_7_hdlr(b48_evt32_t *evt)
{
    b48_rec12_t rec;
    uint8_t buf[12];
    b48_p3w_t *p;
    uint16_t q;
    uint32_t h;
    b48_hdr2_t pad;

    uint8_t ret = 0;

    switch (evt->code) {
    case 7:
        pchan_a.f.close_code_a = evt->code;
        if (evt->kind != 0) {
            B48_FILL_REC();
            event_log_post(9, 1, 12, &rec);
            pchan_a_send_status_word(0x6f00);
            pchan_a.f.cmd_status = 1;
            ret = 1; break;
        }
        if (!bufchain_read_farmem(9, evt->h, 0, buf, 12)) {
            B48_FILL_REC();
            event_log_post(9, 9, 12, &rec);
            pchan_a_send_status_word(0x6f00);
            pchan_a.f.cmd_status = 1;
            ret = 1; break;
        }
        p = (b48_p3w_t *)buf;
        if (-12 + p->w + 5 + 1 > 0x14) {
            B48_FILL_REC();
            event_log_post(9, 0x13, 12, &rec);
            pchan_a_send_status_word(0x6700);
            pchan_a.f.cmd_status = 1;
            ret = 1; break;
        }
        q = -12 + p->w + 5 + 1;
        if (q + 1 != buf[9]) {
            B48_FILL_REC();
            event_log_post(9, 0x15, 12, &rec);
            pchan_a_send_status_word(0x6700);
            pchan_a.f.cmd_status = 1;
            ret = 1; break;
        }
        if (buf[10] != 0) {
            B48_FILL_REC();
            event_log_post(9, 0x12, 12, &rec);
            pchan_a_send_status_word(0x9710);
            pchan_a.f.cmd_status = 1;
            ret = 1; break;
        }
        h = desc_pool_acquire(9);
        pad = pchan_a_req_pad_init;
        if (!bufchain_write_stream_ext(9, evt->h, 0x0b, q, h, 0) || !bufchain_write_from_farmem(9, h, q, &pad, 2)) {
            B48_FILL_REC();
            event_log_post(9, 2, 12, &rec);
            desc_pool_release(9, &h);
            pchan_a_send_status_word(0x6f00);
            pchan_a.f.cmd_status = 1;
            ret = 1; break;
        }
        a_session_blk.h47.l = desc_pool_acquire(9);
        if (!bufchain_write_stream_ext(9, h, 0, 0xffff, a_session_blk.h47.l, 0)) {
            B48_FILL_REC();
            event_log_post(9, 0x0a, 12, &rec);
            desc_pool_release(9, &h);
            desc_pool_release(9, &a_session_blk.h47.l);
            a_session_blk.h47.l = 0L;
            pchan_a_send_status_word(0x6f00);
            pchan_a.f.cmd_status = 1;
            ret = 1; break;
        }
        pchan_a.hdr6 = pchan_a_sess_hdr_init;
        pchan_a.f.session_state = 2;
        pchan_a_cmd_04_and_data(&h);
        pchan_a.f.cmd_state = 9;
        task_set_flags(TASK_PCHAN_A, 3, pchan_a_task_evt_flags_3);
        ret = 1; break;
    case 5:
    case 0x0a:
    case 0x0f:
    case 0x12:
        if (evt->code == 5)
            pchan_a.f.close_code_a = evt->code;
        else
            pchan_a.f.close_code_b = evt->code;
        if (evt->code == 0x0a) {
            pchan_a_cmd_10_no_args();
            pchan_a.f.cmd_state = 0x11;
        }
        pchan_a.hdr6 = pchan_a_sess_hdr_init;
        pchan_a.f.session_state = 4;
        pchan_a_cmd_08_no_args();
        pchan_a.f.cmd_state = 0x0a;
        task_set_flags(TASK_PCHAN_A, 4, pchan_a_task_evt_flags_4);
        ret = 1; break;
    default:
        B48_FILL_REC();
        event_log_post(9, 0x1b, 12, &rec);
        if (evt->code == 8 || evt->code == 9)
            pchan_a_send_status_word(0x970f);
        ret = 1; break;
    }
    return ret;
}

uint8_t pchan_a_sess_cmd2_hdlr_large(b48_evt32_t *evt)
{
    struct { pchan_a_state_t a; b48_b6_t b; } rec;
    uint8_t buf[5];
    int32_t A;

    uint8_t ret = 0;

    switch (evt->code) {
    case 0x0d:
        pchan_a.f.close_code_b = evt->code;
        task_clear_flags(TASK_PCHAN_A, 3);
        desc_pool_release(9, &a_session_blk.h47.sl);
        a_session_blk.h47.sl = 0;
        pchan_a_send_status_word(0x9711);
        pchan_a.f.cmd_status = 1;
        pchan_a.hdr6 = pchan_a_sess_hdr_init;
        pchan_a.f.session_state = 1;
        ret = 1; break;
    case 0x11:
        pchan_a.f.close_code_b = evt->code;
        task_clear_flags(TASK_PCHAN_A, 3);
        desc_pool_release(9, &a_session_blk.h47.sl);
        a_session_blk.h47.sl = 0;
        if (evt->kind != 3) {
            rec.a = pchan_a.f;
            rec.b = *(b48_b6_t *)evt;
            event_log_post(9, 1, 12, &rec);
            pchan_a_send_status_word(0x6f00);
            pchan_a.f.cmd_status = 1;
            pchan_a.hdr6 = pchan_a_sess_hdr_init;
            pchan_a.f.session_state = 1;
            ret = 1; break;
        } else {
            if (bufchain_read_farmem(9, evt->h, 0, buf, 5) == 0) {
                rec.a = pchan_a.f;
                rec.b = *(b48_b6_t *)evt;
                event_log_post(9, 7, 12, &rec);
                pchan_a_send_status_word(0x6f00);
                pchan_a.f.cmd_status = 1;
                pchan_a.hdr6 = pchan_a_sess_hdr_init;
                pchan_a.f.session_state = 1;
                ret = 1; break;
            } else if (buf[1] || buf[2] || buf[3] || buf[4]) {
                rec.a = pchan_a.f;
                rec.b = *(b48_b6_t *)evt;
                event_log_post(9, 0x1a, 12, &rec);
                pchan_a_send_status_word(0x9710);
                pchan_a.f.cmd_status = 1;
                pchan_a.hdr6 = pchan_a_sess_hdr_init;
                pchan_a.f.session_state = 1;
                ret = 1; break;
            } else {
                pchan_a_send_status_word(0x9000);
                pchan_a.f.cmd_status = 0;
                pchan_a.hdr6 = pchan_a_sess_hdr_init;
                pchan_a.f.session_state = 3;
                a_session_blk.h4b.sl = desc_pool_acquire(9);
                a_session_blk.h4f.sl = desc_pool_acquire(9);
                if (!a_session_blk.h4b.sl || !a_session_blk.h4f.sl) {
                    rec.a = pchan_a.f;
                    rec.b = *(b48_b6_t *)evt;
                    event_log_post(9, 0x0c, 12, &rec);
                    pchan_a_close_link();
                    ret = 0; break;
                }
                ret = 1; break;
            }
        }
    case 0x0e:
        pchan_a.f.close_code_b = evt->code;
        task_clear_flags(TASK_PCHAN_A, 3);
        if (pchan_a.f.retry_count < pchan_a_session_limit_b) {
            pchan_a.f.retry_count++;
            A = desc_pool_acquire(9);
            if (bufchain_write_stream_ext(9, a_session_blk.h47.sl, 0, 0xffff, A, 0) == 0) {
                rec.a = pchan_a.f;
                rec.b = *(b48_b6_t *)evt;
                event_log_post(9, 4, 12, &rec);
                desc_pool_release(9, &A);
                desc_pool_release(9, &a_session_blk.h47.sl);
                a_session_blk.h47.sl = 0;
                pchan_a_send_status_word(0x6f00);
                pchan_a.f.cmd_status = 1;
                pchan_a.hdr6 = pchan_a_sess_hdr_init;
                pchan_a.f.session_state = 1;
                ret = 1; break;
            } else {
                pchan_a_cmd_04_and_data(&A);
                pchan_a.f.cmd_state = 9;
                task_set_flags(TASK_PCHAN_A, 3, pchan_a_task_evt_flags_3);
            }
        } else {
            rec.a = pchan_a.f;
            rec.b = *(b48_b6_t *)evt;
            event_log_post(9, 0x0b, 12, &rec);
            desc_pool_release(9, &a_session_blk.h47.sl);
            a_session_blk.h47.sl = 0;
            pchan_a_send_status_word(0x9712);
            pchan_a.f.cmd_status = 1;
            pchan_a.hdr6 = pchan_a_sess_hdr_init;
            pchan_a.f.session_state = 1;
        }
        ret = 1; break;
    case 2:
        pchan_a.f.close_code_a = evt->code;
        rec.a = pchan_a.f;
        rec.b = *(b48_b6_t *)evt;
        event_log_post(9, 0x19, 12, &rec);
        pchan_a_close_link();
        ret = 0; break;
    case 5:
    case 0x0a:
    case 0x0f:
    case 0x12:
        if (evt->code == 5)
            pchan_a.f.close_code_a = evt->code;
        else
            pchan_a.f.close_code_b = evt->code;
        if (evt->code == 0x0a) {
            pchan_a_cmd_10_no_args();
            pchan_a.f.cmd_state = 0x11;
        }
        task_clear_flags(TASK_PCHAN_A, 3);
        desc_pool_release(9, &a_session_blk.h47.sl);
        a_session_blk.h47.sl = 0;
        pchan_a.hdr6 = pchan_a_sess_hdr_init;
        pchan_a.f.session_state = 4;
        pchan_a_cmd_08_no_args();
        pchan_a.f.cmd_state = 0x0a;
        task_set_flags(TASK_PCHAN_A, 4, pchan_a_task_evt_flags_4);
        ret = 1; break;
    default:
        rec.a = pchan_a.f;
        rec.b = *(b48_b6_t *)evt;
        event_log_post(9, 0x1b, 12, &rec);
        if (evt->code == 7)
            pchan_a_send_status_word(0x970f);
        ret = 1; break;
    }
    return ret;
}

uint8_t pchan_a_sess_cmd_sw_hdr_cp(b48_evt32_t *evt)
{
    uint8_t flag;
    uint8_t r;
    uint16_t len;
    uint16_t w6;
    uint16_t w8;
    uint16_t wa;
    int32_t Y;
    b48_u32u_t X;
    struct { pchan_a_state_t a; b48_b6_t b; } rec;
    uint8_t buf2[5];
    uint8_t Z[4];
    uint8_t *p;
    uint8_t buf[11];

    uint8_t ret = 0;

    switch (evt->code) {
    case 9:
        pchan_a.f.close_code_a = evt->code;
        if (evt->kind != 0) {
            rec.a = pchan_a.f;
            rec.b = *(b48_b6_t *)evt;
            event_log_post(9, 1, 12, &rec);
            pchan_a_send_status_word(0x6f00);
            pchan_a.f.cmd_status = 5;
            ret = 1; break;
        }
        if (bufchain_read_farmem(9, evt->h, 0, buf, 0x0b) == 0) {
            rec.a = pchan_a.f;
            rec.b = *(b48_b6_t *)evt;
            event_log_post(9, 8, 12, &rec);
            pchan_a_send_status_word(0x6f00);
            pchan_a.f.cmd_status = 5;
            ret = 1; break;
        }
        p = buf;
        if ((uint16_t)(*(uint16_t *)(p + 3) - 11 + 5 + 1) > 500) {
            rec.a = pchan_a.f;
            rec.b = *(b48_b6_t *)evt;
            event_log_post(9, 17, 12, &rec);
            pchan_a_send_status_word(0x6700);
            pchan_a.f.cmd_status = 5;
            ret = 1; break;
        }
        len = *(uint16_t *)(p + 3) - 11 + 5 + 1;
        flag = 0;
        w6 = desc_slot_get_field_0a(9, a_session_blk.h4b.sl);
        if (bufchain_write_stream_ext(9, evt->h, 0x0a, len, a_session_blk.h4b.sl, w6) == 0) {
            rec.a = pchan_a.f;
            rec.b = *(b48_b6_t *)evt;
            event_log_post(9, 5, 12, &rec);
            pchan_a_close_link();
            ret = 0; break;
        }
        r = pchan_a_stream_window_send();
        switch (r) {
        case 0:
            pchan_a_send_status_word(0x9000);
            pchan_a.f.cmd_status = 4;
            ret = 1; goto done;
        case 1:
            a_session_blk.hdr_pending_flag = 1;
            ret = 1; goto done;
        case 2:
            ret = 0; goto done;
        default:
            rec.a = pchan_a.f;
            rec.b = *(b48_b6_t *)evt;
            event_log_post(9, 28, 12, &rec);
            pchan_a_close_link();
            ret = 0; goto done;
        }
    case 0x0c:
    case 0x11:
        pchan_a.f.close_code_b = evt->code;
        task_clear_flags(TASK_PCHAN_A, 3);
        if (evt->kind != 3) {
            rec.a = pchan_a.f;
            rec.b = *(b48_b6_t *)evt;
            event_log_post(9, 1, 12, &rec);
            pchan_a_close_link();
            ret = 0; break;
        }
        if (bufchain_read_farmem(9, evt->h, 0, buf2, 5) == 0) {
            rec.a = pchan_a.f;
            rec.b = *(b48_b6_t *)evt;
            event_log_post(9, 7, 12, &rec);
            pchan_a_close_link();
            ret = 0; break;
        }
        X.b[0] = buf2[1];
        X.b[1] = buf2[2];
        X.b[2] = buf2[3];
        X.b[3] = buf2[4];
        if (a_session_blk.tx_stream_pos == X.l) {
            desc_pool_release(9, &a_session_blk.h4f.sl);
            a_session_blk.h4f.sl = desc_pool_acquire(9);
            if (a_session_blk.h4f.sl == 0) {
                rec.a = pchan_a.f;
                rec.b = *(b48_b6_t *)evt;
                event_log_post(9, 14, 12, &rec);
                pchan_a_close_link();
                ret = 0; break;
            }
        } else {
            if (a_session_blk.tx_stream_pos > X.l) {
                pchan_a_purge_outq4();
                wa = (uint16_t)(a_session_blk.tx_stream_pos - X.l);
                Y = desc_pool_acquire(9);
                flag = 0;
                w8 = desc_slot_get_field_0a(9, a_session_blk.h4f.sl);
                if (bufchain_write_stream_ext(9, a_session_blk.h4f.sl, (uint16_t)(w8 - wa), wa, Y, 0) == 0)
                    flag = 1;
                desc_pool_release(9, &a_session_blk.h4f.sl);
                a_session_blk.h4f.sl = 0;
                w6 = desc_slot_get_field_0a(9, a_session_blk.h4b.sl);
                if (w6 != 0) {
                    if (bufchain_write_stream_ext(9, a_session_blk.h4b.sl, 0, 0xffff, Y, wa) == 0)
                        flag = 1;
                }
                if (flag) {
                    rec.a = pchan_a.f;
                    rec.b = *(b48_b6_t *)evt;
                    event_log_post(9, 13, 12, &rec);
                    desc_pool_release(9, &Y);
                    pchan_a_close_link();
                    ret = 0; break;
                }
                desc_pool_release(9, &a_session_blk.h4b.sl);
                a_session_blk.h4b.sl = Y;
                a_session_blk.h4f.sl = desc_pool_acquire(9);
                if (a_session_blk.h4f.sl == 0) {
                    rec.a = pchan_a.f;
                    rec.b = *(b48_b6_t *)evt;
                    event_log_post(9, 14, 12, &rec);
                    pchan_a_close_link();
                    ret = 0; break;
                }
            } else {
                rec.a = pchan_a.f;
                rec.b = *(b48_b6_t *)evt;
                event_log_post(9, 23, 12, &rec);
                pchan_a_close_link();
                ret = 0; break;
            }
        }
        a_session_blk.tx_stream_pos = X.l;
        a_session_blk.hdr_saved_pos = X.l;
        a_session_blk.win_sent = 0;
        r = pchan_a_stream_window_send();
        switch (r) {
        case 0:
            if (a_session_blk.hdr_pending_flag && !a_session_blk.stream_hold_flag) {
                pchan_a_send_status_word(0x9000);
                pchan_a.f.cmd_status = 4;
                a_session_blk.hdr_pending_flag = 0;
            }
            ret = 1; goto done;
        case 1:
            ret = 1; goto done;
        case 2:
            ret = 0; goto done;
        default:
            rec.a = pchan_a.f;
            rec.b = *(b48_b6_t *)evt;
            event_log_post(9, 28, 12, &rec);
            pchan_a_close_link();
            ret = 0; goto done;
        }
    case 6:
        pchan_a.f.close_code_a = evt->code;
        a_session_blk.send_started_flag = 0;
        r = pchan_a_stream_window_send();
        switch (r) {
        case 0:
            if (a_session_blk.hdr_pending_flag && !a_session_blk.stream_hold_flag) {
                pchan_a_send_status_word(0x9000);
                pchan_a.f.cmd_status = 4;
                a_session_blk.hdr_pending_flag = 0;
            }
            ret = 1; goto done;
        case 1:
            ret = 1; goto done;
        case 2:
            ret = 0; goto done;
        default:
            rec.a = pchan_a.f;
            rec.b = *(b48_b6_t *)evt;
            event_log_post(9, 28, 12, &rec);
            pchan_a_close_link();
            ret = 0; goto done;
        }
    case 8:
        pchan_a.f.close_code_a = evt->code;
        a_session_blk.stream_hold_flag = 1;
        w6 = desc_slot_get_field_0a(9, a_session_blk.h4b.sl);
        if (w6 == 0) {
            X.l = a_session_blk.tx_stream_pos;
            Z[0] = X.b[0];
            Z[1] = X.b[1];
            Z[2] = X.b[2];
            Z[3] = X.b[3];
            pchan_a_cmd_0b_4args(Z);
            pchan_a.f.cmd_state = 0x10;
            a_session_blk.hdr_pending_flag = 1;
            ret = 1; break;
        }
        r = pchan_a_stream_window_send();
        switch (r) {
        case 0:
            rec.a = pchan_a.f;
            rec.b = *(b48_b6_t *)evt;
            event_log_post(9, 29, 12, &rec);
        case 1:
            a_session_blk.hdr_pending_flag = 1;
            ret = 1; goto done;
        case 2:
            ret = 0; goto done;
        default:
            rec.a = pchan_a.f;
            rec.b = *(b48_b6_t *)evt;
            event_log_post(9, 28, 12, &rec);
            pchan_a_close_link();
            ret = 0; goto done;
        }
    case 0x0b:
        pchan_a.f.close_code_b = evt->code;
        task_clear_flags(TASK_PCHAN_A, 3);
        if (a_session_blk.stream_hold_flag == 0) {
            rec.a = pchan_a.f;
            rec.b = *(b48_b6_t *)evt;
            event_log_post(9, 24, 12, &rec);
            pchan_a_close_link();
            ret = 0; break;
        }
        pchan_a_send_status_word(0x9713);
        pchan_a.f.cmd_status = 2;
        a_session_blk.hdr_pending_flag = 0;
        task_clear_flags(TASK_PCHAN_A, 3);
        desc_pool_release(9, &a_session_blk.h4b.sl);
        desc_pool_release(9, &a_session_blk.h4f.sl);
        a_session_blk.h4b.sl = 0;
        a_session_blk.h4f.sl = 0;
        a_session_blk.send_started_flag = 0;
        a_session_blk.stream_hold_flag = 0;
        a_session_blk.tx_stream_pos = 0;
        a_session_blk.hdr_saved_pos = 0;
        a_session_blk.win_sent = 0;
        pchan_a.hdr6 = pchan_a_sess_hdr_init;
        pchan_a.f.session_state = 1;
        ret = 1; break;
    case 2:
        pchan_a.f.close_code_a = evt->code;
        rec.a = pchan_a.f;
        rec.b = *(b48_b6_t *)evt;
        event_log_post(9, 25, 12, &rec);
        pchan_a_close_link();
        ret = 0; break;
    case 5:
    case 0x0a:
    case 0x0f:
    case 0x12:
        if (evt->code == 5)
            pchan_a.f.close_code_a = evt->code;
        else
            pchan_a.f.close_code_b = evt->code;
        if (evt->code == 0x0a) {
            pchan_a_cmd_10_no_args();
            pchan_a.f.cmd_state = 0x11;
        }
        task_clear_flags(TASK_PCHAN_A, 3);
        desc_pool_release(9, &a_session_blk.h4b.sl);
        desc_pool_release(9, &a_session_blk.h4f.sl);
        a_session_blk.h4b.sl = 0;
        a_session_blk.h4f.sl = 0;
        a_session_blk.hdr_pending_flag = 0;
        a_session_blk.send_started_flag = 0;
        a_session_blk.stream_hold_flag = 0;
        a_session_blk.tx_stream_pos = 0;
        a_session_blk.hdr_saved_pos = 0;
        a_session_blk.win_sent = 0;
        pchan_a.hdr6 = pchan_a_sess_hdr_init;
        pchan_a.f.session_state = 4;
        pchan_a_cmd_08_no_args();
        pchan_a.f.cmd_state = 0x0a;
        task_set_flags(TASK_PCHAN_A, 4, pchan_a_task_evt_flags_4);
        ret = 1; break;
    default:
        rec.a = pchan_a.f;
        rec.b = *(b48_b6_t *)evt;
        event_log_post(9, 27, 12, &rec);
        if (evt->code == 7)
            pchan_a_send_status_word(0x970f);
        ret = 1; break;
    }
done:
    return ret;
}

uint8_t pchan_session_cmd3_close(b48_evt32_t *evt)
{
    uint8_t ret = 0;
    struct { pchan_a_state_t a; b48_b6_t b; } rec;

    switch (evt->code) {
    case 0x10:
        pchan_a.f.close_code_b = evt->code;
        pchan_a_cmd_send_tmpl_25c();
        pchan_a.f.cmd_state = 0x12;
        ret = 1;
        break;
    case 0x0e:
        pchan_a.f.close_code_b = evt->code;
        ret = 1;
        break;
    case 3:
        pchan_a.f.close_code_a = evt->code;
        if (pchan_a.f.cmd_state != 0x12) {
            rec.a = pchan_a.f;
            rec.b = *(b48_b6_t *)evt;
            event_log_post(9, 0x10, 12, &rec);
        }
        pchan_a_state_init(4);
        pchan_a_clear_wait_flags();
        pchan_mgr_status_evt_hdlr(2);
        ret = 0;
        break;
    case 5:
    case 0x0a:
    case 0x0f:
    case 0x12:
        ret = 1;
        break;
    default:
        rec.a = pchan_a.f;
        rec.b = *(b48_b6_t *)evt;
        event_log_post(9, 0x1b, 12, &rec);
        if (evt->code == 7 || evt->code == 8 || evt->code == 9)
            pchan_a_send_status_word(0x970f);
        ret = 1;
        break;
    }
    return ret;
}

/* pchan_a_sess_evt_tbl @ 48:7051-705b: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const b48_sfn32 pchan_a_sess_evt_tbl[5] = {
    (b48_sfn32)pchan_a_session_startup_handler,
    (b48_sfn32)pchan_a_sess_cmd5_7_hdlr,
    (b48_sfn32)pchan_a_sess_cmd2_hdlr_large,
    (b48_sfn32)pchan_a_sess_cmd_sw_hdr_cp,
    (b48_sfn32)pchan_session_cmd3_close
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

uint8_t pchan_a_sess_event_disp(b48_evt32_t *evt)
{
    uint8_t res;
    struct { pchan_a_state_t a; b48_b6_t b; } rec;

    if (pchan_a.f.session_state > 4) {
        rec.a = pchan_a.f;
        rec.b = *(b48_b6_t *)evt;
        event_log_post(9, 0x14, 12, &rec);
        pchan_a_close_link();
        if (evt->h != 0) {
            desc_pool_release(9, &evt->h);
            evt->h = 0;
        }
        return 0;
    } else {
        res = pchan_a_sess_evt_tbl[pchan_a.f.session_state](evt);
        if (evt->h != 0) {
            desc_pool_release(9, &evt->h);
            evt->h = 0;
        }
        return res;
    }
}
