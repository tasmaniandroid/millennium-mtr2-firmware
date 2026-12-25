/* PCHAMAIN.C -- Protocol channel A: status/inq/outq templates, ops thunks, sync and session handling.
 * Window 45, logical 5000-769C; 38 C function(s), 1 assembly routine(s).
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
#include "PCHAMAIN.H"
#include "PCHOPTHK.H"
/* prototypes from KIPC.H, PCHASESS.H, PERMSG.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_evt_clear_locked(uint8_t task);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */




#include <STRING.H>





















/* ---- functions this module calls ---- */
extern uint8_t bufchain_read_seq(uint8_t cls, uint32_t h, void *dst, uint16_t n);
extern uint8_t bufchain_write_seq(uint8_t cls, uint32_t h, const void *src, uint16_t n);
extern uint8_t desc_lookup_set_deadline(uint8_t cls, uint32_t h, uint8_t mode, int16_t delta);
extern uint32_t desc_pool_acquire(uint8_t cls);
extern void desc_pool_release(uint8_t cls, uint32_t *p);
extern uint16_t desc_slot_get_field_0a(uint8_t cls, uint32_t h);
extern void event_log_post_alt2(uint8_t module, uint8_t code, uint8_t len, const void *arg);
extern void event_log_post_alt(uint16_t a, uint16_t b, uint16_t c, uint8_t *d);
extern uint8_t pchan_a_sess_event_disp(pchan_evt_t *evt);
extern uint16_t  swap_byte_pair();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void task_clear_flags(uint8_t task, uint16_t val);
extern void task_signal_alt(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
void pchan_a_op_fwd_rd_chain_cmd(uint16_t a);
char pchan_a_enqueue_tx_and_signal(bufh_t *h, pchan_inq_t *q);
void pchan_a_queue_commit(uint32_t *vp, uint8_t *q);
void pchan_a_queue_drain(uint8_t *p);
void crc16_update_table_a(const uint8_t *buf, uint16_t n, uint16_t *crc);
uint8_t pchan_a_escape_byte(uint8_t ctl_all, uint8_t have_prev, uint8_t prev, uint8_t c);
void pchan_a_escape_encode_buf(uint8_t ctl_all, uint8_t have_prev, uint8_t prev, const uint8_t *src, uint16_t n, uint8_t *dst, uint16_t *cap);
void hex_byte_to_ascii_pair(const uint8_t **src, uint8_t **dst, uint16_t *cap);
void pchan_a_hex_encode_buf(const uint8_t *src, uint16_t n, uint8_t *dst, uint16_t *cap);
uint8_t hex_ascii_pair_to_byte(const uint8_t **src, uint8_t **dst);
uint8_t pchan_a_hex_decode_buf(const uint8_t *src, uint16_t nchars, uint8_t *dst, uint16_t *cap);
uint32_t pchan_a_dequeue_next_rx(pchan_inq_t *q);
uint8_t pchan_a_rx_parse_header(pchan_evt_t *out);
uint8_t pchan_a_rx_frame_decode(pchan_evt_t *out);
void pchan_a_send_template_msg(const uint8_t *s, uint16_t n);
void pchan_a_build_send_frame(uint8_t mode, const uint8_t hdr[5]);
void pchan_a_state_init(uint8_t mode);
void pchan_a_clear_wait_flags(void);
void pchan_a_close_link(void);
void card_msg_0f09_send_wait(uint16_t code);
void pchan_a_build_data_frame(uint8_t mode, uint8_t end_char, uint8_t want_xon, bufh_t *payload);
void pchan_a_cmd_send_tmpl_259(void);
void pchan_a_send_zrqinit_hex(void);
void pchan_a_cmd_03_4args(const uint8_t a[4]);
void pchan_a_cmd_04_and_data(bufh_t *file_info);
void pchan_a_cmd_08_no_args(void);
void pchan_a_cmd_0a_4args(const uint8_t a[4]);
void pchan_a_cmd_0b_4args(const uint8_t a[4]);
void pchan_a_cmd_10_no_args(void);
void pchan_a_cmd_send_tmpl_25c(void);
void pchan_a_purge_outq4(void);
uint8_t pchan_a_open_request(uint8_t a, uint8_t a2);
uint8_t pchan_a_get_params(uint8_t chan, uint8_t out[3]);
uint8_t pchan_a_close_request(uint8_t arg1);
void pchan_a_flush_request(uint8_t arg1);
void pchan_a_send_queue3(bufh_t *h);
void pchan_a_send_queue4(bufh_t *h);
uint16_t pchan_a_task_main(void);

/* a_status_tmpl @ 45:5000-5006: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const pchan_a_state_t a_status_tmpl = { 0x05, 0x14, 0x13, 0x14, 0x13, 0x00 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* b45_tmpl_5006 @ 45:5006-500c: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t b45_tmpl_5006[6] = { 0x14, 0x04, 0x00, 0x00, 0x00, 0x00 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* a_inq_tmpl @ 45:500c-5012: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const pchan_inq_t a_inq_tmpl = { 0, 0, 0, 0 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void pchan_a_op_fwd_rd_chain_cmd(uint16_t a) { pchan_mgr_rd_chain_cmd_hdlr(a); }

/* b45_thunk_5028 (45:5028): hand-written routine in ASM\PCHAMAIN.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
uint16_t b45_thunk_5028()
{
#asm
	.include	"ASM\PCHAMAIN.ASI"
#endasm
}

/* a_outq_tmpl @ 45:503e-5043: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const pchan_outq_t a_outq_tmpl = { 0, 0, 0 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* a_sync_bin @ 45:5043-5047: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const tmpl4_t a_sync_bin = { { 0x2a, 0x18, 0x41, 0x00 } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* a_sync_bin32 @ 45:5047-504b: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const tmpl4_t a_sync_bin32 = { { 0x2a, 0x18, 0x43, 0x00 } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* a_sync_hex_504b @ 45:504b-504f: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const tmpl4_t a_sync_hex_504b = { { 0x2a, 0x2a, 0x18, 0x42 } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* a_sync_hex_504f @ 45:504f-5053: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t a_sync_hex_504f[4] = { 0x2a, 0x2a, 0x18, 0x42 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* crc16_table_a @ 45:5053-5253: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const crc_row_t crc16_table_a[256] = {
    { 0x00, 0x00 }, { 0x21, 0x10 }, { 0x42, 0x20 }, { 0x63, 0x30 },
    { 0x84, 0x40 }, { 0xa5, 0x50 }, { 0xc6, 0x60 }, { 0xe7, 0x70 },
    { 0x08, 0x81 }, { 0x29, 0x91 }, { 0x4a, 0xa1 }, { 0x6b, 0xb1 },
    { 0x8c, 0xc1 }, { 0xad, 0xd1 }, { 0xce, 0xe1 }, { 0xef, 0xf1 },
    { 0x31, 0x12 }, { 0x10, 0x02 }, { 0x73, 0x32 }, { 0x52, 0x22 },
    { 0xb5, 0x52 }, { 0x94, 0x42 }, { 0xf7, 0x72 }, { 0xd6, 0x62 },
    { 0x39, 0x93 }, { 0x18, 0x83 }, { 0x7b, 0xb3 }, { 0x5a, 0xa3 },
    { 0xbd, 0xd3 }, { 0x9c, 0xc3 }, { 0xff, 0xf3 }, { 0xde, 0xe3 },
    { 0x62, 0x24 }, { 0x43, 0x34 }, { 0x20, 0x04 }, { 0x01, 0x14 },
    { 0xe6, 0x64 }, { 0xc7, 0x74 }, { 0xa4, 0x44 }, { 0x85, 0x54 },
    { 0x6a, 0xa5 }, { 0x4b, 0xb5 }, { 0x28, 0x85 }, { 0x09, 0x95 },
    { 0xee, 0xe5 }, { 0xcf, 0xf5 }, { 0xac, 0xc5 }, { 0x8d, 0xd5 },
    { 0x53, 0x36 }, { 0x72, 0x26 }, { 0x11, 0x16 }, { 0x30, 0x06 },
    { 0xd7, 0x76 }, { 0xf6, 0x66 }, { 0x95, 0x56 }, { 0xb4, 0x46 },
    { 0x5b, 0xb7 }, { 0x7a, 0xa7 }, { 0x19, 0x97 }, { 0x38, 0x87 },
    { 0xdf, 0xf7 }, { 0xfe, 0xe7 }, { 0x9d, 0xd7 }, { 0xbc, 0xc7 },
    { 0xc4, 0x48 }, { 0xe5, 0x58 }, { 0x86, 0x68 }, { 0xa7, 0x78 },
    { 0x40, 0x08 }, { 0x61, 0x18 }, { 0x02, 0x28 }, { 0x23, 0x38 },
    { 0xcc, 0xc9 }, { 0xed, 0xd9 }, { 0x8e, 0xe9 }, { 0xaf, 0xf9 },
    { 0x48, 0x89 }, { 0x69, 0x99 }, { 0x0a, 0xa9 }, { 0x2b, 0xb9 },
    { 0xf5, 0x5a }, { 0xd4, 0x4a }, { 0xb7, 0x7a }, { 0x96, 0x6a },
    { 0x71, 0x1a }, { 0x50, 0x0a }, { 0x33, 0x3a }, { 0x12, 0x2a },
    { 0xfd, 0xdb }, { 0xdc, 0xcb }, { 0xbf, 0xfb }, { 0x9e, 0xeb },
    { 0x79, 0x9b }, { 0x58, 0x8b }, { 0x3b, 0xbb }, { 0x1a, 0xab },
    { 0xa6, 0x6c }, { 0x87, 0x7c }, { 0xe4, 0x4c }, { 0xc5, 0x5c },
    { 0x22, 0x2c }, { 0x03, 0x3c }, { 0x60, 0x0c }, { 0x41, 0x1c },
    { 0xae, 0xed }, { 0x8f, 0xfd }, { 0xec, 0xcd }, { 0xcd, 0xdd },
    { 0x2a, 0xad }, { 0x0b, 0xbd }, { 0x68, 0x8d }, { 0x49, 0x9d },
    { 0x97, 0x7e }, { 0xb6, 0x6e }, { 0xd5, 0x5e }, { 0xf4, 0x4e },
    { 0x13, 0x3e }, { 0x32, 0x2e }, { 0x51, 0x1e }, { 0x70, 0x0e },
    { 0x9f, 0xff }, { 0xbe, 0xef }, { 0xdd, 0xdf }, { 0xfc, 0xcf },
    { 0x1b, 0xbf }, { 0x3a, 0xaf }, { 0x59, 0x9f }, { 0x78, 0x8f },
    { 0x88, 0x91 }, { 0xa9, 0x81 }, { 0xca, 0xb1 }, { 0xeb, 0xa1 },
    { 0x0c, 0xd1 }, { 0x2d, 0xc1 }, { 0x4e, 0xf1 }, { 0x6f, 0xe1 },
    { 0x80, 0x10 }, { 0xa1, 0x00 }, { 0xc2, 0x30 }, { 0xe3, 0x20 },
    { 0x04, 0x50 }, { 0x25, 0x40 }, { 0x46, 0x70 }, { 0x67, 0x60 },
    { 0xb9, 0x83 }, { 0x98, 0x93 }, { 0xfb, 0xa3 }, { 0xda, 0xb3 },
    { 0x3d, 0xc3 }, { 0x1c, 0xd3 }, { 0x7f, 0xe3 }, { 0x5e, 0xf3 },
    { 0xb1, 0x02 }, { 0x90, 0x12 }, { 0xf3, 0x22 }, { 0xd2, 0x32 },
    { 0x35, 0x42 }, { 0x14, 0x52 }, { 0x77, 0x62 }, { 0x56, 0x72 },
    { 0xea, 0xb5 }, { 0xcb, 0xa5 }, { 0xa8, 0x95 }, { 0x89, 0x85 },
    { 0x6e, 0xf5 }, { 0x4f, 0xe5 }, { 0x2c, 0xd5 }, { 0x0d, 0xc5 },
    { 0xe2, 0x34 }, { 0xc3, 0x24 }, { 0xa0, 0x14 }, { 0x81, 0x04 },
    { 0x66, 0x74 }, { 0x47, 0x64 }, { 0x24, 0x54 }, { 0x05, 0x44 },
    { 0xdb, 0xa7 }, { 0xfa, 0xb7 }, { 0x99, 0x87 }, { 0xb8, 0x97 },
    { 0x5f, 0xe7 }, { 0x7e, 0xf7 }, { 0x1d, 0xc7 }, { 0x3c, 0xd7 },
    { 0xd3, 0x26 }, { 0xf2, 0x36 }, { 0x91, 0x06 }, { 0xb0, 0x16 },
    { 0x57, 0x66 }, { 0x76, 0x76 }, { 0x15, 0x46 }, { 0x34, 0x56 },
    { 0x4c, 0xd9 }, { 0x6d, 0xc9 }, { 0x0e, 0xf9 }, { 0x2f, 0xe9 },
    { 0xc8, 0x99 }, { 0xe9, 0x89 }, { 0x8a, 0xb9 }, { 0xab, 0xa9 },
    { 0x44, 0x58 }, { 0x65, 0x48 }, { 0x06, 0x78 }, { 0x27, 0x68 },
    { 0xc0, 0x18 }, { 0xe1, 0x08 }, { 0x82, 0x38 }, { 0xa3, 0x28 },
    { 0x7d, 0xcb }, { 0x5c, 0xdb }, { 0x3f, 0xeb }, { 0x1e, 0xfb },
    { 0xf9, 0x8b }, { 0xd8, 0x9b }, { 0xbb, 0xab }, { 0x9a, 0xbb },
    { 0x75, 0x4a }, { 0x54, 0x5a }, { 0x37, 0x6a }, { 0x16, 0x7a },
    { 0xf1, 0x0a }, { 0xd0, 0x1a }, { 0xb3, 0x2a }, { 0x92, 0x3a },
    { 0x2e, 0xfd }, { 0x0f, 0xed }, { 0x6c, 0xdd }, { 0x4d, 0xcd },
    { 0xaa, 0xbd }, { 0x8b, 0xad }, { 0xe8, 0x9d }, { 0xc9, 0x8d },
    { 0x26, 0x7c }, { 0x07, 0x6c }, { 0x64, 0x5c }, { 0x45, 0x4c },
    { 0xa2, 0x3c }, { 0x83, 0x2c }, { 0xe0, 0x1c }, { 0xc1, 0x0c },
    { 0x1f, 0xef }, { 0x3e, 0xff }, { 0x5d, 0xcf }, { 0x7c, 0xdf },
    { 0x9b, 0xaf }, { 0xba, 0xbf }, { 0xd9, 0x8f }, { 0xf8, 0x9f },
    { 0x17, 0x6e }, { 0x36, 0x7e }, { 0x55, 0x4e }, { 0x74, 0x5e },
    { 0x93, 0x2e }, { 0xb2, 0x3e }, { 0xd1, 0x0e }, { 0xf0, 0x1e },
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* a_trl_short @ 45:5253-5256: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const tmpl3_t a_trl_short = { { 0x0d, 0x0a, 0x00 } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* a_trl_xon @ 45:5256-5259: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const tmpl3_t a_trl_xon = { { 0x0d, 0x0a, 0x11 } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* a_str_rz @ 45:5259-525c: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t a_str_rz[3] = { 0x72, 0x7a, 0x0d };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* a_str_oo @ 45:525c-525e: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t a_str_oo[2] = { 0x4f, 0x4f };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* b45_pad_525e @ 45:525e-525f: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t b45_pad_525e[1] = { 0x00 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* a_sess_tmpl @ 45:525f-5281: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const a_sess_blk_t a_sess_tmpl = { { 0 } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* b45_pad_5281 @ 45:5281-5298: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t b45_pad_5281[23] = { 0 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* a_type_to_event @ 45:5298-52ab: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t a_type_to_event[19] = { 0x14, 0x0b, 0x14, 0x0c, 0x14, 0x0d, 0x0e, 0x0f, 0x10, 0x11, 0x14, 0x14, 0x12, 0x14, 0x13, 0x14, 0x14, 0x14, 0x14 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

char pchan_a_enqueue_tx_and_signal(bufh_t *h, pchan_inq_t *q)
{
    if (!svc6_enqueue_tail(BUF_CLASS, q->id, *(uint32_t *)h)) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 1, 6, q);
        desc_pool_release(BUF_CLASS, h);
        *(uint32_t *)h = 0;
    } else {
        q->count++;
        if (!(q->signalled)) {
            task_signal(PCHAN_A_TASK, q->evmask);
            q->signalled = 1;
        }
    }
}

void pchan_a_queue_commit(uint32_t *vp, uint8_t *q)
{
    uint8_t r;
    if (q[2] != 0) {
        if (svc6_enqueue_tail(9, *(uint16_t *)q, *vp) == 0) {
            event_log_post_alt(8, 2, 5, q);
            desc_pool_release(9, vp);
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
        event_log_post_alt(8, 0x1e, 5, q);
        return;
    }
    if (svc6_enqueue_tail(9, *(uint16_t *)q, *vp) == 0) {
        event_log_post_alt(8, 2, 5, q);
        desc_pool_release(9, vp);
        *vp = 0;
    } else {
        q[2]++;
    }
}

void pchan_a_queue_drain(uint8_t *p)
{
    uint32_t acc;
    uint8_t  r;
    while (p[2] != 0) {
        acc = svc6_dequeue_head(9, *(uint16_t *)p);
        if (acc == 0) {
            event_log_post_alt(8, 0x1f, 5, p);
            pchan_a_close_link();
            return;
        }
        p[2]--;
        r = ((uint8_t (*)(uint32_t *))(uintptr_t)*(uint16_t *)(p + 3))(&acc);
        if (r != 0)
            continue;
        if (acc == 0) {
            event_log_post_alt(8, 0x1e, 5, p);
            continue;
        }
        if (svc6_enqueue_head(9, *(uint16_t *)p, acc) == 0) {
            event_log_post_alt(8, 5, 5, p);
            desc_pool_release(9, &acc);
            return;
        }
        p[2]++;
        return;
    }
}

/* crc16_update_table_a: a crc16 routine between pchan routines -- the ROM places it here (link order kept) */

void crc16_update_table_a(const uint8_t *buf, uint16_t n, uint16_t *crc)
{
    uint16_t c = *crc;
    uint16_t i;
    for (i = 0; i < n; i++) {
        c = *(const uint16_t *)crc16_table_a[(uint8_t)((c >> 8) ^ buf[i])] ^ (uint16_t)(c << 8);
    }
    *crc = c;
}

uint8_t pchan_a_escape_byte(uint8_t ctl_all, uint8_t have_prev, uint8_t prev, uint8_t c)
{
    if (ctl_all) {
        if ((c >= 0 && c <= 0x1f) || (c >= 0x80 && c <= 0x9f)) return c | 0x40;
        if (c == 0x7f) return 0x6c;
        if (c == 0xff) return 0x6d;
        return c;
    }
    switch (c) {
    case 0x18: return 0x58;
    case 0x98: return 0xd8;
    case 0x10: return 0x50;
    case 0x90: return 0xd0;
    case 0x11: return 0x51;
    case 0x91: return 0xd1;
    case 0x13: return 0x53;
    case 0x93: return 0xd3;
    case 0x0d:
    case 0x8d:
        if (have_prev && (prev == 0x40 || prev == 0xc0))
            return (c == 0x0d) ? 0x4d : 0xcd;
        return c;
    case 0x7f: return 0x6c;
    case 0xff: return 0x6d;
    default: return c;
    }
}

void pchan_a_escape_encode_buf(uint8_t ctl_all, uint8_t have_prev, uint8_t prev,
                               const uint8_t *src, uint16_t n, uint8_t *dst, uint16_t *cap)
{
    uint16_t i;
    if (*cap / n < 2) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 0x1d, 2, cap);
        *cap = 0;
        return;
    }
    *cap = 0;
    for (i = 0; i < n; i++) {
        uint8_t e = pchan_a_escape_byte(ctl_all, have_prev, prev, *src);
        if (e != *src) { *dst++ = ZDLE; (*cap)++; }
        *dst++ = e; (*cap)++;
        have_prev = 1;
        prev = *src;
        src++;
    }
}

