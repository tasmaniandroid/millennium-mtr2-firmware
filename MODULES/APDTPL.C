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

#ifdef MODS_SLE4442
/* SLE4442 mod: the value and debit calls below go through SLEHOOK.C, which answers for an SLE4442 and falls
   through to the CRDBCD.C originals otherwise; the declarations below then take the hook names */
#include "SLEHOOK.H"
#define card_value_decode_times    sle_card_value
#define card_sec_verify_cmp_large  sle_card_debit
#endif
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDU_FRA.H"
#include "APDUFN.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "PERIPH.H"
/* prototypes from APDTAB.H, APDTPL.H, CRDBCD.H, PERMSG.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern uint16_t apdu_cmd_forward_to_ctx(void **msgp, const uint16_t *cell);
extern const uint16_t *apdu_cur_handler_get(void);
extern void apdu_handler_check(uint16_t arg);
extern void apdu_proto_reset(uint16_t unused);
extern void card_record_build_bcd_9x(const uint8_t *ctx, uint8_t *out);
extern uint8_t card_sec_bm_even_inv_out(uint8_t *out);
extern void card_sec_verify_cmp_large(const uint8_t *ctx, long units);
extern uint16_t card_security_next_set_idx(void);
extern int32_t card_value_decode_times(const uint8_t *ctx);
extern void periph_msg_slot_release(void *msg);
extern uint16_t periph_msg_transmit(void **msgp);
extern void *periph_reply_alloc(uint8_t endpoint);

/* ---- functions this module calls ---- */
extern uint16_t apdu_ok_reply_if_sess4_far(apdu_frame_t *msg, uint8_t *out);
extern void apdu_resp_send_wrap(void *buf, uint16_t status);
extern void apdu_route_sel_token_by_sw(void *buf, uint16_t status);
extern char card_rec_build_match_type(const uint8_t *ctx);
extern char card_sec_bitmap_apply_cmp(const uint8_t *data13);
extern char card_sec_bitmap_build(const uint8_t *ctx);
extern char card_sec_bm_odd_inv_out(uint8_t *out5);
extern uint16_t far_apdu_ok_reply_if_sess4(uint16_t arg);
extern uint16_t far_apdu_session_clear_ctx(uint16_t a, uint16_t b);
extern uint16_t far_apdu_session_proc_a(apdu_frame_t *msg, uint8_t *out);
extern uint16_t far_apdu_session_proc_b(apdu_frame_t *msg, uint8_t *out);
extern uint16_t swap_byte_pair(uint16_t v);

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

/* apdu_tpl_a @ 78:5818-5822: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t apdu_tpl_a[10]  = { 0x08, 0x0c, 0x00, 0x05, 0x00, 0x80, 0xd4, 0x00, 0x00, 0x0d };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* apdu_tpl_d7 @ 78:5822-582d: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t apdu_tpl_d7[11] = { 0x08, 0x0c, 0x00, 0x06, 0x00, 0x80, 0xd7, 0x00, 0x00, 0x01, 0x01 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* apdu_tpl_b @ 78:582d-583d: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t apdu_tpl_b[16]  = { 0x08, 0x0c, 0x00, 0x0b, 0x00, 0x80, 0xd5, 0x00, 0x08, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* apdu_tpl_c @ 78:583d-584d: typed data at its ROM position (bank CODE) */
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
    (void)reply;
    if (apdu_step == 0) {
        *(tpl16_t *)out = *(const tpl16_t *)apdu_tpl_b;
        if (card_sec_bm_even_inv_out(out + 10)) {   /* 0x3400 -> 6f:61d0 */
            apdu_step = apdu_step_copy_template_b;
            return ST_SEND;
        }
    }
    apdu_step = 0;
    return ST_B_DONE;
}

uint16_t apdu_step_copy_template_c(const apdu_frame_t *reply, uint8_t *out)
{
    (void)reply;
    if (apdu_step == 0) {
        *(tpl16_t *)out = *(const tpl16_t *)apdu_tpl_c;               /* 16-byte ldir, as in template_b */
        if (card_sec_bm_odd_inv_out(out + 10)) {
            apdu_step = apdu_step_copy_template_c;
            return ST_SEND;
        }
    }
    apdu_step = 0;
    return ST_C_DONE;
}

uint16_t apdu_step_far6f_template(const apdu_frame_t *reply, uint8_t *out)
{
    uint16_t idx;
    if (apdu_step == 0)
        apdu_step = apdu_step_far6f_template;
    if ((idx = card_security_next_set_idx()) != 0) {      /* far_b6f_627c */
        *(tpl11_t *)out = *(const tpl11_t *)apdu_tpl_d7;
        ((uint16_t *)(out + 5))[1] = swap_byte_pair(idx);   /* swap_byte_pair, 1-arg value form */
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
            if (card_sec_bitmap_apply_cmp((const uint8_t *)msg + 5))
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
 * @section TAIL 78  323c-324d  tail table(s) of the module holding apdu_session_state_machine (window 78); 2.12 owner 78
 * ================================================================================================================== */
/* 323c-3243 (8 B) APDU session handler cells proc_b / proc_a / clear_ctx / ok_reply_if_sess4 (78 apdu_session_state_machine compares with 323e; far entries = veneers); 2.12 2ee7 */
const far_fn apdu_session_cells[4] = {   /* the users read the entries as words */
    (far_fn)far_apdu_session_proc_b,
    (far_fn)far_apdu_session_proc_a,
    (far_fn)far_apdu_session_clear_ctx,
    (far_fn)far_apdu_ok_reply_if_sess4
};

/* 3244-324d (10 B) 10 bytes 00 0b 00 05 00 00 d0 00 00 00 (unreferenced; last bytes of the pool, the same bytes end the 2.12 pool at 30bf); 2.12 30bf */
const uint8_t pool_3244[10] = {
    0x00, 0x0b, 0x00, 0x05, 0x00, 0x00, 0xd0, 0x00, 0x00, 0x00    /* 3244 .......... */
};
#pragma SEG(DATA,DATA)
