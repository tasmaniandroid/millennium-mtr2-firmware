/* PCHOPTHK.C -- Protocol-channel op thunks for channels A and B (open, get params, send queue, flush, close).
 * Window 42, logical 68DC-7979; 27 C function(s), 1 assembly routine(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_pchan_mgr_status_evt_hdlr
	.public	_pchan_mgr_tx_line_or_drop
	.public	_B42_DATA_7652
	.public	_pchan_mgr_endpoint_handler
	.public	_pchan_mgr_init_mode2
	.public	_pchan_mgr_init_mode1
	.public	_pchan_mgr_init_mode0
	.public	_pchan_mgr_rx_chan_or_drop
	.public	_pchan_mgr_cmd_state_step
#endasm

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
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "PERIPH.H"








#ifdef BANK42_SRC_ALIASES







#endif




extern const b42_ftab_698f_ft b42_ftab_698f[];

extern const struct b42_sess_t pchan_mgr_sess_tmpl;


extern const b42_fn2_t b42_ftab_691f[];




extern const b42_ftab_69bf_ft b42_ftab_69bf[];


struct ctx_b42 { uint8_t *p1; uint16_t p2; struct t3_b42 x; struct t3_b42 y; };



extern const b42_ftab_695f_ft b42_ftab_695f[];


extern const b42_ftab_69ef_ft b42_ftab_69ef[];


extern const b42_ftab_6a1f_ft b42_ftab_6a1f[];

extern const b42_fn2_t b42_ftab_691f[2];

extern const b42_ftab_695f_ft b42_ftab_695f[2];

extern const b42_ftab_698f_ft b42_ftab_698f[2];

extern const b42_ftab_69bf_ft b42_ftab_69bf[2];

extern const b42_ftab_69ef_ft b42_ftab_69ef[2];

extern const b42_ftab_6a1f_ft b42_ftab_6a1f[2];

/* ---- functions this module calls ---- */
extern uint8_t pchan_a_open_request(uint8_t a, uint8_t a2);
extern uint8_t pchan_b_open_request(uint8_t arg1, uint8_t arg2);
extern uint8_t pchan_a_get_params(uint8_t chan, uint8_t out[3]);
extern uint8_t pchan_b_params_fill_mode2_alt(uint8_t mode, uint8_t *out);
extern uint8_t pchan_a_close_request(uint8_t arg1);
extern uint8_t pchan_b_close_request(uint8_t arg1);
extern void pchan_a_flush_request(uint8_t a);
extern void pchan_b_flush_request(uint8_t a);
extern void pchan_a_send_queue3(bufh_t *h);
extern void pchan_b_send_queue3(bufh_t *h);
extern void pchan_a_send_queue4(bufh_t *h);
extern void pchan_b_send_queue4(bufh_t *h);

extern uint8_t blkq_pop_head(uint8_t *ctl, uint8_t *tbl, uint8_t none);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
void blkq_push_tail(uint8_t *ctl, uint8_t *tbl, uint8_t none, uint8_t id);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern uint8_t bufchain_write_seq(uint8_t cls, uint32_t h, const void *src, uint16_t n);
extern uint32_t desc_pool_acquire(uint8_t cls);
extern void desc_pool_release_alt(uint8_t cls, uint32_t *p);
extern void event_log_post_alt(uint16_t a, uint16_t b, uint16_t c, void *d);
extern void event_log_post_alt2(uint8_t a, uint8_t b, uint8_t c, const void *d);
extern uint8_t  reset_clear_pending();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint16_t swap_byte_pair(void *p);
extern uint8_t  uart1_write();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
void pchan_op_open_a_thunk(uint8_t a, uint8_t b);
void pchan_op_open_b_thunk(uint8_t a, uint8_t b);
void pchan_op_get_params_a_thunk(uint8_t a, uint16_t b);
void pchan_op_get_params_b_thunk(uint8_t a, uint16_t b);
void pchan_op_close_a_thunk(uint8_t a);
void pchan_op_close_b_thunk(uint8_t a);
void pchan_op_flush_a_thunk(uint8_t a);
void pchan_op_flush_b_thunk(uint8_t a);
void pchan_op_send3_a_thunk(uint16_t a);
void pchan_op_send3_b_thunk(uint16_t a);
void pchan_op_send4_a_thunk(uint16_t a);
void pchan_op_send4_b_thunk(uint16_t a);
void pchan_mgr_init_mode(uint8_t mode);
void pchan_mgr_send_status_rpt(void *rec);
void bank42_state_defaults_reset(void);
uint8_t pchan_mgr_open_channel_exec(void);
uint8_t pchan_mgr_close_link_finish(void);
uint8_t pchan_mgr_ep_cmd_validate(uint8_t id, void *av, void *bv, void *payload);
uint8_t pchan_mgr_cmd_phase1_disp(void);
void pchan_mgr_init_mode0(void);
void pchan_mgr_init_mode1(void);
void pchan_mgr_init_mode2(void);
uint16_t pchan_mgr_endpoint_handler(uint8_t *m, uint16_t reply);
void pchan_mgr_status_evt_hdlr(uint8_t ev);
void pchan_mgr_cmd_state_step(uint8_t cmd);
uint8_t pchan_mgr_tx_line_or_drop(uint8_t *arg1);
void pchan_mgr_rx_chan_or_drop(uint32_t *h);

