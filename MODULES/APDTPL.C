/* APDTPL.C -- APDU templates, response status build, step copy templates.
 * 15 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_apdu_ok_reply_if_sess4
	.public	_apdu_session_clear_ctx
	.public	_apdu_session_proc_a
	.public	_apdu_session_proc_b
#endasm

#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDU_FRA.H"
#include "APDUFN.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "PERMSG.H"
/* prototypes from APDTAB.H, APDTPL.H, CRDBCD.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern uint16_t apdu_cmd_forward_to_ctx(void **msgp, const uint16_t *cell);
extern const uint16_t *apdu_cur_handler_get(void);
extern void apdu_handler_check(uint16_t arg);
extern void apdu_proto_reset(uint16_t unused);
extern void apdu_resp_send_wrap(void *buf, uint16_t status);
extern void card_record_build_bcd_9x(const uint8_t *ctx, uint8_t *out);
extern void card_sec_verify_cmp_large(const uint8_t *ctx, long units);
extern uint16_t card_security_next_set_idx(void);
extern int32_t card_value_decode_times(const uint8_t *ctx);

/* ---- functions this module calls ---- */
extern uint16_t apdu_ok_reply_if_sess4_far(apdu_frame_t *msg, uint8_t *out);
extern void apdu_route_sel_token_by_sw(void *buf, uint16_t status);
extern char card_rec_build_match_type(const uint8_t *ctx);
extern char card_sec_bitmap_apply_cmp(const uint8_t *data13);
extern char card_sec_bitmap_build(const uint8_t *ctx);
extern uint16_t far_apdu_ok_reply_if_sess4(uint16_t arg);
extern uint16_t far_apdu_session_clear_ctx(uint16_t a, uint16_t b);
extern uint16_t far_apdu_session_proc_a(apdu_frame_t *msg, uint8_t *out);
extern uint16_t far_apdu_session_proc_b(apdu_frame_t *msg, uint8_t *out);

/* ---- functions defined in this module ---- */
void apdu_resp_status_build(apdu_status_rec_t *rec, uint8_t kind);
uint16_t apdu_step_copy_template_a(const apdu_frame_t *reply, uint8_t *out);
uint16_t apdu_step_copy_template_b(const apdu_frame_t *reply, uint8_t *out);
uint16_t apdu_step_copy_template_c(const apdu_frame_t *reply, uint8_t *out);
uint16_t apdu_step_far6f_template(const apdu_frame_t *reply, uint8_t *out);
uint16_t apdu_session_proc_a(apdu_frame_t *msg, uint8_t *out);
uint16_t apdu_session_proc_b(apdu_frame_t *msg, uint8_t *out);
uint16_t apdu_session_clear_ctx(uint16_t a, uint16_t b);
uint16_t apdu_ok_reply_if_sess4(uint16_t arg);
uint16_t apdu_session_state_machine(uint8_t op);
uint16_t apdu_session_step_current(void);
uint16_t apdu_session_step_1(uint16_t arg);
uint16_t apdu_sess_start_u32_check(uint32_t want, uint8_t pad, apdu_status_rec_t *rec);
uint16_t apdu_session_step_2(void);
uint16_t apdu_session_step_4(void);

#include <STRING.H>

/* apdu_tpl_a @ 78:642e-6438: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t apdu_tpl_a[10]  = { 0x08, 0x0c, 0x00, 0x05, 0x00, 0x80, 0xd4, 0x00, 0x00, 0x0d };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* apdu_tpl_d7 @ 78:6438-6443: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t apdu_tpl_d7[11] = { 0x08, 0x0c, 0x00, 0x06, 0x00, 0x80, 0xd7, 0x00, 0x00, 0x01, 0x01 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* apdu_tpl_b @ 78:6443-6453: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t apdu_tpl_b[16]  = { 0x08, 0x0c, 0x00, 0x0b, 0x00, 0x80, 0xd5, 0x00, 0x08, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* apdu_tpl_c @ 78:6453-6463: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t apdu_tpl_c[16]  = { 0x08, 0x0c, 0x00, 0x0b, 0x00, 0x80, 0xd6, 0x00, 0x08, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void apdu_resp_status_build(apdu_status_rec_t *rec, uint8_t kind)
{
    if (kind == 8) {
        memset(rec, 0, sizeof *rec);
        rec->valid = 0;
    } else {
        rec->valid = 1;
        card_record_build_bcd_9x(apdu_sess_ctx, rec->ctx10);
        rec->value = card_value_decode_times(apdu_sess_ctx);
    }
    if (kind != 9) {
        apdu_last_kind = kind;
        rec->kind = kind;
    } else {
        rec->kind = apdu_last_kind;
    }
}

uint16_t apdu_step_copy_template_a(const apdu_frame_t *reply, uint8_t *out)
{
    if (apdu_step == 0) {
        apdu_step = apdu_step_copy_template_a;
        *(tpl10_t *)out = *(const tpl10_t *)apdu_tpl_a;
        return ST_SEND;
    }
    memcpy(apdu_sess_ctx, (const uint8_t *)reply + 5, 13);   /* store the 13 reply bytes */
    apdu_step = 0;
    return ST_A_REPLY;
}

