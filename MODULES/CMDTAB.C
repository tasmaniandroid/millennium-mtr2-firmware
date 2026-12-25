/* CMDTAB.C -- Command table reset/walk/dispatch, modem reg init all, line cfg.
 * Window 75, logical 59EE-6DF2; 43 C function(s).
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
#include "UI.H"
#include "CALL.H"
#include "CDR.H"




#include "CPUZ180.H"
#include "BMPBUS.H"
#include "APDTAB.H"
#include "CMDTAB.H"
#include "CRDATR.H"
#include "SVMUI.H"
#include "TRCRING.H"
/* prototypes from KIPC.H, LRCSTATE.H, RTCCAL.H, TMRSLOT.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void cardslot_ack_or_clear(void *entry);
extern void lrec_load_current(void *src16);
extern void lrec_state_reset(uint8_t unused);






#define CUR_W(off) (*(uint16_t *)((uint8_t *)cmd_cursor + (off)))

#define ENT_W(idx, off) (*(uint16_t *)((uint8_t *)&cmd_table[idx] + (off)))




/* ---- functions this module calls ---- */

extern void cardslot_copy_result_on_ok(void *buf, uint16_t result);
extern void event_log_post_alt2(uint8_t subsys, uint8_t code, uint8_t a, void *b);
extern void event_log_post_alt(uint16_t a, uint16_t b, uint16_t c, uint16_t d);
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void * memset();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void rtc_field_to_epoch_5(uint8_t *sel, uint32_t *out);
extern void task_signal();
extern void task_signal_grp();
extern uint8_t timer_slot_start(uint8_t h, uint16_t task, uint16_t id, const uint16_t p, uint16_t t, uint32_t *a);

/* ---- functions defined in this module ---- */
void cmd_table_reset(void);
void modreg_init_all(uint8_t mode);
void cmd_table_walk_dispatch(void);
void cmd_walk_by_param(uint16_t param);
void cmd_table_step_by_mode(uint8_t mode);
void modreg_state_reset(uint8_t mode);
void cmd_cursor_state_update(void);
void card_slot_report(uint8_t kind, void *data, uint8_t arg);
void cmd_queue_start_first_active(void);
void cmd_queue_dispatch_entry(void);
void cmd_finish_by_sel(void *arg1, uint16_t sel);
void cmd_queue_finish_entry(void *entry);
uint16_t cmd_entry_call_handler_4(uint32_t a, uint8_t b, void *c);
void cmd_entry_forward_56f7(void *a, uint16_t b);
void cmd_entry_call_handler_8(void);
void cmd_clear_state_bit2(void);
void cardslot_idle_event_check(void);
void cmd_cursor_reset_and_update(void);
uint8_t line_cfg_b1_get(uint8_t idx);
uint8_t line_cfg_b2_get(uint8_t idx);
uint8_t line_cfg_b3_get(uint8_t idx);
void cmd_table_scan_from_start(void);
void cmd_table_scan_handler_c(void);
void cmd_table_next_after_c(uint16_t code);
void cmd_cursor_rescan_hdlr_0e(void);
void cmd_table_scan_handler_e(void);
void cmd_table_next_after_e(uint16_t code);
void cmd_slot_invoke_by_idx_a(uint8_t idx, uint8_t arg);
void cmd_slot_invoke_b_copy(uint8_t idx, void *src);
void cmd_slot_result_check_b(uint16_t code);
void cmd_slot_invoke_c_copy(uint8_t idx, void *src);
void cmd_slot_result_check_c(uint16_t code);
void cmd_slot_invoke_d_copy(uint8_t idx, void *src);
void cmd_slot_result_check_d(uint16_t code);
void cmd_slot_b_result_task_signal(uint16_t code);
void cmd_slot_c_result_task_signal(uint16_t code);
void cmd_slot_d_result_task_signal(uint16_t code);
uint8_t modreg_cursor_offset_start(void);
void cmd_status_9fff_lrec_load(void *buf, uint16_t status);
void cmd_cursor_update_wrapper_arg(uint16_t unused);
void cmd_cursor_update_wrapper(void);
void cmd_state_update_cursor(void);
void cmd_bus_lock_dispatch_hdlr(uint8_t code, void *msg);

