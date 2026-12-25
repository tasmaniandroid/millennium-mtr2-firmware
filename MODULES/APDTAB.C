/* APDTAB.C -- APDU protocol table, open dispatch, table walk/advance, begin by class.
 * Window 78, logical 5000-5817; 20 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_apdu_resp_send_wrap
	.public	_apdu_route_sel_token_by_sw
	.public	_apdu_handler_check
	.public	_apdu_proto_reset
	.public	_apdu_cmd_forward_to_ctx
	.public	_apdu_cur_handler_get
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





/* ---- functions this module calls ---- */
uint16_t apdu_session_ctl_dispatch(uint8_t ctl);
uint16_t apdu_session_step_1(uint16_t arg);
uint16_t apdu_sess_start_u32_check(uint32_t want, uint8_t pad, apdu_status_rec_t *rec);
uint16_t apdu_op_return_sw_ok_stub(uint16_t arg);
uint16_t apdu_session_step_4(void);
uint16_t apdu_session_step_2(void);
uint16_t apdu_session_step_current(void);
uint16_t apdu_session_proc_b(apdu_frame_t *msg, uint8_t *out);
uint16_t apdu_session_proc_a(apdu_frame_t *msg, uint8_t *out);
uint16_t apdu_session_clear_ctx(uint16_t a, uint16_t b);
uint16_t apdu_ok_reply_if_sess4(uint16_t arg);

extern void event_log_post_alt2(uint8_t subsys, uint8_t code, uint8_t a, void *b);
extern void event_log_post_alt();
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint16_t swap_byte_pair(uint16_t v);

/* ---- functions defined in this module ---- */
uint16_t apdu_proto_open_dispatch(uint8_t arg);
uint16_t apdu_table_walk_call_handlers(uint8_t from_begin);
void apdu_table_advance_and_walk(uint8_t unused);
uint16_t apdu_cmd_begin_by_class(uint8_t cls, const uint8_t *buf, uint8_t len, void *ctx);
uint16_t apdu_table_dispatch_cmd_hdlrs(uint8_t from_begin, uint16_t arg);
uint16_t apdu_resp_send_wrap(void *buf, uint16_t status);
void apdu_resp_continue_or_finish(void *buf, uint16_t status);
void apdu_table_find_next_cls(void);
uint16_t apdu_proto_drive_slot5(uint32_t p1, uint8_t p2, uint16_t p3);
void apdu_route_sel_token_by_sw(uint16_t arg1, uint16_t arg2);
uint16_t apdu_proto_drive_slot7(uint16_t arg1);
void apdu_route_select_by_sw(uint16_t arg1, uint16_t arg2);
uint16_t apdu_proto_drive_slot9(void);
void apdu_handler_check(uint16_t arg);
uint16_t apdu_proto_drive_slotb(void);
void apdu_proto_reset(uint16_t unused);
void apdu_slotd_handler_call(void);
uint16_t apdu_cmd_forward_to_ctx(void **msgp, const uint16_t *cell);
uint16_t apdu_cmd_dispatch_by_type(apdu_frame_t *msg, void *arg);
const uint16_t *apdu_cur_handler_get(void);

/* apdu_proto_table @ 78:5000-500f: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const apdu_proto_entry_t apdu_proto_table[1] = {
    { 2, (apdu_fn)apdu_session_ctl_dispatch, (apdu_fn)apdu_session_step_1, (apdu_fn)apdu_sess_start_u32_check, (apdu_fn)apdu_op_return_sw_ok_stub,
         (apdu_fn)apdu_session_step_4, (apdu_fn)apdu_session_step_2, (apdu_fn)apdu_session_step_current }
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* apdu_tpl @ 78:500f-5016: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t apdu_tpl[7] = { 0xff, 0x0c, 0x01, 0x02, 0x00, 0x00, 0x6d };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

#include "APDTAB.H"
#include "CMDTAB.H"
/* prototypes from APDSESS.H, APDTPL.H, PERMSG.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern uint16_t periph_msg_transmit(void **msgp);
uint16_t apdu_proto_open_dispatch(uint8_t arg)
{
    uint16_t r;
    apdu_cmd_buf.apdu_cur_ctx   = 0;                       /* cc77 = 0 */
    apdu_cmd_buf.apdu_open_arg  = arg;                     /* cc76 */
    apdu_cmd_buf.apdu_cur_entry = &apdu_proto_table[0];    /* cc79 */
    if (apdu_cmd_buf.apdu_cur_entry == 0) {
        do {
            apdu_cmd_buf.apdu_cur_entry = (const apdu_proto_entry_t *)((const uint8_t *)apdu_cmd_buf.apdu_cur_entry + APDU_ENTRY_STRIDE);
        } while (apdu_cmd_buf.apdu_cur_entry <= APDU_TABLE_LAST && apdu_cmd_buf.apdu_cur_entry->open == 0);
    }
    r = apdu_table_walk_call_handlers(1);
    return r;
}