uint16_t apdu_step_copy_template_b(const apdu_frame_t *reply, uint8_t *out)
{
    (void)reply; (void)out;
    apdu_step = 0;
    return ST_B_DONE;
}

uint16_t apdu_step_copy_template_c(const apdu_frame_t *reply, uint8_t *out)
{
    (void)reply; (void)out;
    apdu_step = 0;
    return ST_C_DONE;
}

uint16_t apdu_step_far6f_template(const apdu_frame_t *reply, uint8_t *out)
{
    uint16_t idx;
    if (apdu_step == 0)
        apdu_step = apdu_step_far6f_template;
    if ((idx = card_security_next_set_idx()) != 0) {
        *(tpl11_t *)out = *(const tpl11_t *)apdu_tpl_d7;
        ((uint16_t *)(out + 5))[1] = swap_byte_pair(idx);   /* 1-arg value form */
    } else {
        apdu_step = 0;
        return ST_D7_NONE;
    }
    return ST_SEND;
}

uint16_t apdu_session_proc_a(apdu_frame_t *msg, uint8_t *out)
{
    uint16_t r;                 /* first-declared -> ix-2 (matches ROM slot layout) */
    apdu_status_rec_t rec;
    char ok;                    /* ix-0x13 */
    if (msg == 0) {
        apdu_step = 0;
        card_sec_verify_cmp_large(apdu_sess_ctx, apdu_u32_lo.l);        /* u32 at cc7b */
        r = apdu_step_copy_template_c(msg, out);
    } else {
        /* reply_sw inlined (ROM computes it inline, no call): SW = payload[len-2..len-1] big-endian.
         * Assign-in-condition keeps the SW in HL across the store (ROM: no reload before the compare). */
        if ((r = (uint16_t)((*((const uint8_t *)msg + 5 + msg->len - 2) << 8)
                          + *((const uint8_t *)msg + 5 + msg->len - 1))) == SW_OK)
            r = (uint16_t)apdu_step(msg, out);    /* 012bd DE-dispatch through the step fn-ptr */
    }
    while (r != ST_SEND && r != ST_DONE) {
        switch (r) {
        case ST_C_DONE:
            r = apdu_step_copy_template_b(msg, out);
            break;
        case ST_B_DONE:
            r = apdu_step_copy_template_a(msg, out);
            break;
        case ST_A_REPLY:
            apdu_resp_status_build(&rec, 9);
            ok = card_sec_bitmap_apply_cmp((const uint8_t *)msg + 5);
            ok = 1;             /* 2.12: the compare result is overridden -- the run always reports 0x9000 */
            if (ok)
                apdu_route_sel_token_by_sw(&rec, SW_OK);
            else
                apdu_route_sel_token_by_sw(&rec, SW_FW_MISMATCH);
            r = ST_DONE;
            break;
        default:
            apdu_resp_status_build(&rec, 9);
            apdu_route_sel_token_by_sw(&rec, r);
            r = ST_DONE;
            break;
        }
    }
    return r;
}