/* pchan_mgr_sess_tmpl @ 42:68dc-68e3: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const struct b42_sess_t pchan_mgr_sess_tmpl = { { 0x0f, 0x02, 0x03, 0x03, 0x00, 0x00, 0x00 } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void pchan_op_open_a_thunk(uint8_t a, uint8_t b) { pchan_a_open_request(a, b); }

void pchan_op_open_b_thunk(uint8_t a, uint8_t b) { pchan_b_open_request(a, b); }

/* b42_ftab_691f @ 42:691f-6923: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const b42_fn2_t b42_ftab_691f[2] = { (b42_fn2_t)pchan_op_open_a_thunk, (b42_fn2_t)pchan_op_open_b_thunk };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void pchan_op_get_params_a_thunk(uint8_t a, uint16_t b) { pchan_a_get_params(a, b); }

void pchan_op_get_params_b_thunk(uint8_t a, uint16_t b) { pchan_b_params_fill_mode2_alt(a, b); }

/* b42_ftab_695f @ 42:695f-6963: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const b42_ftab_695f_ft b42_ftab_695f[2] = { (b42_ftab_695f_ft)pchan_op_get_params_a_thunk, (b42_ftab_695f_ft)pchan_op_get_params_b_thunk };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void pchan_op_close_a_thunk(uint8_t a) { pchan_a_close_request(a); }

void pchan_op_close_b_thunk(uint8_t a) { pchan_b_close_request(a); }

/* b42_ftab_698f @ 42:698f-6993: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const b42_ftab_698f_ft b42_ftab_698f[2] = { (b42_ftab_698f_ft)pchan_op_close_a_thunk, (b42_ftab_698f_ft)pchan_op_close_b_thunk };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void pchan_op_flush_a_thunk(uint8_t a) { pchan_a_flush_request(a); }

void pchan_op_flush_b_thunk(uint8_t a) { pchan_b_flush_request(a); }

/* b42_ftab_69bf @ 42:69bf-69c3: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const b42_ftab_69bf_ft b42_ftab_69bf[2] = { (b42_ftab_69bf_ft)pchan_op_flush_a_thunk, (b42_ftab_69bf_ft)pchan_op_flush_b_thunk };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void pchan_op_send3_a_thunk(uint16_t a) { pchan_a_send_queue3(a); }

void pchan_op_send3_b_thunk(uint16_t a) { pchan_b_send_queue3(a); }

/* b42_ftab_69ef @ 42:69ef-69f3: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const b42_ftab_69ef_ft b42_ftab_69ef[2] = { (b42_ftab_69ef_ft)pchan_op_send3_a_thunk, (b42_ftab_69ef_ft)pchan_op_send3_b_thunk };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void pchan_op_send4_a_thunk(uint16_t a) { pchan_a_send_queue4(a); }

void pchan_op_send4_b_thunk(uint16_t a) { pchan_b_send_queue4(a); }

/* b42_ftab_6a1f @ 42:6a1f-6a23: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const b42_ftab_6a1f_ft b42_ftab_6a1f[2] = { (b42_ftab_6a1f_ft)pchan_op_send4_a_thunk, (b42_ftab_6a1f_ft)pchan_op_send4_b_thunk };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

#include "BLKQUEUE.H"
#include "SIODRV1.H"
/* prototypes from PCHAMAIN.H, PCHBMAIN.H, PCHOPTHK.H, PERMSG.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern uint16_t periph_msg_transmit(void **msgp);
void pchan_mgr_init_mode(uint8_t mode)
{
    uint8_t i;
    uint8_t r;
    switch (mode) {
    case 0:
    case 1:
    case 2:
        b42_sess.blk = pchan_mgr_sess_tmpl;
        b42_in_handler = 0;
        b42_busy2 = 0;
        b42_reply_ptr = 0;
        uart1_reset_state(mode);
        for (i = 0; i <= 1; i++)
            r = b42_ftab_691f[i](mode, 3);
        break;
    default:
        event_log_post_alt2(7, 0x1e, 1, &mode);
        break;
    }
}

void pchan_mgr_send_status_rpt(void *rec)
{
    uint8_t r;
    uint16_t x;
    if (b42_in_handler == 0 && b42_reply_ptr != 0 && b42_sess.b[0] != 0x0f) {
        x = 7;
        if (x > 0xfa) {
            event_log_post_alt2(7, 0x0b, 2, &x);
        } else {
            if (b42_busy2) {
                b42_busy2 = 0;
                if ((uint16_t)rec == 0x970b) rec = ram_u8_9000;
            }
            ((struct b42_rep *)b42_reply_ptr)->a = b42_sess.b[0];
            ((struct b42_rep *)b42_reply_ptr)->b = 9;
            ((struct b42_rep *)b42_reply_ptr)->c = 1;
            ((struct b42_rep *)b42_reply_ptr)->d = 2;
            ((struct b42_rep *)b42_reply_ptr)->e = swap_byte_pair(rec);
            r = periph_msg_transmit((void **)&b42_reply_ptr);
        }
    }
}

/* bank42_state_defaults_reset: a bank42 routine between pchan routines -- the ROM places it here (link order kept) */