/* hex_byte_to_ascii_pair: a hex routine between pchan routines -- the ROM places it here (link order kept) */

void hex_byte_to_ascii_pair(const uint8_t **src, uint8_t **dst, uint16_t *cap)
{
    uint8_t n;
    n = **src >> 4;
    if (n >= 0 && n <= 9) n = n + '0';
    else n = n - 10 + 'a';
    **dst = n; (*dst)++; (*cap)++;
    n = **src & 0x0f;
    if (n >= 0 && n <= 9) n = n + '0';
    else n = n - 10 + 'a';
    **dst = n; (*dst)++; (*cap)++;
    (*src)++;
}

/* pchan_a_hex_encode_buf: a pchan routine between hex routines -- the ROM places it here (link order kept) */

void pchan_a_hex_encode_buf(const uint8_t *src, uint16_t n, uint8_t *dst, uint16_t *cap)
{
    uint16_t i;
    if (*cap / n < 2) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 0x1d, 2, cap);
        *cap = 0;
        return;
    }
    *cap = 0;
    for (i = 0; i < n; i++)
        hex_byte_to_ascii_pair(&src, &dst, cap);
}

/* hex_ascii_pair_to_byte: a hex routine between pchan routines -- the ROM places it here (link order kept) */

uint8_t hex_ascii_pair_to_byte(const uint8_t **src, uint8_t **dst)
{
    uint8_t v;
    if (**src >= '0' && **src <= '9') {
        v = **src - '0';
        v = v << 4;
    } else if (**src >= 'a' && **src <= 'f') {
        v = **src - 'a' + 10;
        v = v << 4;
    } else {
        event_log_post_alt2(PCHAN_A_LOGMOD, 0x1b, 1, *src);
        return 0;
    }
    (*src)++;
    if (**src >= '0' && **src <= '9') {
        v = v | (**src - '0');
    } else if (**src >= 'a' && **src <= 'f') {
        v = v | (**src - 'a' + 10);
    } else {
        event_log_post_alt2(PCHAN_A_LOGMOD, 0x13, 1, *src);
        return 0;
    }
    (*src)++;
    **dst = v; (*dst)++;
    return 1;
}