/* line_cfg @ 75:59ee-59f6: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
struct lcfg line_cfg[2] = { { 0x00, 0x00, 0x20, 0xff }, { 0x01, 0x00, 0x60, 0x0a } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* cmd_table @ 75:59f6-5a2a: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
cmd_entry_t cmd_table[2] = {
    { 0 },
    { (apdu_fn)apdu_proto_open_dispatch, (apdu_fn)apdu_cmd_begin_by_class, (apdu_fn)apdu_proto_drive_slot5,
      (apdu_fn)apdu_proto_drive_slot7, (apdu_fn)apdu_proto_drive_slot9, (apdu_fn)apdu_proto_drive_slotb,
      { 0 }, 0 }
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void cmd_table_reset(void)
{
    lrec_state_reset(0);
    modreg_state_reset(0);
    cmd_cursor = &cmd_table[0];
}

/* modreg_init_all: a modreg routine between cmd routines -- the ROM places it here (link order kept) */

void modreg_init_all(uint8_t mode)
{
    cmd_init_mode = mode;
    bitmap_cc4c_clear_checked(cmd_init_mode);
    lrec_state_reset(cmd_init_mode);
    modreg_state_reset(cmd_init_mode);
    periph_stack_reinit(cmd_init_mode);
    cmd_cursor = &cmd_table[1];
    if (cmd_cursor->h_walk == 0) {
        do {
            cmd_cursor = (cmd_entry_t *)((uint8_t *)cmd_cursor + CMD_ENTRY_SIZE);
        } while ((uint8_t *)cmd_cursor <= (uint8_t *)&cmd_table[1] && cmd_cursor->h_walk == 0);
    }
    cmd_table_walk_dispatch();
}

void cmd_table_walk_dispatch(void)
{
    uint8_t flag;
    uint16_t r;
    if ((uint8_t *)cmd_cursor <= (uint8_t *)&cmd_table[1]) {
        do {
            flag = 0;
            r = ((uint16_t (*)(uint8_t))cmd_cursor->h_walk)(cmd_init_mode);
            switch (r) {
            case DR_PENDING:
                cmd_busy_flags |= 1;
                break;
            default:
                event_log_post_alt2(0x0e, 1, 0, 0);
            case 0xA003: case 0xA004: case 0xA005: case 0xA006: case 0xA007:
            case 0xA008: case 0xA009: case 0xA00A:
                do {
                    cmd_cursor = (cmd_entry_t *)((uint8_t *)cmd_cursor + CMD_ENTRY_SIZE);
                } while ((uint8_t *)cmd_cursor <= (uint8_t *)&cmd_table[1] && cmd_cursor->h_walk == 0);
                if ((uint8_t *)cmd_cursor <= (uint8_t *)&cmd_table[1])
                    flag = 1;
                break;
            }
        } while (flag);
    }
    if ((uint8_t *)cmd_cursor > (uint8_t *)&cmd_table[1]) {
        cmd_busy_flags &= 0xFE;
        cmd_cursor = &cmd_table[0];
        all_clear_event_post();
        if (cmd_cursor_state_flags & 8)
            cmd_cursor_state_update();
    }
}

void cmd_walk_by_param(uint16_t param)
{
    switch (param) {
    case 0xa003: case 0xa004: case 0xa005: case 0xa006:
    case 0xa007: case 0xa008: case 0xa009: case 0xa00a:
        goto walk;
    case DR_PENDING:
    default:
        event_log_post_alt(0x0e, 1, 0, 0);
    walk:
        do {
            *(volatile uint8_t **)&cmd_cursor += 0x1a;
        } while (*(volatile uint8_t **)&cmd_cursor <= (uint8_t *)0x5a10
                 && *(volatile uint16_t *)*(volatile uint8_t **)&cmd_cursor == 0);
        cmd_table_walk_dispatch();
        break;
    }
}