void bank42_state_defaults_reset(void)
{
    uint8_t r;
    event_log_post_alt2(7, 9, 0, (void *)0);
    if (b42_sess.b[3] != 3) r = reset_clear_pending(1);
    if (b42_sess.b[1] != 2) r = b42_ftab_698f[b42_sess.b[1]](1);
    pchan_mgr_send_status_rpt(&ncc_busy_flag_970b);
    b42_sess.blk = pchan_mgr_sess_tmpl;
    b42_busy2 = 0;
}

uint8_t pchan_mgr_open_channel_exec(void)
{
    uint8_t r;
    if (b42_sess.b[1] == 2) {
        event_log_post_alt2(7, 0x14, 7, b42_sess.b);
        bank42_state_defaults_reset();
        return 1;
    }
    b42_sess.b[5] = 3;
    r = b42_ftab_691f[b42_sess.b[1]](3, b42_sess.b[2]);
    switch (r) {
    case 0:
        b42_sess.b[5] = 4;
        b42_sess.b[4] = 4;
        pchan_mgr_send_status_rpt(ram_u8_9000);
        return 0;
    case 1:
        event_log_post_alt2(7, 0x17, 7, b42_sess.b);
        bank42_state_defaults_reset();
        return 1;
    case 2:
        return 2;
    default:
        event_log_post_alt2(7, 0x1d, 1, &r);
        bank42_state_defaults_reset();
        return 1;
    }
}

uint8_t pchan_mgr_close_link_finish(void)
{
    uint8_t r;
    if (b42_sess.b[3] == 3) {
        event_log_post_alt2(7, 0x0c, 7, b42_sess.b);
        bank42_state_defaults_reset();
        return 0;
    }
    b42_sess.b[6] = 1;
    r = reset_clear_pending(0);
    if (r == 2) return 2;
    b42_sess.b[6] = 2;
    b42_sess.b[4] = 2;
    pchan_mgr_send_status_rpt(&ncc_busy_flag_970b);
    b42_sess.blk = pchan_mgr_sess_tmpl;
    b42_busy2 = 0;
    return 0;
}

uint8_t pchan_mgr_ep_cmd_validate(uint8_t id, void *av, void *bv, void *payload)
{
    struct out3_b42 out;
    struct ctx_b42 ctx;
    uint8_t r;
    if (id > 0x0e) { event_log_post_alt2(7, 0x10, 1, &id); return 1; }
    if (((uint8_t *)av)[0] > 1) { event_log_post_alt2(7, 0x11, 2, ((uint8_t *)av)); return 1; }
    if (((uint8_t *)bv)[0] > 2) { event_log_post_alt2(7, 0x0e, 2, ((uint8_t *)bv)); return 1; }
    b42_sess.b[0] = id;
    b42_sess.b[1] = ((uint8_t *)av)[0];
    b42_sess.b[2] = ((uint8_t *)av)[1];
    b42_sess.b[3] = ((uint8_t *)bv)[0];
    b42_sess.b[4] = 3;
    b42_sess.b[6] = 3;
    r = b42_ftab_695f[b42_sess.b[1]](b42_sess.b[2], &out);
    if (r) r = 1;
    else {
        ctx.p1 = pchan_endpoint_cmd_ctx_p1;
        ctx.p2 = pchan_endpoint_cmd_ctx_p2;
        ctx.x = g_b66a;
        ctx.y = g_b66d;
        r = uart1_open(((uint8_t *)bv)[0], &ctx, ((uint8_t *)bv)[1], (uint8_t *)payload, out.a, out.w);
    }
    switch (r) {
    case 0:
        b42_sess.b[6] = 4;
        return pchan_mgr_open_channel_exec();
    case 1:
        event_log_post_alt2(7, 8, 7, b42_sess.b);
        bank42_state_defaults_reset();
        return 1;
    case 2:
        return 2;
    default:
        event_log_post_alt2(7, 0x1d, 1, &r);
        bank42_state_defaults_reset();
        return 1;
    }
}