uint8_t pchan_a_hex_decode_buf(const uint8_t *src, uint16_t nchars, uint8_t *dst, uint16_t *cap)
{
    uint16_t i;
    uint16_t pairs;
    if (nchars & 1) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 0x15, 2, &nchars);
        *cap = 0;
        return 0;
    }
    if ((uint16_t)(*cap * 2) < nchars) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 0x1d, 2, cap);
        *cap = 0;
        return 0;
    }
    pairs = nchars >> 1;
    *cap = 0;
    for (i = 0; i < pairs; i++) {
        if (!hex_ascii_pair_to_byte(&src, &dst)) {
            event_log_post_alt2(PCHAN_A_LOGMOD, 0x11, 0, 0);
            *cap = 0;
            return 0;
        }
        (*cap)++;
    }
    return 1;
}

uint32_t pchan_a_dequeue_next_rx(pchan_inq_t *q)
{
    uint32_t h;
    if (q->count == 0) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 0x14, 6, q);
        return 0;
    }
    h = svc6_dequeue_head(BUF_CLASS, q->id);
    if (h == 0) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 0x16, 6, q);
        pchan_a_close_link();
        return 0;
    }
    q->count--;
    q->signalled = 0;
    if (q->count != 0) {
        task_signal(PCHAN_A_TASK, q->evmask);
        q->signalled = 1;
    }
    return h;
}