uint16_t apdu_table_walk_call_handlers(uint8_t from_begin)
{
    uint16_t rv;
    uint8_t done;
    uint16_t r = 0xA100u;

    if (apdu_cmd_buf.apdu_cur_entry <= APDU_TABLE_LAST) {
        do {
            done = 0;
            rv = apdu_cmd_buf.apdu_cur_entry->open(apdu_cmd_buf.apdu_open_arg);
            if (rv != HR_PENDING) {
                do {
                    apdu_cmd_buf.apdu_cur_entry = (const apdu_proto_entry_t *)((const uint8_t *)apdu_cmd_buf.apdu_cur_entry + APDU_ENTRY_STRIDE);
                } while (apdu_cmd_buf.apdu_cur_entry <= APDU_TABLE_LAST && apdu_cmd_buf.apdu_cur_entry->open == 0);
                if (apdu_cmd_buf.apdu_cur_entry <= APDU_TABLE_LAST)
                    done = 1;
            }
        } while (done);
    }
    if (!(apdu_cmd_buf.apdu_cur_entry <= APDU_TABLE_LAST)) {
        apdu_cmd_buf.apdu_cur_entry = 0;
        if (from_begin)
            r = DR_NO_HANDLER;
        else
            cmd_walk_by_param(DR_NO_HANDLER);
    }
    return r;
}

void apdu_table_advance_and_walk(uint8_t unused)
{
    for (;;) {
        apdu_cmd_buf.apdu_cur_entry = (const apdu_proto_entry_t *)((const uint8_t *)apdu_cmd_buf.apdu_cur_entry + APDU_ENTRY_STRIDE);
        if (apdu_cmd_buf.apdu_cur_entry <= APDU_TABLE_LAST) {
            if (apdu_cmd_buf.apdu_cur_entry->open != 0) break;
        } else break;
    }
    apdu_table_walk_call_handlers(0);
}

uint16_t apdu_cmd_begin_by_class(uint8_t cls, const uint8_t *buf, uint8_t len, void *ctx)
{
    uint16_t ret;
    apdu_cmd_buf.apdu_class   = cls;                       /* cc75 */
    apdu_cmd_len = len;                       /* cc54 */
    memcpy((uint8_t *)&apdu_cmd_buf, buf, (uint16_t)len);          /* cc55 <- command */
    apdu_cmd_buf.apdu_cur_entry = &apdu_proto_table[0];
    if (apdu_cmd_buf.apdu_cur_entry->cmd == 0 || apdu_cmd_buf.apdu_cur_entry->proto_class != apdu_cmd_buf.apdu_class)
        apdu_table_find_next_cls();
    ret = apdu_table_dispatch_cmd_hdlrs(1, (uint16_t)(uintptr_t)ctx);
    return ret;
}

uint16_t apdu_table_dispatch_cmd_hdlrs(uint8_t from_begin, uint16_t arg)
{
    uint16_t rv;
    uint16_t st = 0xA002u;
    uint8_t again;

    if (apdu_cmd_buf.apdu_cur_entry <= APDU_TABLE_LAST) {
        do {
            again = 0;
            rv = apdu_cmd_buf.apdu_cur_entry->cmd((uint8_t *)&apdu_cmd_buf, apdu_cmd_len, arg);
            switch (rv) {
            case 0x90FF:
                st = 0xA100u;
                break;
            case 0x9000:
                st = 0xA001u;
                if (from_begin == 0)
                    cmd_finish_by_sel(arg, 0xA001u);
                break;
            default:
                apdu_table_find_next_cls();
                if (apdu_cmd_buf.apdu_cur_entry <= APDU_TABLE_LAST)
                    again = 1;
                break;
            }
        } while (again);
    }
    if (apdu_cmd_buf.apdu_cur_entry > APDU_TABLE_LAST) {
        apdu_cmd_buf.apdu_cur_entry = 0;
        if (from_begin == 0)
            cmd_finish_by_sel(arg, 0xA002u);
    }
    if (apdu_cmd_buf.apdu_cur_entry != 0 && st == 0xA100u)
        apdu_cont = (apdu_fn)apdu_cmd_begin_by_class;
    else
        apdu_cont = 0;
    return st;
}

uint16_t apdu_resp_send_wrap(void *buf, uint16_t status)     /* 52d4: thin wrapper, returns status */
{
    /* no explicit return: the arg-cleanup pops leave status in HL, which the ROM returns directly
     * (an explicit `return status` would reload it from the frame = +6B). */
    apdu_resp_continue_or_finish(buf, status);
}