uint8_t pchan_mgr_cmd_phase1_disp(void)
{
    uint8_t r;
    b42_sess.b[4] = 1;
    b42_sess.b[5] = 1;
    r = b42_ftab_698f[b42_sess.b[1]](0);
    if (r == 2) return 2;
    b42_sess.b[5] = 2;
    return pchan_mgr_close_link_finish();
}

void pchan_mgr_init_mode0(void) { pchan_mgr_init_mode(0); }

void pchan_mgr_init_mode1(void) { pchan_mgr_init_mode(1); }

void pchan_mgr_init_mode2(void) { pchan_mgr_init_mode(2); }

uint16_t pchan_mgr_endpoint_handler(uint8_t *m, uint16_t reply)
{
    uint8_t plen;
    uint16_t pl;
    uint8_t r;
    uint32_t h;
    uint32_t nh;
    b42_in_handler = 1;
    if (m[2] != 0 && m[2] != 4) {
        event_log_post_alt2(7, 0x1a, 9, m);
        b42_in_handler = 0;
        return 0x6f00;
    }
    if (m[2] == 4) h = *(uint32_t *)(m + 10);
    else h = 0;
    if (b42_sess.b[0] != 0x0f) {
        if (b42_sess.b[0] != m[1]) {
            event_log_post_alt2(7, 0x12, 9, m);
            if (h) desc_pool_release_alt(9, &h);
            b42_in_handler = 0;
            return 0x970e;
        }
    }
    if ((m[2] == 0 && *(uint16_t *)(m + 3) < 4) || (m[2] == 4 && *(uint16_t *)(m + 3) < 9)) {
        event_log_post_alt2(7, 5, 9, m);
        if (h) desc_pool_release_alt(9, &h);
        b42_in_handler = 0;
        return 0x6700;
    }
    if (m[5] != 0xff) {
        event_log_post_alt2(7, 3, 9, m);
        if (h) desc_pool_release_alt(9, &h);
        b42_in_handler = 0;
        return 0x6e00;
    }
    if ((m + 5)[1] == 0xf5) {
        if (m[2] == 4) {
            event_log_post_alt2(7, 0x13, 9, m);
            desc_pool_release_alt(9, &h);
            b42_in_handler = 0;
            return 0x6f00;
        }
        if (b42_sess.b[0] != 0x0f) {
            event_log_post_alt2(7, 0x0a, 9, m);
            b42_in_handler = 0;
            return 0x6f00;
        }
        plen = (uint8_t)(*(uint16_t *)(m + 3) - 15 + 5 + 1);
        if (*(uint16_t *)((m + 5) + 2) != 0 || m[9] != (uint8_t)(plen + 4)) {
            event_log_post_alt2(7, 0x0f, 9, m);
            b42_in_handler = 0;
            return 0x6f00;
        }
        if (plen == 0) pl = 0;
        else pl = (uint16_t)(m + 0x0e);
        r = pchan_mgr_ep_cmd_validate(m[1], m + 0x0a, m + 0x0c, (void *)pl);
        switch (r) {
        case 0:
            b42_in_handler = 0;
            return 0x9000;
        case 1:
            event_log_post_alt2(7, 7, 7, b42_sess.b);
            b42_in_handler = 0;
            return 0x970c;
        case 2:
            b42_reply_ptr = reply;
            b42_in_handler = 0;
            return 0xff07;
        default:
            event_log_post_alt2(7, 0x1d, 1, &r);
            bank42_state_defaults_reset();
            b42_in_handler = 0;
            return 0x970c;
        }
    } else if ((m + 5)[1] == 0xf6) {
        b42_busy2 = 1;
        if (m[2] == 4) {
            event_log_post_alt2(7, 2, 9, m);
            desc_pool_release_alt(9, &h);
        }
        if (b42_sess.b[0] == 0x0f || b42_sess.b[4] == 2 || b42_sess.b[4] == 1) {
            event_log_post_alt2(7, 0x0a, 9, m);
            b42_in_handler = 0;
            b42_busy2 = 0;
            return 0x9000;
        }
        if (*(uint16_t *)(m + 3) != 5) event_log_post_alt2(7, 6, 9, m);
        if (*(uint16_t *)((m + 5) + 2) != 0 || m[9] != 0) event_log_post_alt2(7, 0x0f, 9, m);
        if (2 == pchan_mgr_cmd_phase1_disp()) {
            b42_reply_ptr = reply;
            b42_in_handler = 0;
            return 0xff07;
        }
        b42_in_handler = 0;
        b42_busy2 = 0;
        return 0x9000;
    } else {
        if (b42_sess.b[4] != 4) {
            event_log_post_alt2(7, 0x16, 9, m);
            if (h) desc_pool_release_alt(9, &h);
            b42_in_handler = 0;
            return 0x970d;
        }
        nh = desc_pool_acquire(9);
        if (!bufchain_write_seq(9, nh, m, *(uint16_t *)(m + 3) + 5)) {
            event_log_post_alt2(7, 0x18, *(uint16_t *)(m + 3) + 5, m);
            desc_pool_release_alt(9, &nh);
            if (h) desc_pool_release_alt(9, &h);
            b42_in_handler = 0;
            return 0x6f00;
        }
        b42_ftab_69ef[b42_sess.b[1]](&nh);
        b42_reply_ptr = reply;
        b42_in_handler = 0;
        return 0xff07;
    }
}