uint8_t pchan_a_rx_parse_header(pchan_evt_t *out)
{
    uint32_t h;
    uint8_t hdr[5], body[4];

    h = pchan_a_dequeue_next_rx(&a_cmdq_in);
    if (h == 0) { event_log_post_alt2(PCHAN_A_LOGMOD, 4, 0, 0); return 0; }

    if (!bufchain_read_farmem(BUF_CLASS, h, 0, hdr, 5)) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 8, 4, &h);
        desc_pool_release(BUF_CLASS, (bufh_t *)&h);
        return 0;
    }
    if (hdr[2] != 0) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 0x19, 5, hdr);
        desc_pool_release(BUF_CLASS, (bufh_t *)&h);
        return 0;
    }
    if (*(uint16_t *)&hdr[3] < 4) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 0x10, 5, hdr);
        desc_pool_release(BUF_CLASS, (bufh_t *)&h);
        card_msg_0f09_send_wait(0x6700);
        return 0;
    }
    if (!bufchain_read_farmem(BUF_CLASS, h, 5, body, 4)) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 6, 4, &h);
        desc_pool_release(BUF_CLASS, (bufh_t *)&h);
        card_msg_0f09_send_wait(0x6700);
        return 0;
    }
    switch (body[1]) {
    case 0xf7:
        out->code = PCHAN_A_EV_CMD_F7;
        out->kind = 0;
        *(uint32_t *)((uint8_t *)out + 2) = h;      /* ownership passes to the session layer */
        return 1;
    case 0xf8:
        out->code = PCHAN_A_EV_CMD_F8;
        out->kind = 0;
        *(uint32_t *)((uint8_t *)out + 2) = h;
        return 1;
    case 0xf9:
        out->code = PCHAN_A_EV_CMD_F9;
        out->kind = 0;
        *(uint32_t *)((uint8_t *)out + 2) = h;
        return 1;
    default:
        event_log_post_alt2(PCHAN_A_LOGMOD, 0x27, 4, body);
        desc_pool_release(BUF_CLASS, (bufh_t *)&h);
        card_msg_0f09_send_wait(0x6d00);
        return 0;
    }
}