void cmd_table_step_by_mode(uint8_t mode)
{
    uint8_t buf16[16];
    uint16_t r;
    uint8_t tmr6[4];

    switch (mode) {
    case 0:
        modreg_init_all(2);                              /* arg is the mode byte */
        break;
    case 1:
        if (cmd_cursor->h_mode1 != 0) {
            memset(buf16, 0, 16);
            r = ((uint16_t (*)(void *))cmd_cursor->h_mode1)(buf16);
            if (r == DR_DONE)   /* result + 0x5fff == 0, i.e. DR_DONE */
                lrec_load_current(buf16);                              /* accepted: latch the 16-byte result as current lrec */
        }
        break;
    case 2:
        rtc_field_to_epoch_5(0xb639u, tmr6);                           /* build a timer record (arg 0xb639 is a ROM const) */
        timer_slot_start(0x30, 0x80, 8, tmr6, 0, 0);         /* arm a task-0x30 timer, id 0x80, flags 8 [inferred roles] */
        break;
    default:
        event_log_post_alt2(0x0e, 2, 0, 0);                   /* bad mode */
        break;
    }
}

/* modreg_state_reset: a modreg routine between cmd routines -- the ROM places it here (link order kept) */

void modreg_state_reset(uint8_t mode)
{
    switch (mode) {
    default: event_log_post_alt2(0x0e, 3, 0, 0);
    case 0: case 1: case 2:
        cmd_busy_flags = 0;
        cmd_cursor_state_flags = 0;
        cardslot_block_flag = 0;
        break;
    }
}

void cmd_cursor_state_update(void)
{
    if (modreg_cursor_offset_start()) {
        cmd_cursor_state_flags &= 0xf7;
        cmd_busy_flags |= 8;
        card_task_signal_0x23();
    } else {
        cmd_cursor_state_flags |= 8;
    }
}

/* card_slot_report: a card routine between cmd routines -- the ROM places it here (link order kept) */

void card_slot_report(uint8_t kind, void *data, uint8_t arg)   /* ROM arg order: ix+4 kind, ix+6 data, ix+8 arg */
{
    uint8_t zero16[16];
    if (kind == 0) {
        cmd_busy_flags &= 0xF7;
        memset(zero16, 0, 16);
        zero16[0] = 0;                                   /* ROM re-clears byte 0 after the memset */
        cmd_queue_finish_entry(zero16);                  /* complete with an all-zero entry */
    } else {
        cmd_req_code = kind;
        memcpy(cmd_req_payload_buf, data, arg);            /* payload copy, src=data (ix+6), length=arg (ix+8) */
        cmd_req_len = arg;
        cmd_queue_start_first_active();
    }
}

void cmd_queue_start_first_active(void)
{
    uint8_t lk;
    uint8_t buf16[16];
    uint16_t r;
    lk = cmd_bus_lock_acquire(1);
    if (lk == 0) {
        cmd_cursor = &cmd_table[1];
        if (CUR_W(2) == 0) {
            do {
                cmd_cursor = (cmd_entry_t *)((uint8_t *)cmd_cursor + CMD_ENTRY_SIZE);
            } while ((uint8_t *)cmd_cursor <= (uint8_t *)&cmd_table[1] && CUR_W(2) == 0);
        }
        cmd_queue_dispatch_entry();
    } else if (lk <= 1 && ENT_W(lk, 2) != 0) {
        cmd_cursor = &cmd_table[lk];
        r = ((uint16_t (*)(uint8_t, uint8_t *, uint8_t, void *))cmd_cursor->h_queue)(cmd_req_code, cmd_req_payload_buf, cmd_req_len, buf16);
        switch (r) {
        default:
            event_log_post_alt2(0x0e, 4, 0, 0);
        case DR_DONE:
        case DR_FAILED:
            cmd_busy_flags &= 0xF7;
            cmd_queue_finish_entry(buf16);
            break;
        case DR_PENDING:
            break;
        }
    } else {
        event_log_post_alt2(0x0e, 0x0c, 0, 0);
    }
}