uint16_t apdu_session_proc_b(apdu_frame_t *msg, uint8_t *out)
{
    uint16_t r;                 /* first-declared -> ix-2 */
    apdu_status_rec_t rec;
    if (msg == 0) {
        apdu_retry = 0;
        apdu_step  = 0;
        r = apdu_step_copy_template_a(msg, out);
    } else {
        if ((r = (uint16_t)((*((const uint8_t *)msg + 5 + msg->len - 2) << 8)
                          + *((const uint8_t *)msg + 5 + msg->len - 1))) == SW_OK)
            r = (uint16_t)apdu_step(msg, out);
    }
    while (r != ST_SEND && r != ST_DONE) {
        switch (r) {
        case ST_A_REPLY:
            /* inverted top test (R2): ROM lays the record-build-failed (9500) block LAST */
            if (card_rec_build_match_type(apdu_sess_ctx)) {
                if (!card_sec_bitmap_build(apdu_sess_ctx)) {
                    if (apdu_retry++ < 1) {                  /* inc first, test old < 1 -> cp 1;jr nc (R6/R3) */
                        r = apdu_step_copy_template_c(msg, out);
                    } else {
                        apdu_resp_status_build(&rec, 8);
                        apdu_resp_send_wrap(&rec, SW_FW_MISMATCH);      /* 9506 */
                        r = ST_DONE;
                    }
                } else {
                    apdu_resp_status_build(&rec, 0);
                    apdu_resp_send_wrap(&rec, SW_OK);                   /* 9000 */
                    r = ST_DONE;
                }
            } else {
                apdu_resp_status_build(&rec, 8);
                apdu_resp_send_wrap(&rec, SW_FW_NOMATCH);               /* 9500 */
                r = ST_DONE;
            }
            break;
        case ST_C_DONE:
            r = apdu_step_copy_template_a(msg, out);
            break;
        default:
            apdu_resp_status_build(&rec, 9);
            apdu_resp_send_wrap(&rec, r);
            r = ST_DONE;
            break;
        }
    }
    return r;
}

uint16_t apdu_session_clear_ctx(uint16_t a, uint16_t b)   /* 2 args (handler ABI); both ignored */
{
    (void)a; (void)b;
    memset(apdu_sess_ctx, 0, 13);
    if (apdu_sess_state == 2)
        apdu_proto_reset(SW_OK);
    return SW_OK;
}

uint16_t apdu_ok_reply_if_sess4(uint16_t arg)
{
    (void)arg;                 /* dummy forces the inline-ix frame */
    if (apdu_sess_state == 4)
        apdu_handler_check(0x9000);
    return 0x9000;
}

uint16_t apdu_session_state_machine(uint8_t op)
{
    void *h = 0;                              /* ix-2: the only early-init local (ROM 5e08 sets h=0) */
    const uint16_t *cell;                     /* ix-4: written only in the alloc'd cases */
    uint16_t r;                               /* ix-6: for op 0 the ROM leaves it unwritten */

    switch (op) {
    case SESS_OP_NONE:
        break;
    case SESS_OP_BEGIN:
        if (apdu_cur_handler_get() == 0) {
            if ((h = periph_reply_alloc(0x0C)) != 0) {              /* periph_reply_alloc via stub 3970; keep h live */
                apdu_sess_state = 0; cell = CELL_PROC_B; r = apdu_session_proc_b(0, h);
            } else {
                apdu_sess_state = 1; r = SS_PENDING;
            }
        } else {
            r = SS_BUSY;
        }
        break;
    case SESS_OP_VERIFY:                      /* laid out before END to match ROM body order */
        if (apdu_cur_handler_get() == 0) {
            if ((h = periph_reply_alloc(0x0C)) != 0) { cell = CELL_PROC_A; r = apdu_session_proc_a(0, h); break; }
        }
        apdu_sess_state = 0;
        r = SS_BUSY;
        break;
    case SESS_OP_END:
        if (apdu_sess_state == 1 || apdu_cur_handler_get() == 0) {   /* De Morgan: clear path fall-through (ROM) */
            r = apdu_session_clear_ctx(0, 0);     /* ROM stores the (discarded) return to r, then overwrites */
            apdu_sess_state = 0;
            r = SS_OK;
        } else {
            apdu_sess_state = 2;
            r = SS_PENDING;                   /* a session is live: finish it asynchronously */
        }
        break;
    case SESS_OP_SLOT9:
        if (apdu_cur_handler_get() == 0) {
            if ((h = periph_reply_alloc(0x0C)) != 0) {              /* ROM: no state=0 here (unlike BEGIN) */
                cell = CELL_SLOT9; r = apdu_ok_reply_if_sess4_far(0, h);
            } else {
                apdu_sess_state = 4; r = SS_PENDING;
            }
        } else if (apdu_cur_handler_get() == CELL_PROC_A) {
            apdu_sess_state = 4;
            r = SS_PENDING;
        } else {
            apdu_sess_state = 0;
            r = SS_BUSY;
        }
        break;
    }

    switch (r) {                              /* ROM: jr-to-dispatch switch on the 16-bit staged status */
    case ST_SEND:                             /* a command frame is staged in h */
        if ((r = apdu_cmd_forward_to_ctx(&h, cell)) == ST_TX_OK) r = SS_PENDING;
        else                                                     r = SS_BUSY;
        break;
    case ST_DONE:
        r = SS_OK;
        break;
    }

    if (r != ST_TX_OK && h != 0)              /* frame not consumed by the bus */
        periph_msg_slot_release(h);                          /* periph_msg_slot_release via stub 3976 */
    return r;
}