void apdu_resp_continue_or_finish(void *buf, uint16_t status)
{
    /* void + direct pointer compare (no `r = diff; if(r==0)` spill, which compiled +41B oversized):
     * the ROM uses sbc hl,de flags directly. const (apdu_cmd_begin_by_class) on the LHS = hl. */
    if (apdu_cont == (apdu_fn)apdu_cmd_begin_by_class) {   /* const on RHS -> SC180 loads it into HL (ROM order) + uses sbc Z flag directly */
        if (status == SW_OK) {
            cmd_finish_by_sel(buf, DR_DONE);
        } else {
            apdu_table_find_next_cls();
            apdu_table_dispatch_cmd_hdlrs(0, (uint16_t)(uintptr_t)buf);
        }
    }
}

void apdu_table_find_next_cls(void)
{
    for (;;) {
        apdu_cmd_buf.apdu_cur_entry = (const apdu_proto_entry_t *)((const uint8_t *)apdu_cmd_buf.apdu_cur_entry + APDU_ENTRY_STRIDE);
        if (apdu_cmd_buf.apdu_cur_entry <= APDU_TABLE_LAST && apdu_cmd_buf.apdu_cur_entry->cmd == 0) continue;  /* word at +3 */
        if (apdu_cmd_buf.apdu_cur_entry <= APDU_TABLE_LAST) {              /* in table (re-tested in the asm) */
            if (apdu_cmd_buf.apdu_cur_entry->proto_class == apdu_cmd_buf.apdu_class) return;
        } else {
            return;                                           /* off the end */
        }
    }
}

uint16_t apdu_proto_drive_slot5(uint32_t p1, uint8_t p2, uint16_t p3)
{
    uint16_t r;
    uint16_t ret = 0xa002;
    if (apdu_cmd_buf.apdu_cur_entry == 0 || apdu_cmd_buf.apdu_cur_entry->slot5 == 0) {
        event_log_post_alt(0x12, 2, 0, 0);
    } else {
        r = apdu_cmd_buf.apdu_cur_entry->slot5(p1, p2, p3);
        switch (r) {
        case 0x90ff: ret = 0xa100; apdu_cont = (apdu_fn)apdu_proto_drive_slot5; break;
        case 0x9000: ret = 0xa001; break;
        default: break;
        }
    }
    return ret;
}

void apdu_route_sel_token_by_sw(uint16_t arg1, uint16_t arg2)
{
    uint16_t token;
    if (0x5379 == *(uint16_t *)0xcc52) {
        switch (arg2) {
        case 0x9000: token = 0xa001; break;
        default:     token = 0xa002; break;
        }
        cmd_entry_forward_56f7(arg1, token);
    }
}

uint16_t apdu_proto_drive_slot7(uint16_t arg1)
{
    uint16_t r;
    uint16_t ret = 0xa002;
    if (apdu_cmd_buf.apdu_cur_entry == 0 || apdu_cmd_buf.apdu_cur_entry->slot7 == 0) {
        event_log_post_alt(0x12, 3, 0, 0);
    } else {
        r = apdu_cmd_buf.apdu_cur_entry->slot7(arg1);
        switch (r) {
        case 0x90ff: ret = 0xa100; apdu_cont = (apdu_fn)apdu_proto_drive_slot7; break;
        case 0x9000: ret = 0xa001; break;
        default: break;
        }
    }
    return ret;
}

void apdu_route_select_by_sw(uint16_t arg1, uint16_t arg2)
{
    uint16_t token;
    if (0x5481 == *(uint16_t *)0xcc52) {
        switch (arg2) {
        case 0x9000: token = 0xa001; break;
        default:     token = 0xa002; break;
        }
        cmd_status_9fff_lrec_load(arg1, token);
    }
}

uint16_t apdu_proto_drive_slot9(void)
{
    uint16_t r;                 /* declared first -> ix-2 (matches ROM slot order) */
    uint16_t ret = 0xa000;      /* -> ix-4 */
    if (apdu_cmd_buf.apdu_cur_entry == 0 || apdu_cmd_buf.apdu_cur_entry->slot9 == 0) {
        event_log_post_alt(0x12, 4, 0, 0);
    } else {
        r = apdu_cmd_buf.apdu_cur_entry->slot9();
        if (r == 0x90ff) {
            ret = 0xa100;
            apdu_cont = (apdu_fn)apdu_proto_drive_slot9;
        }
    }
    return ret;
}