void cmd_queue_dispatch_entry(void)
{
    uint8_t buf16[16];
    uint16_t r;
    uint8_t flag;
    if ((uint8_t *)cmd_cursor <= (uint8_t *)&cmd_table[1]) {
        do {
            flag = 0;
            r = ((uint16_t (*)(uint8_t, uint8_t *, uint8_t, void *))cmd_cursor->h_queue)(cmd_req_code, cmd_req_payload_buf, cmd_req_len, buf16);
            switch (r) {
            case DR_DONE:
                cmd_busy_flags &= 0xF7;
                cmd_queue_finish_entry(buf16);
                break;
            default:
                event_log_post_alt2(0x0e, 4, 0, 0);
            case DR_FAILED:
                do {
                    cmd_cursor = (cmd_entry_t *)((uint8_t *)cmd_cursor + CMD_ENTRY_SIZE);
                } while ((uint8_t *)cmd_cursor <= (uint8_t *)&cmd_table[1] && cmd_cursor->h_queue == 0);
                if ((uint8_t *)cmd_cursor <= (uint8_t *)&cmd_table[1])
                    flag = 1;
                break;
            case DR_PENDING:
                break;
            }
        } while (flag);
    }
    if ((uint8_t *)cmd_cursor > (uint8_t *)&cmd_table[1]) {
        cmd_busy_flags &= 0xF7;
        memset(buf16, 0, 16);
        buf16[0] = 0;
        cmd_queue_finish_entry(buf16);
    }
}

void cmd_finish_by_sel(void *arg1, uint16_t sel)
{
    uint8_t rc;
    switch (sel) {
    case DR_DONE:
        cmd_busy_flags &= 0xf7;
        cmd_queue_finish_entry(arg1);
        break;
    case DR_PENDING:
    default:
        event_log_post_alt(0x0e, 4, 0, 0);
        /* fall through */
    case DR_FAILED:
        rc = cmd_bus_lock_acquire(1);
        if (rc == 0) {
            do {
                *(volatile uint8_t **)&cmd_cursor += 0x1a;
            } while (*(volatile uint8_t **)&cmd_cursor <= (uint8_t *)0x5a10
                     && *(volatile uint16_t *)(*(volatile uint8_t **)&cmd_cursor + 2) == 0);
            cmd_queue_dispatch_entry();
        } else if (rc <= 1) {
            cmd_queue_finish_entry(arg1);
        } else {
            event_log_post_alt(0x0e, 0x0c, 0, 0);
        }
        break;
    }
}

void cmd_queue_finish_entry(void *entry)
{
    uint8_t st = *(uint8_t *)entry;
    if (st > 1 || line_cfg[st].b0 == 0) {
        ((struct ent *)entry)->state = 0;
        cmd_cursor = &cmd_table[0];
    }
    cardslot_ack_or_clear(entry);
}

uint16_t cmd_entry_call_handler_4(uint32_t a, uint8_t b, void *c)
{
    uint16_t r = DR_FAILED;
    if (cmd_cursor->h_call4 == 0)
        event_log_post_alt2(0x0e, 5, 0, 0);
    else if (cmd_busy_flags == 0)
        r = ((uint16_t (*)(uint32_t, uint8_t, void *))cmd_cursor->h_call4)(a, b, c);
    return r;
}

void cmd_entry_forward_56f7(void *a, uint16_t b) { cardslot_copy_result_on_ok(a, b); }

void cmd_entry_call_handler_8(void)
{
    uint16_t r;
    if (cmd_cursor->h_call8 != 0) {
        r = ((uint16_t (*)())cmd_cursor->h_call8)();
        switch (r) {
        case DR_PENDING:
            cmd_busy_flags |= 4;
            break;
        default:
            event_log_post_alt2(0x0e, 6, 0, 0);
        case DR_OK0:
            cmd_busy_flags &= 0xFB;
            break;
        }
    }
}

void cmd_clear_state_bit2(void) { cmd_busy_flags &= 0xFB; }

/* cardslot_idle_event_check: a cardslot routine between cmd routines -- the ROM places it here (link order kept) */

void cardslot_idle_event_check(void)
{
    uint16_t r;
    cmd_busy_flags &= 0x11;
    cmd_cursor_state_flags &= 0xF7;
    if (cmd_busy_flags == 0) {
        if (cmd_cursor->h_cursor != 0) {
            r = ((uint16_t (*)())cmd_cursor->h_cursor)();
            switch (r) {
            case DR_PENDING:
                cmd_busy_flags |= 2;
                break;
            default:
                event_log_post_alt2(0x0e, 7, 0, 0);
            case DR_OK0:
                cmd_busy_flags &= 0xFD;
                break;
            }
        }
    }
    if (cmd_busy_flags == 0)
        cmd_cursor = &cmd_table[0];
}