uint8_t pchan_a_rx_frame_decode(pchan_evt_t *out)
{
    uint32_t h;
    uint16_t len;
    uint16_t pos;
    uint16_t n;
    uint8_t *p;
    uint8_t  k;
    uint8_t  idx;
    uint8_t  matching;
    uint8_t *start;
    uint8_t *src2;
    uint8_t  skip;
    uint8_t  hdr[5];
    uint16_t rxcrc;
    uint16_t calc;
    uint8_t  bad;
    uint16_t cap;

    h = pchan_a_dequeue_next_rx(&a_dataq_in);

    if (h == 0) { event_log_post_alt2(PCHAN_A_LOGMOD, 3, 0, 0); return 0; }
    if (!desc_lookup_set_deadline(BUF_CLASS, h, 0, 0)) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 0xe, 0, 0);
        desc_pool_release(BUF_CLASS, (bufh_t *)&h);
        return 0;
    }
    len = desc_slot_get_field_0a(BUF_CLASS, h);
    if (len == 0) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 0x12, 0, 0);
        desc_pool_release(BUF_CLASS, (bufh_t *)&h);
        return 0;
    }

    pos = 0;
    while (pos < len) {
        if (len - pos > 0x15 - a_rxbuf.count)
            n = 0x15 - a_rxbuf.count;
        else
            n = len - pos;

        if (!bufchain_read_seq(BUF_CLASS, h, &a_rxbuf.buf[a_rxbuf.count], n)) {
            event_log_post_alt2(PCHAN_A_LOGMOD, 7, 0, 0);
            desc_pool_release(BUF_CLASS, (bufh_t *)&h);
            return 0;
        }
        pos += n;
        a_rxbuf.count += n;

        /* CAN-run detector over the bytes just added */
        p = &a_rxbuf.buf[a_rxbuf.count] - n;
        k = n;
        while (k > 0) {
            if (*p == ZDLE) {
                a_rxbuf.can_run++;
                if (a_rxbuf.can_run >= 5) {
                    desc_pool_release(BUF_CLASS, (bufh_t *)&h);
                    a_rxbuf = *(const a_rx_stash_t *)b45_pad_5281;
                    out->code = PCHAN_A_EV_PEER_CAN;
                    return 1;
                }
            } else {
                a_rxbuf.can_run = 0;
            }
            p++;
            k--;
        }

        if (a_rxbuf.count >= 0x12) {
            /* hunt for "*" "*" ZDLE "B" */
            p = a_rxbuf.buf;
            k = a_rxbuf.count;
            idx = 0;
            matching = 0;
            start = a_rxbuf.buf;
            while (k > 0) {
                if (*p == a_sync_hex_504f[idx]) {
                    matching = 1;
                    if (idx == 0) start = p;
                    if (idx >= 3) break;
                    idx++;
                } else {
                    idx = 0;
                    matching = 0;
                }
                p++;
                k--;
            }
            if (!matching) {
                a_rxbuf.count = 0;
            } else if (start != a_rxbuf.buf) {
                skip = start - a_rxbuf.buf;
                p = a_rxbuf.buf;
                k = a_rxbuf.count - skip;
                while (k > 0) {
                    *p++ = *start++;
                    k--;
                }
                a_rxbuf.count -= skip;
            }

            if (a_rxbuf.count >= 0x12) {
                bad = 0;
                p = &a_rxbuf.buf[4];
                cap = 5;
                if (!pchan_a_hex_decode_buf(p, 10, hdr, &cap)) bad = 1;
                p += 10;
                cap = 2;
                if (!pchan_a_hex_decode_buf(p, 4, (uint8_t *)&rxcrc, &cap)) bad = 1;

                calc = 0;
                crc16_update_table_a(hdr, 5, &calc);
                calc = swap_byte_pair(calc);

                p = a_rxbuf.buf;
                src2 = &a_rxbuf.buf[0x12];
                k = a_rxbuf.count - 0x12;
                while (k > 0) {
                    *p++ = *src2++;
                    k--;
                }
                a_rxbuf.count -= 0x12;

                if (!bad && rxcrc == calc && hdr[0] <= 0x12 && a_type_to_event[hdr[0]] != 0x14) {
                    *(uint32_t *)((uint8_t *)out + 2) = desc_pool_acquire(BUF_CLASS);
                    if (!bufchain_write_from_farmem(BUF_CLASS, *(uint32_t *)((uint8_t *)out + 2), 0, hdr, 5)) {
                        event_log_post_alt2(PCHAN_A_LOGMOD, 9, 5, hdr);
                        desc_pool_release(BUF_CLASS, (bufh_t *)((uint8_t *)out + 2));
                        *(uint32_t *)((uint8_t *)out + 2) = 0;
                        continue;
                    }
                    desc_pool_release(BUF_CLASS, (bufh_t *)&h);
                    out->code = a_type_to_event[hdr[0]];
                    out->kind = 3;
                    return 1;
                }
                event_log_post_alt2(PCHAN_A_LOGMOD, 0x20, 5, hdr);
            }
        }
    }
    desc_pool_release(BUF_CLASS, (bufh_t *)&h);
    return 0;
}