uint16_t apdu_session_step_current(void) { return apdu_session_state_machine(apdu_sess_state); } /* 6012 slotd */

uint16_t apdu_session_step_1(uint16_t arg) { (void)arg; return apdu_session_state_machine(SESS_OP_BEGIN); }  /* 601e cmd (dummy arg forces the ix-frame the ROM has) */

uint16_t apdu_sess_start_u32_check(uint32_t want, uint8_t pad, apdu_status_rec_t *rec)
{
    uint16_t r;                              /* single local (ix-2); have/want stay in regs/param */
    (void)pad;
    apdu_u32_lo.l = want;                     /* one 32-bit store -> cc7b/cc7d */
    if ((uint32_t)card_value_decode_times(apdu_sess_ctx) < want) {   /* SC180 rt 32-bit < @0x0fca; have evaluated first */
        apdu_resp_status_build(rec, 9);
        r = SS_BUSY;
    } else if (want == 0) {
        apdu_resp_status_build(rec, 9);
        r = SS_OK;
    } else {
        r = apdu_session_state_machine(SESS_OP_VERIFY);
    }
    return r;
}

uint16_t apdu_session_step_2(void)       { return apdu_session_state_machine(SESS_OP_END); }    /* 60c7 slotb */

uint16_t apdu_session_step_4(void)       { return apdu_session_state_machine(SESS_OP_SLOT9); }  /* 60d0 slot9 */

/* ---- CONST-pool tables owned by this module (resident CONST segment; pool order = link order of the owners) */
#pragma SEG(DATA,CONST)
#pragma SEG(CONST,CONST)
/* ==================================================================================================================
 * @section TAIL 78  2ee7-30c8  tail table(s) of the module holding apdu_session_state_machine / dec125_step_* (window 78); 2.11 owner APDTAB
 * ================================================================================================================== */
/* 2ee7-2eee (8 B) APDU session handler cells proc_b / proc_a / clear_ctx / ok_reply_if_sess4 (78 apdu_session_state_machine compares with 2ee9; far entries = veneers); 2.11 323c */
const far_fn apdu_session_cells[4] = {   /* the users read the entries as words */
    (far_fn)far_apdu_session_proc_b,
    (far_fn)far_apdu_session_proc_a,
    (far_fn)far_apdu_session_clear_ctx,
    (far_fn)far_apdu_ok_reply_if_sess4
};