void cmd_cursor_reset_and_update(void)
{
    cmd_busy_flags &= 0xFD;
    cmd_cursor = &cmd_table[0];
    if (cmd_cursor_state_flags & 8)
        cmd_cursor_state_update();   /* arg already in A from the if-test */
}

uint8_t line_cfg_b1_get(uint8_t idx)
{
    uint8_t r = 0;
    if (idx <= 1) r = line_cfg[idx].b1;
    return r;
}

uint8_t line_cfg_b2_get(uint8_t idx)
{
    uint8_t r = line_cfg[0].b2;
    if (idx <= 1) r = line_cfg[idx].b2;
    return r;
}

uint8_t line_cfg_b3_get(uint8_t idx)
{
    uint8_t r = line_cfg[0].b3;
    if (idx <= 1) r = line_cfg[idx].b3;
    return r;
}

void cmd_table_scan_from_start(void)
{
    if (terminal_status & 0x40)
        return;
    if (modreg_cursor_offset_start() == 0)
        return;
    *(volatile uint8_t **)&cmd_cursor = (uint8_t *)0x5a10;
    if (*(volatile uint16_t *)(*(volatile uint8_t **)&cmd_cursor + 0xc) == 0) {
        do {
            *(volatile uint8_t **)&cmd_cursor += 0x1a;
        } while (*(volatile uint8_t **)&cmd_cursor <= (uint8_t *)0x5a10
                 && *(volatile uint16_t *)(*(volatile uint8_t **)&cmd_cursor + 0xc) == 0);
    }
    cmd_table_scan_handler_c();
}

void cmd_table_scan_handler_c(void)
{
    uint16_t r;
    uint8_t flag;
    if ((uint8_t *)cmd_cursor <= (uint8_t *)&cmd_table[1]) {
        do {
            flag = 0;
            r = ((uint16_t (*)(void))CUR_W(0x0c))();
            switch (r) {
            case DR_PENDING:
                cmd_busy_flags |= 0x10;
                break;
            default:
                event_log_post_alt2(0x0e, 8, 0, 0);
            case 0xA00D: case 0xA00E: case 0xA00F:
            case 0xA010: case 0xA011: case 0xA012:
                do {
                    cmd_cursor = (cmd_entry_t *)((uint8_t *)cmd_cursor + CMD_ENTRY_SIZE);
                } while ((uint8_t *)cmd_cursor <= (uint8_t *)&cmd_table[1] && CUR_W(0x0c) == 0);
                if ((uint8_t *)cmd_cursor <= (uint8_t *)&cmd_table[1])
                    flag = 1;
                break;
            }
        } while (flag);
    }
    if ((uint8_t *)cmd_cursor > (uint8_t *)&cmd_table[1]) {
        cmd_busy_flags &= 0xEF;
        cmd_cursor = &cmd_table[0];
    }
}

void cmd_table_next_after_c(uint16_t code)
{
    switch (code) {
    case DR_PENDING:
    default:
        event_log_post_alt2(0x0e, 8, 0, 0);
    case 0xA00D: case 0xA00E: case 0xA00F:
    case 0xA010: case 0xA011: case 0xA012:
        if (cmd_table_mode == 9 || (cmd_cursor_state_flags & 8)) {
            cmd_busy_flags &= 0xEF;
            cmd_cursor = &cmd_table[0];
            if (cmd_table_mode == 9)
                task_signal(0x11, 0x2000);
            if (cmd_cursor_state_flags & 8)
                cmd_cursor_state_update();
        } else {
            do {
                cmd_cursor = (cmd_entry_t *)((uint8_t *)cmd_cursor + CMD_ENTRY_SIZE);
            } while ((uint8_t *)cmd_cursor <= (uint8_t *)&cmd_table[1] && CUR_W(0x0c) == 0);
            cmd_table_scan_handler_c();
        }
    }
}

void cmd_cursor_rescan_hdlr_0e(void)
{
    if (modreg_cursor_offset_start() && !(cmd_busy_flags & 0x10)) {
        cmd_cursor = &cmd_table[1];
        if (CUR_W(0x0e) == 0) {
            do {
                cmd_cursor = (cmd_entry_t *)((uint8_t *)cmd_cursor + CMD_ENTRY_SIZE);
            } while ((uint8_t *)cmd_cursor <= (uint8_t *)&cmd_table[1] && CUR_W(0x0e) == 0);
        }
        cmd_table_scan_handler_e();
    }
}