void pchan_a_send_template_msg(const uint8_t *s, uint16_t n)
{
    uint32_t h;
    h = desc_pool_acquire(BUF_CLASS);
    if (!bufchain_write_from_farmem(BUF_CLASS, h, 0, (uint8_t *)s, n)) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 0xd, 6, &pchan_a.f);
        desc_pool_release(BUF_CLASS, (bufh_t *)&h);
        return;
    }
    pchan_a_queue_commit((uint32_t *)(bufh_t *)&h, (uint8_t *)&a_outq4);
}

void pchan_a_build_send_frame(uint8_t mode, const uint8_t hdr[5])
{
    uint32_t h;
    tmpl4_t  sync;
    uint16_t sync_len;
    tmpl3_t  tr;
    uint16_t trn;
    uint16_t crc;
    uint8_t *p;
    uint8_t  body[7];
    uint16_t body_len;
    uint8_t  enc[14];
    uint16_t cap;

    if (mode == 0)      { sync = a_sync_bin; sync_len = 3; }
    else if (mode == 2) { sync = a_sync_hex_504b; sync_len = 4; }
    else { event_log_post_alt2(PCHAN_A_LOGMOD, 0x22, 1, &mode); return; }

    *(tmpl5_t *)body = *(const tmpl5_t *)hdr;
    body_len = 5;
    crc = 0;
    crc16_update_table_a(body, body_len, &crc);
    crc = swap_byte_pair(crc);
    p = (uint8_t *)((uint16_t)body + body_len);
    *p++ = (uint8_t)crc;
    *p = ((uint8_t *)&crc)[1];
    body_len += 2;

    cap = 0xe;                                              /* 14 chars for hex mode */
    if (mode == 2) pchan_a_hex_encode_buf(body, body_len, enc, &cap);
    else           pchan_a_escape_encode_buf(a_session_blk.escape_ctl, 0, 0, body, body_len, enc, &cap);

    if (cap == 0) { event_log_post_alt2(PCHAN_A_LOGMOD, 0xf, 5, hdr); return; }

    h = desc_pool_acquire(BUF_CLASS);
    if (!bufchain_write_seq(BUF_CLASS, h, (uint8_t *)&sync, sync_len) ||
        !bufchain_write_seq(BUF_CLASS, h, enc, cap)) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 0xb, 6, &pchan_a.f);
        desc_pool_release(BUF_CLASS, (bufh_t *)&h);
        return;
    }
    if (mode == 2) {
        if (hdr[0] == 3 || hdr[0] == 8) { tr = a_trl_short; trn = 2; }
        else                            { tr = a_trl_xon;   trn = 3; }
        if (!bufchain_write_seq(BUF_CLASS, h, (uint8_t *)&tr, trn)) {
            event_log_post_alt2(PCHAN_A_LOGMOD, 0xb, 6, &pchan_a.f);
            desc_pool_release(BUF_CLASS, (bufh_t *)&h);
            return;
        }
    }
    pchan_a_queue_commit((uint32_t *)(bufh_t *)&h, (uint8_t *)&a_outq4);
}

void pchan_a_state_init(uint8_t mode)
{
    uint16_t id;

    switch (mode) {
    case 0:
    case 1:
    case 2:
        pchan_a.f = a_status_tmpl;
        a_cmdq_in = a_inq_tmpl;
        a_cmdq_in.id = svc6_queue_create(BUF_CLASS);
        a_cmdq_in.evmask = 8;
        a_dataq_in = a_inq_tmpl;
        a_dataq_in.id = svc6_queue_create(BUF_CLASS);
        a_dataq_in.evmask = 0x10;
        a_outq3 = a_outq_tmpl;
        a_outq3.id = svc6_queue_create(BUF_CLASS);
        a_outq3.deliver = (uint16_t)pchan_a_op_fwd_rd_chain_cmd;
        a_outq4 = a_outq_tmpl;
        a_outq4.id = svc6_queue_create(BUF_CLASS);
        a_outq4.deliver = (uint16_t)b45_thunk_5028;
        a_session_blk = a_sess_tmpl;
        a_rxbuf = *(const a_rx_stash_t *)b45_pad_5281;
        break;
    default:
        event_log_post_alt2(PCHAN_A_LOGMOD, 0x25, 1, &mode);
    case 3:
    case 4:
        pchan_a.f = a_status_tmpl;
        svc6_drain_queue(BUF_CLASS, a_cmdq_in.id);
        id = a_cmdq_in.id;
        a_cmdq_in = a_inq_tmpl;
        a_cmdq_in.id = id;
        a_cmdq_in.evmask = 8;
        svc6_drain_queue(BUF_CLASS, a_dataq_in.id);
        id = a_dataq_in.id;
        a_dataq_in = a_inq_tmpl;
        a_dataq_in.id = id;
        a_dataq_in.evmask = 0x10;
        svc6_drain_queue(BUF_CLASS, a_outq3.id);
        id = a_outq3.id;
        a_outq3 = a_outq_tmpl;
        a_outq3.id = id;
        a_outq3.deliver = (uint16_t)pchan_a_op_fwd_rd_chain_cmd;
        svc6_drain_queue(BUF_CLASS, a_outq4.id);
        id = a_outq4.id;
        a_outq4 = a_outq_tmpl;
        a_outq4.id = id;
        a_outq4.deliver = (uint16_t)b45_thunk_5028;
        if (a_session_blk.h47.l != 0) {
            desc_pool_release(BUF_CLASS, &a_session_blk.h47.h);
            a_session_blk.h47.l = 0;
        }
        if (a_session_blk.h4b.l != 0) {
            desc_pool_release(BUF_CLASS, &a_session_blk.h4b.h);
            a_session_blk.h4b.l = 0;
        }
        if (a_session_blk.h4f.l != 0) {
            desc_pool_release(BUF_CLASS, &a_session_blk.h4f.h);
            a_session_blk.h4f.l = 0;
        }
        a_session_blk = a_sess_tmpl;
        a_rxbuf = *(const a_rx_stash_t *)b45_pad_5281;
        break;
    }
}