/* 2eef-30be (464 B) 58 big-endian u64 entries 1, 2, 5, 10 .. 1e19 (78 dec125_step_first / _next; new in 2.12) */
const uint8_t u64_dec125_tbl[58][8] = {
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01 },   /* 2eef */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02 },   /* 2ef7 */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05 },   /* 2eff */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0a },   /* 2f07 */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x14 },   /* 2f0f */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x32 },   /* 2f17 */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x64 },   /* 2f1f */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc8 },   /* 2f27 */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xf4 },   /* 2f2f */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xe8 },   /* 2f37 */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0xd0 },   /* 2f3f */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x13, 0x88 },   /* 2f47 */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x27, 0x10 },   /* 2f4f */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x4e, 0x20 },   /* 2f57 */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc3, 0x50 },   /* 2f5f */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x86, 0xa0 },   /* 2f67 */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x0d, 0x40 },   /* 2f6f */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0xa1, 0x20 },   /* 2f77 */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x0f, 0x42, 0x40 },   /* 2f7f */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x1e, 0x84, 0x80 },   /* 2f87 */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x4c, 0x4b, 0x40 },   /* 2f8f */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x98, 0x96, 0x80 },   /* 2f97 */
    { 0x00, 0x00, 0x00, 0x00, 0x01, 0x31, 0x2d, 0x00 },   /* 2f9f */
    { 0x00, 0x00, 0x00, 0x00, 0x02, 0xfa, 0xf0, 0x80 },   /* 2fa7 */
    { 0x00, 0x00, 0x00, 0x00, 0x05, 0xf5, 0xe1, 0x00 },   /* 2faf */
    { 0x00, 0x00, 0x00, 0x00, 0x0b, 0xeb, 0xc2, 0x00 },   /* 2fb7 */
    { 0x00, 0x00, 0x00, 0x00, 0x1d, 0xcd, 0x65, 0x00 },   /* 2fbf */
    { 0x00, 0x00, 0x00, 0x00, 0x3b, 0x9a, 0xca, 0x00 },   /* 2fc7 */
    { 0x00, 0x00, 0x00, 0x00, 0x77, 0x35, 0x94, 0x00 },   /* 2fcf */
    { 0x00, 0x00, 0x00, 0x01, 0x2a, 0x05, 0xf2, 0x00 },   /* 2fd7 */
    { 0x00, 0x00, 0x00, 0x02, 0x54, 0x0b, 0xe4, 0x00 },   /* 2fdf */
    { 0x00, 0x00, 0x00, 0x04, 0xa8, 0x17, 0xc8, 0x00 },   /* 2fe7 */
    { 0x00, 0x00, 0x00, 0x0b, 0xa4, 0x3b, 0x74, 0x00 },   /* 2fef */
    { 0x00, 0x00, 0x00, 0x17, 0x48, 0x76, 0xe8, 0x00 },   /* 2ff7 */
    { 0x00, 0x00, 0x00, 0x2e, 0x90, 0xed, 0xd0, 0x00 },   /* 2fff */
    { 0x00, 0x00, 0x00, 0x74, 0x6a, 0x52, 0x88, 0x00 },   /* 3007 */
    { 0x00, 0x00, 0x00, 0xe8, 0xd4, 0xa5, 0x10, 0x00 },   /* 300f */
    { 0x00, 0x00, 0x01, 0xd1, 0xa9, 0x4a, 0x20, 0x00 },   /* 3017 */
    { 0x00, 0x00, 0x04, 0x8c, 0x27, 0x39, 0x50, 0x00 },   /* 301f */
    { 0x00, 0x00, 0x09, 0x18, 0x4e, 0x72, 0xa0, 0x00 },   /* 3027 */
    { 0x00, 0x00, 0x12, 0x30, 0x9c, 0xe5, 0x40, 0x00 },   /* 302f */
    { 0x00, 0x00, 0x2d, 0x79, 0x88, 0x3d, 0x20, 0x00 },   /* 3037 */
    { 0x00, 0x00, 0x5a, 0xf3, 0x10, 0x7a, 0x40, 0x00 },   /* 303f */
    { 0x00, 0x00, 0xb5, 0xe6, 0x20, 0xf4, 0x80, 0x00 },   /* 3047 */
    { 0x00, 0x01, 0xc6, 0xbf, 0x52, 0x63, 0x40, 0x00 },   /* 304f */
    { 0x00, 0x03, 0x8d, 0x7e, 0xa4, 0xc6, 0x80, 0x00 },   /* 3057 */
    { 0x00, 0x07, 0x1a, 0xfd, 0x49, 0x8d, 0x00, 0x00 },   /* 305f */
    { 0x00, 0x11, 0xc3, 0x79, 0x37, 0xe0, 0x80, 0x00 },   /* 3067 */
    { 0x00, 0x23, 0x86, 0xf2, 0x6f, 0xc1, 0x00, 0x00 },   /* 306f */
    { 0x00, 0x47, 0x0d, 0xe4, 0xdf, 0x82, 0x00, 0x00 },   /* 3077 */
    { 0x00, 0xb1, 0xa2, 0xbc, 0x2e, 0xc5, 0x00, 0x00 },   /* 307f */
    { 0x01, 0x63, 0x45, 0x78, 0x5d, 0x8a, 0x00, 0x00 },   /* 3087 */
    { 0x02, 0xc6, 0x8a, 0xf0, 0xbb, 0x14, 0x00, 0x00 },   /* 308f */
    { 0x06, 0xf0, 0x5b, 0x59, 0xd3, 0xb2, 0x00, 0x00 },   /* 3097 */
    { 0x0d, 0xe0, 0xb6, 0xb3, 0xa7, 0x64, 0x00, 0x00 },   /* 309f */
    { 0x1b, 0xc1, 0x6d, 0x67, 0x4e, 0xc8, 0x00, 0x00 },   /* 30a7 */
    { 0x45, 0x63, 0x91, 0x82, 0x44, 0xf4, 0x00, 0x00 },   /* 30af */
    { 0x8a, 0xc7, 0x23, 0x04, 0x89, 0xe8, 0x00, 0x00 }    /* 30b7 */
};

/* 30bf-30c8 (10 B) 10 bytes 00 0b 00 05 00 00 d0 00 00 00 (unreferenced; the same bytes end the 2.11 pool at 3244); 2.11 3244 */
const uint8_t pool_30bf[10] = {
    0x00, 0x0b, 0x00, 0x05, 0x00, 0x00, 0xd0, 0x00, 0x00, 0x00    /* 30bf .......... */
};
#pragma SEG(DATA,DATA)