void cmd_table_scan_handler_e(void)
{
    uint16_t r;
    uint8_t flag;
    if ((uint8_t *)cmd_cursor <= (uint8_t *)&cmd_table[1]) {
        do {
            flag = 0;
            r = ((uint16_t (*)(void))CUR_W(0x0e))();
            switch (r) {
            case DR_PENDING:
                cmd_busy_flags |= 0x10;
                break;
            default:
                event_log_post_alt2(0x0e, 8, 0, 0);
            case 0xA00D: case 0xA00E: case 0xA00F:
            case 0xA010: case 0xA011: case 0xA012:
                do {
                    cmd_cursor = (cmd_entry_t *)((uint8_t *)cmd_cursor + CMD_ENTRY_SIZE);
                } while ((uint8_t *)cmd_cursor <= (uint8_t *)&cmd_table[1] && CUR_W(0x0e) == 0);
                if ((uint8_t *)cmd_cursor <= (uint8_t *)&cmd_table[1])
                    flag = 1;
                break;
            }
        } while (flag);
    }
    if ((uint8_t *)cmd_cursor > (uint8_t *)&cmd_table[1]) {
        cmd_busy_flags &= 0xEF;
        cmd_cursor = &cmd_table[0];
    }
}

void cmd_table_next_after_e(uint16_t code)
{
    switch (code) {
    case DR_PENDING:
    default:
        event_log_post_alt2(0x0e, 8, 0, 0);
        break;
    case 0xA00D: case 0xA00E: case 0xA00F: case 0xA010: case 0xA011: case 0xA012:
        if (cmd_table_mode == 9) {
            cmd_busy_flags &= 0xEF;
            task_signal(0x11, 0x2000);
            cmd_cursor = &cmd_table[0];
        } else {
            do {
                cmd_cursor = (cmd_entry_t *)((uint8_t *)cmd_cursor + CMD_ENTRY_SIZE);
            } while ((uint8_t *)cmd_cursor <= (uint8_t *)&cmd_table[1] && CUR_W(0x0e) == 0);
            cmd_table_scan_handler_e();
        }
    }
}

void cmd_slot_invoke_by_idx_a(uint8_t idx, uint8_t arg)
{
    if (idx > 1 || *(uint16_t *)((uint8_t *)&cmd_table[idx] + 0x10) == 0)
        event_log_post_alt2(0x0e, 9, 0, 0);
    else
        ((uint16_t (*)(uint8_t))*(uint16_t *)((uint8_t *)&cmd_table[idx] + 0x10))(arg);
}

void cmd_slot_invoke_b_copy(uint8_t idx, void *src)
{
    uint16_t r;
    memcpy(&cmd_slot_b_task_group, src, 5);
    if (idx > 1 || ENT_W(idx, 0x14) == 0) {
        event_log_post_alt2(0x0e, 9, 0, 0);
    } else {
        r = ((uint16_t (*)(void))ENT_W(idx, 0x14))();
        switch (r) {
        case 0xA00B: case 0xA00C:
            cmd_slot_b_result_task_signal(r);
            break;
        default:
            event_log_post_alt2(0x0e, 10, 0, 0);
            break;
        case DR_PENDING:
            break;
        }
    }
}

void cmd_slot_result_check_b(uint16_t code)
{
    switch (code) {
    case DR_PENDING:
    default:
        event_log_post_alt2(0x0e, 10, 0, 0);
        break;
    case 0xA00B: case 0xA00C:
        cmd_slot_b_result_task_signal(code);
        break;
    }
}

void cmd_slot_invoke_c_copy(uint8_t idx, void *src)
{
    uint16_t r;
    memcpy(&cmd_slot_c_task_group, src, 0x11);
    if (idx > 1 || ENT_W(idx, 0x16) == 0) {
        event_log_post_alt2(0x0e, 9, 0, 0);
    } else {
        r = ((uint16_t (*)(void))ENT_W(idx, 0x16))();
        switch (r) {
        case 0xA00D: case 0xA00E: case 0xA00F:
        case DR_PENDING:
        default:
            event_log_post_alt2(0x0e, 8, 0, 0);
            break;
        case 0xA010: case 0xA011: case 0xA012:
            cmd_slot_c_result_task_signal(r);
            break;
        }
    }
}