void pchan_a_clear_wait_flags(void)
{
    task_clear_flags(PCHAN_A_TASK, 1);
    task_clear_flags(PCHAN_A_TASK, 2);
    task_clear_flags(PCHAN_A_TASK, 3);
    task_clear_flags(PCHAN_A_TASK, 4);
    task_evt_clear_locked(PCHAN_A_TASK);
}

void pchan_a_close_link(void)
{
    pchan_a_state_init(4);
    pchan_a_clear_wait_flags();
    pchan_mgr_status_evt_hdlr(2);
}

/* card_msg_0f09_send_wait: a card routine between pchan routines -- the ROM places it here (link order kept) */

void card_msg_0f09_send_wait(uint16_t code)
{
    uint8_t  msg[7];
    uint16_t n;
    uint32_t h;

    msg[0] = 0x0f; msg[1] = 0x09; msg[2] = 0x01;
    *(uint16_t *)&msg[3] = 2;
    *(uint16_t *)&msg[5] = swap_byte_pair(code);        /* code byte-swapped into wire order */
    n = 7;
    h = desc_pool_acquire(BUF_CLASS);
    if (!bufchain_write_from_farmem(BUF_CLASS, h, 0, msg, n)) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 0xc, 2, &code);
        desc_pool_release(BUF_CLASS, (bufh_t *)&h);
        pchan_a_close_link();
        return;
    }
    pchan_a_queue_commit((uint32_t *)(bufh_t *)&h, (uint8_t *)&a_outq3);
}

void pchan_a_build_data_frame(uint8_t mode, uint8_t end_char, uint8_t want_xon, bufh_t *payload)
{
    uint32_t src;
    uint16_t len;
    uint16_t pos;
    uint32_t out;
    uint8_t  tail[2];
    uint16_t crc;
    uint8_t *p;
    uint8_t  have_prev;
    uint8_t  prev;
    uint8_t  chunk[0x10];
    uint16_t n;
    uint8_t  enc[0x20];
    uint16_t cap;
    uint8_t  xon;

    if (mode != 0) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 0x22, 1, &mode);
        desc_pool_release(BUF_CLASS, payload);
        *(uint32_t *)payload = 0;
        return;
    }
    src = *(uint32_t *)payload;
    *(uint32_t *)payload = 0;

    if (!desc_lookup_set_deadline(BUF_CLASS, src, 0, 0)) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 10, 6, &pchan_a.f);
        desc_pool_release(BUF_CLASS, (bufh_t *)&src);
        return;
    }
    len = desc_slot_get_field_0a(BUF_CLASS, src);
    if (len == 0) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 10, 6, &pchan_a.f);
        desc_pool_release(BUF_CLASS, (bufh_t *)&src);
        return;
    }
    out = desc_pool_acquire(BUF_CLASS);
    pos = 0;
    crc = 0;
    have_prev = 0;
    prev = 0;

    while (pos < len) {
        n = len - pos;
        if (n > 0x10) n = 0x10;

        if (!bufchain_read_seq(BUF_CLASS, src, chunk, n)) {
            event_log_post_alt2(PCHAN_A_LOGMOD, 10, 6, &pchan_a.f);
            desc_pool_release(BUF_CLASS, (bufh_t *)&src);
            desc_pool_release(BUF_CLASS, (bufh_t *)&out);
            return;
        }
        crc16_update_table_a(chunk, n, &crc);
        cap = 0x20;
        pchan_a_escape_encode_buf(a_session_blk.escape_ctl, have_prev, prev, chunk, n, enc, &cap);
        if (cap == 0 || !bufchain_write_seq(BUF_CLASS, out, enc, cap)) {
            event_log_post_alt2(PCHAN_A_LOGMOD, 10, 6, &pchan_a.f);
            desc_pool_release(BUF_CLASS, (bufh_t *)&src);
            desc_pool_release(BUF_CLASS, (bufh_t *)&out);
            return;
        }
        have_prev = 1;
        prev = *(uint8_t *)((uint16_t)chunk + n - 1);
        pos += n;
    }
    desc_pool_release(BUF_CLASS, (bufh_t *)&src);

    tail[0] = ZDLE;
    tail[1] = end_char;
    if (!bufchain_write_seq(BUF_CLASS, out, tail, 2)) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 10, 6, &pchan_a.f);
        desc_pool_release(BUF_CLASS, (bufh_t *)&out);
        return;
    }
    crc16_update_table_a(&tail[1], 1, &crc);
    crc = swap_byte_pair(crc);
    {
        p = chunk;
        *p++ = ((uint8_t *)&crc)[0];
        *p = ((uint8_t *)&crc)[1];
        cap = 0x20;
        pchan_a_escape_encode_buf(a_session_blk.escape_ctl, 0, 0, chunk, 2, enc, &cap);
        if (cap == 0 || !bufchain_write_seq(BUF_CLASS, out, enc, cap)) {
            event_log_post_alt2(PCHAN_A_LOGMOD, 10, 6, &pchan_a.f);
            desc_pool_release(BUF_CLASS, (bufh_t *)&out);
            return;
        }
        if (want_xon) {
            xon = 0x11;
            if (!bufchain_write_seq(BUF_CLASS, out, &xon, 1)) {
                event_log_post_alt2(PCHAN_A_LOGMOD, 10, 6, &pchan_a.f);
                desc_pool_release(BUF_CLASS, (bufh_t *)&out);
                return;
            }
        }
    }
    pchan_a_queue_commit((uint32_t *)(bufh_t *)&out, (uint8_t *)&a_outq4);
}

void pchan_a_cmd_send_tmpl_259(void) { tmpl3_t b; b = *(const tmpl3_t *)a_str_rz; pchan_a_send_template_msg((uint8_t *)&b, 3); }

void pchan_a_send_zrqinit_hex(void)
{
    uint8_t buf[5];
    buf[0] = 0; buf[1] = 0; buf[2] = 0; buf[3] = 0; buf[4] = 0;
    pchan_a_build_send_frame(2, buf);
}

void pchan_a_cmd_03_4args(const uint8_t a[4])
{   uint8_t h[5];  h[0] = ZACK;  *(quad_t *)&h[1] = *(const quad_t *)a;  pchan_a_build_send_frame(2, h); }