void pchan_mgr_status_evt_hdlr(uint8_t ev)
{
    uint8_t r;
    switch (ev) {
    case 0:
        b42_sess.b[5] = 4;
        b42_sess.b[4] = 4;
        pchan_mgr_send_status_rpt(ram_u8_9000);
        break;
    case 1:
        bank42_state_defaults_reset();
        break;
    case 2:
        r = pchan_mgr_close_link_finish();
        break;
    default:
        event_log_post_alt2(7, 0x1c, 1, &ev);
        break;
    }
}

void pchan_mgr_cmd_state_step(uint8_t cmd)
{
    uint8_t r;
    switch (cmd) {
    case 0:
        b42_sess.b[6] = 4;
        r = pchan_mgr_open_channel_exec();
        break;
    case 1:
        bank42_state_defaults_reset();
        break;
    case 2:
        if (b42_sess.b[5] != 2) {
            bank42_state_defaults_reset();
            break;
        }
        b42_sess.b[6] = 2;
        b42_sess.b[4] = 2;
        pchan_mgr_send_status_rpt(&ncc_busy_flag_970b);
        b42_sess.blk = pchan_mgr_sess_tmpl;
        b42_busy2 = 0;
        break;
    case 5:
        if (b42_sess.b[1] == 2 || b42_sess.b[5] == 2) {
            event_log_post_alt2(7, 0x15, 7, b42_sess.b);
        } else {
            b42_ftab_69bf[b42_sess.b[1]](4);
        }
        break;
    default:
        event_log_post_alt2(7, 0x1b, 1, &cmd);
        break;
    }
}

uint8_t pchan_mgr_tx_line_or_drop(uint8_t *arg1)
{
    if (b42_sess.b[3] == 3 || b42_sess.b[6] != 4) {
        event_log_post_alt(7, 0xd, 7, 0xcb07);
        desc_pool_release_alt(9, arg1);
        *(uint32_t *)arg1 = 0;
        return 0;
    }
    uart1_write(arg1);   /* residue path falls off: ROM emits no XOR A here */
}

/* pchan_mgr_rd_chain_cmd_hdlr (42:7652): _pchan_mgr_rd_chain_cmd_hdlr -- bank 42 logical 7652-7907 (694 B) -- hand assembly, ASM\PCHOPTHK.ASI */
#asm
	.cseg
	.include	"ASM\PCHOPTHK.ASI"
#endasm

void pchan_mgr_rx_chan_or_drop(uint32_t *h)
{
    if (b42_sess.b[1] == 2 || b42_sess.b[5] == 2) {
        event_log_post_alt2(7, 0x15, 7, b42_sess.b);
        desc_pool_release_alt(9, h);
        *h = 0;
    } else {
        b42_ftab_6a1f[b42_sess.b[1]](h);
    }
}