void apdu_handler_check(uint16_t arg)
{
    (void)arg;                 /* dummy forces the inline-ix frame SC180 omits for argless/localless fns */
    if (0x5571 == *(uint16_t *)0xcc52)   /* const-first -> ld hl,0x5571; ld de,(mem) matching ROM */
        cmd_clear_state_bit2();
}

uint16_t apdu_proto_drive_slotb(void)
{
    uint16_t r;
    uint16_t ret = 0xa000;
    if (apdu_cmd_buf.apdu_cur_entry == 0 || apdu_cmd_buf.apdu_cur_entry->slotb == 0) {
        event_log_post_alt(0x12, 5, 0, 0);
    } else {
        r = apdu_cmd_buf.apdu_cur_entry->slotb();
        if (r == 0x90ff) {
            ret = 0xa100;
            apdu_cont = (apdu_fn)apdu_proto_drive_slotb;
        }
    }
    apdu_cmd_buf.apdu_cur_entry = 0;
    return ret;
}

void apdu_proto_reset(uint16_t unused)
{
    apdu_cont = 0;
    cmd_cursor_reset_and_update();            /* far_b75_62e0 */
}

void apdu_slotd_handler_call(void)
{
    if (apdu_cmd_buf.apdu_cur_entry != 0 && apdu_cmd_buf.apdu_cur_entry != 0)
        apdu_cmd_buf.apdu_cur_entry->slotd();
}

uint16_t apdu_cmd_forward_to_ctx(void **msgp, const uint16_t *cell)
{
    uint16_t r = ST_BAD_ARG;
    if (cell == 0)
        event_log_post_alt2(0x12, 8, 0, 0);
    else
        r = periph_msg_transmit(msgp);        /* via stub 0x397c -> 3c:7723 */
    if (r == ST_TX_OK)
        apdu_cmd_buf.apdu_cur_ctx = cell;
    return r;
}

uint16_t apdu_cmd_dispatch_by_type(apdu_frame_t *msg, void *arg)
{
    uint16_t r = ST_BAD_ARG;                  /* ix-2; ROM seeds r up front, single trailing return */
    if (msg->kind == 0 || msg->kind == 2) {
        event_log_post_alt(0x12, 6, 0x13, msg);
        *(tpl7_t *)arg = *(const tpl7_t *)apdu_tpl;        /* 7-byte ldir of apdu_tpl@500f */
        *(uint16_t *)((uint8_t *)arg + 5)
            = swap_byte_pair(*(uint16_t *)((uint8_t *)arg + 5));   /* 00 6D -> 6D 00 */
        ((apdu_frame_t *)arg)->type = *((const uint8_t *)msg + 1);  /* reply[0] echoes request byte1 */
        r = ST_SEND;
    } else if (msg->kind == 3 || apdu_cmd_buf.apdu_cur_ctx == 0) {
        event_log_post_alt(0x12, 7, 0, 0);              /* r stays ST_BAD_ARG */
    } else {
        r = (uint16_t)(*(apdu_fn *)apdu_cmd_buf.apdu_cur_ctx)(msg, arg);    /* 012bd DE-dispatch through the cell */
        if (r != ST_SEND)
            apdu_cmd_buf.apdu_cur_ctx = 0;                 /* session over (or failed) */
    }
    return r;
}

const uint16_t *apdu_cur_handler_get(void) { return apdu_cmd_buf.apdu_cur_ctx; }

/* ---- CONST-pool tables owned by this module (CONSTPL plan B, step4_link.md): segment CONST, pool order =
 * link order of the owners' CONST contributions */
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)
#ifndef W16
#define W16(v) ((v) & 0xff), (((v) >> 8) & 0xff)
#endif
#ifndef W32
#define W32(v) ((v) & 0xff), (((v) >> 8) & 0xff), (((v) >> 16) & 0xff), (((v) >> 24) & 0xff)
#endif
/* 323c-324d (18 B) u16[9] = far thunks 3304 32fe 32f8 32f2 then 0b00 0500 0000 00d0 0000 */
/* apdu_sm_tab_323c: 4 veneer words made symbolic (packed struct, byte-exact layout) */
struct cp_apdu_sm_tab_323c {
    void (*p0)();
    void (*p1)();
    void (*p2)();
    void (*p3)();
    unsigned char b4[10];
};
#pragma SEG(DATA,CONST)
const struct cp_apdu_sm_tab_323c apdu_sm_tab_323c = {
    (void (*)())apdu_session_proc_b,
    (void (*)())apdu_session_proc_a,
    (void (*)())apdu_session_clear_ctx,
    (void (*)())apdu_ok_reply_if_sess4,
    {0x00, 0x0b, 0x00, 0x05, 0x00, 0x00, 0xd0, 0x00, 0x00, 0x00}
};
#pragma SEG(DATA,DATA)