void pchan_a_cmd_04_and_data(bufh_t *file_info)
{
    uint8_t h[5];  h[0] = ZFILE;  h[1] = 0;  h[2] = 0;  h[3] = 0;  h[4] = 1;
    pchan_a_build_send_frame(0, h);
    pchan_a_build_data_frame(0, 0x6b, 1, file_info);
}

void pchan_a_cmd_08_no_args(void)
{   uint8_t h[5];  h[0] = ZFIN;  h[1] = 0;  h[2] = 0;  h[3] = 0;  h[4] = 0;  pchan_a_build_send_frame(2, h); }

void pchan_a_cmd_0a_4args(const uint8_t a[4])
{   uint8_t h[5];  h[0] = ZDATA;  *(quad_t *)&h[1] = *(const quad_t *)a;  pchan_a_build_send_frame(0, h); }

void pchan_a_cmd_0b_4args(const uint8_t a[4])
{   uint8_t h[5];  h[0] = ZEOF;  *(quad_t *)&h[1] = *(const quad_t *)a;  pchan_a_build_send_frame(2, h); }

void pchan_a_cmd_10_no_args(void)
{   uint8_t h[5];  h[0] = ZCAN;  h[1] = 0;  h[2] = 0;  h[3] = 0;  h[4] = 0;  pchan_a_build_send_frame(2, h); }

void pchan_a_cmd_send_tmpl_25c(void) { tmpl3_t b; b = *(const tmpl3_t *)a_str_oo; pchan_a_send_template_msg((uint8_t *)&b, 2); }

void pchan_a_purge_outq4(void)
{
    svc6_drain_queue(BUF_CLASS, a_outq4.id);
    a_outq4.count = 0;
}

uint8_t pchan_a_open_request(uint8_t a, uint8_t a2)
{
    pchan_a_state_init(a);
    pchan_a_clear_wait_flags();
    if (a != 3)
        return 0;
    if (a2) {
        event_log_post_alt(8, 0x28, 1, &a2);
        return 1;
    }
    pchan_a.f.session_state = 0;
    task_signal_alt(0x33, 1);
    return 2;
}

uint8_t pchan_a_get_params(uint8_t chan, uint8_t out[3])
{
    /* member stores compile pointer-first (addr-before-value), matching the ROM; the array-index
     * form out[0]=0x20 compiled value-first. Inline cast keeps the frame local-free (inline-ix). */
    if (chan == 0) {
        ((struct pchan_a_params *)out)->kind = 0x20;
        ((struct pchan_a_params *)out)->stash = 0x0015;
        return 0;
    }
    return 1;
}

uint8_t pchan_a_close_request(uint8_t arg1)
{
    if (pchan_a.f.session_state == 5) {
        event_log_post_alt(8, 0x29, 1, &arg1);
        return 0;
    }
    if (arg1 == 0) {
        task_signal_alt(0x33, 2);
        return 2;
    }
    if (arg1 > 1)
        event_log_post_alt(8, 0x17, 1, &arg1);
    pchan_a_state_init(4);
    pchan_a_clear_wait_flags();
    return 0;
}

void pchan_a_flush_request(uint8_t arg1)
{
    if (pchan_a.f.session_state == 5) {
        event_log_post_alt(8, 0x2a, 1, &arg1);
    } else {
        switch (arg1) {
        case 3: pchan_a_queue_drain((uint8_t *)&a_outq3); break;
        case 4: pchan_a_queue_drain((uint8_t *)&a_outq4); break;
        default: event_log_post_alt(8, 0x24, 1, &arg1); break;
        }
    }
}

void pchan_a_send_queue3(bufh_t *h)
{
    if (!h || *(uint32_t *)h == 0) { event_log_post_alt2(PCHAN_A_LOGMOD, 0x1a, 0, 0); return; }
    if (pchan_a.f.session_state == PCHAN_A_CLOSED) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 0x23, 0, 0);
        desc_pool_release(BUF_CLASS, h); *(uint32_t *)h = 0;
        return;
    }
    pchan_a_enqueue_tx_and_signal(h, &a_cmdq_in);
}

void pchan_a_send_queue4(bufh_t *h)
{
    if (!h || *(uint32_t *)h == 0) { event_log_post_alt2(PCHAN_A_LOGMOD, 0x18, 0, 0); return; }
    if (pchan_a.f.session_state == PCHAN_A_CLOSED) {
        event_log_post_alt2(PCHAN_A_LOGMOD, 0x21, 0, 0);
        desc_pool_release(BUF_CLASS, h); *(uint32_t *)h = 0;
        return;
    }
    pchan_a_enqueue_tx_and_signal(h, &a_dataq_in);
}

uint16_t pchan_a_task_main(void)
{
    uint8_t     rec[10];
    uint8_t     unhandled = 1;
    pchan_evt_t ev;

#define A_EV(cond, c) if (cond) { unhandled = 0; ev = *(const pchan_evt_t *)b45_tmpl_5006; ev.code = (c); if (!pchan_a_sess_event_disp(&ev)) return 0; }

    A_EV(event_grp0.b.ctl_events & 1, 0)
    A_EV(event_grp0.b.ctl_events & 2, 1)
    A_EV(event_grp0.b.ctl_events & 4, 2)
    A_EV(event_grp0.b.ctl_events & 8, 3)
    A_EV(event_grp23.w & 1, 4)
    A_EV(event_grp23.w & 2, 5)
    A_EV(event_grp23.w & 4, 6)
    if (event_grp23.w & 0x08) {
        unhandled = 0;
        ev = *(const pchan_evt_t *)b45_tmpl_5006;
        if (pchan_a_rx_parse_header(&ev) && !pchan_a_sess_event_disp(&ev)) return 0;
    }
    if (event_grp23.w & 0x10) {
        unhandled = 0;
        ev = *(const pchan_evt_t *)b45_tmpl_5006;
        if (pchan_a_rx_frame_decode(&ev) && !pchan_a_sess_event_disp(&ev)) return 0;
    }
    if (unhandled) {
        *(uint16_t *)&rec[0] = event_grp23.w;
        rec[2] = event_grp0.b.ctl_events; rec[3] = event_grp0.b.line_call_status_flags; rec[4] = pchan_a.f.session_state;
        event_log_post_alt2(PCHAN_A_LOGMOD, 0x26, 5, rec);
    }
    return 0;
#undef A_EV
}