void cmd_slot_result_check_c(uint16_t code)
{
    switch (code) {
    case 0xA00D: case 0xA00E: case 0xA00F:
    case DR_PENDING:
    default:
        event_log_post_alt2(0x0e, 8, 0, 0);
        break;
    case 0xA010: case 0xA011: case 0xA012:
        cmd_slot_c_result_task_signal(code);
        break;
    }
}

void cmd_slot_invoke_d_copy(uint8_t idx, void *src)
{
    uint16_t r;
    memcpy(&cmd_slot_d_task_group, src, 5);
    if (idx > 1 || ENT_W(idx, 0x12) == 0) {
        event_log_post_alt2(0x0e, 9, 0, 0);
    } else {
        r = ((uint16_t (*)(void))ENT_W(idx, 0x12))();
        switch (r) {
        case 0xA003: case 0xA004: case 0xA005: case 0xA006:
        case 0xA007: case 0xA008: case 0xA009:
            cmd_slot_d_result_task_signal(r);
            break;
        default:
            event_log_post_alt2(0x0e, 0x0b, 0, 0);
            break;
        case DR_PENDING:
            break;
        }
    }
}

void cmd_slot_result_check_d(uint16_t code)
{
    switch (code) {
    case DR_PENDING:
    default:
        event_log_post_alt2(0x0e, 0x0b, 0, 0);
        break;
    case 0xA003: case 0xA004: case 0xA005: case 0xA006: case 0xA007:
    case 0xA008: case 0xA009: case 0xA00A:
        cmd_slot_d_result_task_signal(code);
        break;
    }
}

void cmd_slot_b_result_task_signal(uint16_t code)
{
    uint16_t v;
    switch (code) {
    case 0xA00B: v = cmd_slot_b_result_cc21; break;
    case 0xA00C: v = cmd_slot_b_result_cc23; break;
    }
    task_signal_grp(cmd_slot_b_task_group, v);
}

void cmd_slot_c_result_task_signal(uint16_t code)
{
    uint16_t v;
    switch (code) {
    case 0xA010: v = cmd_slot_c_result_cc1a; break;
    case 0xA011: v = cmd_slot_c_result_cc1e; break;
    case 0xA012: v = cmd_slot_c_result_cc1c; break;
    }
    task_signal_grp(cmd_slot_c_task_group, v);
}

void cmd_slot_d_result_task_signal(uint16_t code)
{
    uint16_t v;
    switch (code) {
    case 0xA003: v = cmd_slot_d_result; break;
    case 0xA004: case 0xA005: case 0xA006: case 0xA007: case 0xA008: case 0xA009:
        v = cmd_slot_d_result_default; break;
    }
    task_signal_grp(cmd_slot_d_task_group, v);
}

/* modreg_cursor_offset_start: a modreg routine between cmd routines -- the ROM places it here (link order kept) */

uint8_t modreg_cursor_offset_start(void)
{
    uint8_t r = 0;
    if (cmd_cursor == &cmd_table[0])
        if (cmd_busy_flags == 0)
            r = 1;
    return r;
}

void cmd_status_9fff_lrec_load(void *buf, uint16_t status)
{
    /* param3 + 0x5fff == 0 -> lrec_load_current(); param3 is the status, buf the record */
    if (status == DR_DONE)
        lrec_load_current(buf);
}

void cmd_cursor_update_wrapper_arg(uint16_t unused) { cmd_state_update_cursor(); }

void cmd_cursor_update_wrapper(void) { cmd_state_update_cursor(); }

void cmd_state_update_cursor(void)
{
    if (cmd_table_mode == 9)
        task_signal(0x11, 0x2000);
    if (cmd_cursor_state_flags & 8)
        cmd_cursor_state_update();
}

void cmd_bus_lock_dispatch_hdlr(uint8_t code, void *msg)
{
    uint8_t idx = cmd_bus_lock_acquire(code);
    if (idx != 0) {
        if (idx > 1 || cmd_table[idx].h_event == 0)
            event_log_post_alt2(0x0e, 0x0c, 0, 0);
        else
            ((uint16_t (*)(uint8_t, void *))cmd_table[idx].h_event)(code, msg);
    }
}
