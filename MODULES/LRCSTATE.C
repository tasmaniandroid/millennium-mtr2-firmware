/* LRCSTATE.C -- Line record state reset/save/restore, card-slot waitcard/event handling.
 * 32 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void cmd_cursor_state_update();
void cardslot_idle_event_check(void);
uint8_t line_cfg_b3_get(uint8_t idx);
extern uint8_t cmd_bus_lock_acquire(uint8_t arg);
uint16_t cmd_entry_call_handler_4(uint32_t a, uint8_t b, void *c);
void cmd_entry_call_handler_8(void);

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "CDRRECT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CALL.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CALMODCH.H"
#include "CMDTAB.H"
#include "CRDATR.H"
#include "CRDEXPRY.H"
#include "LRCSTATE.H"
#include "RATADJ.H"
#include "RNGCHK.H"
#include "SATINC.H"
#include "SWPSTATE.H"
#include "TMRSLOT.H"

#include <STRING.H>

/* ---- functions this module calls ---- */

extern void task_or_byte6();
extern void task_signal();

/* ---- functions defined in this module ---- */
void lrec_nvram_restore_block(void);
void lrec_state_reset(uint8_t unused);
void cardslot_enter_waitcard(void);
void lrec_save_current_to_prev(void);
void lrec_mark_valid(void);
void lrec_clear(void);
int cardslot_event_handler(uint16_t unused);
void lrec_noop_stub(void);
void cardslot_ack_or_clear(void *entry);
void cardslot_activate_and_notify(void *entry);
uint8_t lrec_number_differs_from_prev(void *p);
uint8_t slot_find_first_active(void);
uint8_t cardslot_find_by_id_activate(uint8_t *e);
uint8_t lrc_latch_b_exceeds_limit(void);
uint8_t cardslot_ready_check(void);
uint8_t cardslot_compare_expiry_u32(uint8_t *e);
void cardslot_rdy_copy_ids_lock(uint8_t *e);
void cardslot_ack_release_copy(void);
uint8_t cardslot_tstamp_validate(uint32_t ts, uint8_t k);
void cardslot_copy_result_on_ok(void *buf, uint16_t result);
void cardslot_clear_tsvalid_call(void);
uint8_t lrec_cur_id_if_source_is_1(void);
uint8_t lrec_get(void);
uint32_t cardslot_time_ref_get(void);
uint8_t lrec_current_equals_prev(void);
uint8_t lrc_latch_a_exceeds_limit(void);
uint8_t latch_both_below_limits(void);
uint8_t lrec_current_differs_prev(void);
void card_digits_snapshot_save(void);
uint8_t lrc_latch_a_update(uint8_t mode);
uint8_t lrc_latch_b_update(uint8_t mode);
void lrec_load_current(void *src16);

void lrec_nvram_restore_block(void) { timer_cancel(TASK_CARDSLOT, 0x80, 0xc000); }

void lrec_state_reset(uint8_t unused)
{
    memset(cardslot_active_flags, 0, 8);
    memset(lrec_current_record.raw, 0, 16);
    lrec_current_record.raw[0] = 0;
    memset(lrec_prev_copy_b.raw, 0, 16);
    lrec_prev_copy_b.raw[0] = 0;
    memset(lrec_prev_copy_a, 0, 16);
    lrec_prev_copy_a[0] = 0;
    lrec_valid_flag = 1;
    cmd_busy_flags &= 0xDF;                      /* bit5 = card-slot timestamp valid (2.11: own flag cell) */
    lrec_nvram_restore_block();
}

/* cardslot_enter_waitcard: a cardslot routine between lrec routines -- the ROM places it here (link order kept) */

void cardslot_enter_waitcard(void)
{
    uint8_t buf[16];
    swipe_rx_event_class = 1;
    swipe_rx_status_code = 2;
    memcpy(buf, lrec_current_record.raw, 16);
    cardslot_activate_and_notify(buf);
    cardslot_waitcard_timer = 10;
    task_or_byte6(TASK_UI_CALL_INPUT, 0x40);
}

void lrec_save_current_to_prev(void)
{
    lrc_latch_a_update(0);
    lrc_latch_b_update(0);
    memcpy(lrec_prev_copy_b.raw, lrec_current_record.raw, 0x10);
    lrec_valid_flag = 1;
    memset(cardslot_active_flags, 0, 8);
    if (lrec_current_record.raw[0] != 0)
        *(volatile uint8_t *)(cardslot_active_flags + lrec_current_record.raw[0]) = 1;
}

void lrec_mark_valid(void) { lrec_valid_flag = 1; }

void lrec_clear(void) { lrec_valid_flag = 0; }

/* cardslot_event_handler: a cardslot routine between lrec routines -- the ROM places it here (link order kept) */

int cardslot_event_handler(uint16_t unused)
{
    if (event_grp23.w & 0x10) {
        if (!(ui_cardslot_flags.b.lo & 8)) {
            if (lrec_valid_flag != 0 && call_input_mode != 2 && call_input_mode != 1)
                cmd_cursor_state_update();
            else
                cardslot_ack_release_copy();
        }
    }
    if (((uint8_t)event_grp23.w & 8) && !(ui_cardslot_flags.b.lo & 8)) {
        card_op_status_post_event_8();
        cardslot_idle_event_check();
        call_msg_digit_buf.rate_msg_mode_state = 0;
        if (lrec_current_record.raw[0] != 0)
            memcpy(lrec_prev_copy_b.raw, lrec_current_record.raw, 16);
        memset(lrec_current_record.raw, 0, 16);
        lrec_current_record.raw[0] = 0;
        lrec_current_record.raw[1] = 8;
        call_flags_9540 &= 0xFE;
        cmd_busy_flags &= 0xDF;                  /* timestamp no longer valid (bit5) */
        swipe_active_flag = 0;
        if (craft_session_active == 0) {
            lrc_latch_a_update(0);
            lrc_latch_b_update(0);
            memset(cardslot_active_flags, 0, 8);
            memset(lrec_prev_copy_b.raw, 0, 16);
            lrec_prev_copy_b.raw[0] = 0;
            lrec_current_record.raw[1] = 8;
        }
    }
    if (event_grp23.w & 0x80)
        modreg_init_all(2);
    return 0;
}

/* lrec_noop_stub: a lrec routine between cardslot routines -- the ROM places it here (link order kept) */

void lrec_noop_stub(void) { }

void cardslot_ack_or_clear(void *entry)
{
    swipe_active_flag = 0;
    if (*(uint8_t *)entry == 0)
        cardslot_ack_release_copy();
    else
        cardslot_activate_and_notify(entry);
}

void cardslot_activate_and_notify(void *entry)
{
    uint8_t r = 0;
    lrc_latch_b_update(1);
    if (cardslot_find_by_id_activate((uint8_t *)entry)) {
        if (lrec_number_differs_from_prev((uint8_t *)entry + 2))
            r = cardslot_ready_check();
        else
            r = cardslot_compare_expiry_u32((uint8_t *)entry);
    }
    if (r)
        cardslot_rdy_copy_ids_lock(entry);
    else
        cardslot_ack_release_copy();
    task_signal(TASK_SWIPE, 8);
}

uint8_t lrec_number_differs_from_prev(void *p)
{
    uint8_t r = 0;
    if (lrec_prev_copy_b.raw[0])
        if (memcmp(lrec_prev_copy_b.f.number_field, p, 10))
            r = 1;
    return r;
}

uint8_t slot_find_first_active(void)
{
    uint8_t found = 0;
    uint8_t i = 0;
    found = 0;                                   /* 2.12 initialises both twice (as the ROM does) */
    for (i = 0; i < 8; i++)
        if (cardslot_active_flags[i] == 1) { found = i; break; }
    return found;     /* NB: 0 is ambiguous (none vs slot 0), as in the ROM */
}

uint8_t cardslot_find_by_id_activate(uint8_t *e)
{
    uint8_t r = 0;
    uint8_t b;
    uint8_t a;
    a = line_cfg_b3_get(*e);
    b = card_type_tbl_find_prefix(e + 2, 0, a);
    if (b != 0xff)
        if (slot_find_first_active() == 0 || cardslot_active_flags[*e] == 1) {
            card_slot_idx = b;
            r = 1;
        }
    return r;
}

/* lrc_latch_b_exceeds_limit: a lrc routine between cardslot routines -- the ROM places it here (link order kept) */

uint8_t lrc_latch_b_exceeds_limit(void)
{
    uint8_t cur = lrc_latch_b_update(2);
    uint8_t lim = latch_limit_aae4;
    if (cur > lim) return 1;
    return 0;
}

uint8_t cardslot_ready_check(void)
{
    uint8_t r = 0;
    lrc_latch_a_update(1);
    if (lrc_latch_b_exceeds_limit() == 0)
        if (lrc_latch_a_exceeds_limit() == 0) {
            if (call_state != 0x64 || cdr_ring_has_room_for_two() != 0 || call_ring_flush_allow_chk() == 0)
            r = 1;
        }
    return r;
}

uint8_t cardslot_compare_expiry_u32(uint8_t *e)
{
    uint8_t r = 0;
    uint8_t f = 0;
    if (lrec_prev_copy_b.raw[0])
        if (line_cfg_b1_get(*e) == 0)
            if (*(uint32_t *)(e + 12) > lrec_prev_copy_b.f.cardslot_time_ref_u32)
                f = 1;
    if (f == 0)
        if (lrc_latch_b_exceeds_limit() == 0)
            r = 1;
    return r;
}

void cardslot_rdy_copy_ids_lock(uint8_t *e)
{
    uint8_t t;
    cardslot_active_flags[*e] = 1;
    if (call_event_flags & 0x20) {
        t = line_cfg_b2_get(*e);
        call_mode_chg_by_new_mode(t);
    }
    rate_adjust_recalc_midcall();
    if (lrec_current_record.raw[0] == 0)
        memcpy(lrec_prev_copy_b.raw, e, 16);
    else
        memcpy(lrec_prev_copy_b.raw, lrec_current_record.raw, 16);
    memcpy(lrec_current_record.raw, e, 16);
    memcpy(card_digits, e + 1 + 1, 10);
    dial_pack_flags_9586 = *((uint8_t *)&card_type_tbl.ae1f_ent[card_slot_idx] + 7);
    card_slot_aux_byte = *((uint8_t *)&card_type_tbl.ae1f_ent[card_slot_idx] + 0x1f) & 0x3f;   /* 2.12: low 6 bits only */
    if (cmd_bus_lock_acquire(1) == 0) {
        task_signal(TASK_CALL_STATE, 0x2000);
        call_flags_9540 |= 1;
    } else
        cmd_bus_lock_dispatch_hdlr(1, e);
}

void cardslot_ack_release_copy(void)
{
    uint8_t buf[16];
    if (cmd_bus_lock_acquire(1) == 0) {
        if (swipe_buffer_empty_check() == 0)
            swipe_rx_event_class = 6;
        if (cmd_busy_flags & 2) {                /* 2.12: a cursor walk was pending -> finish it instead of waking swipe */
            cmd_busy_flags &= 0xFD;
            if (cmd_cursor_state_flags & 8)
                cmd_cursor_state_update();
        } else
            task_signal(TASK_SWIPE, 8);
    } else {
        memcpy(buf, lrec_current_record.raw, 16);
        cmd_bus_lock_dispatch_hdlr(1, buf);
    }
}

uint8_t cardslot_tstamp_validate(uint32_t ts, uint8_t k)
{
    uint8_t ret;
    struct { uint8_t pad[12]; uint32_t ts; } buf;
    uint16_t r;
    if (cmd_busy_flags & 0x20) {                 /* bit5 = timestamp valid / request pending (2.11: own flag cell) */
        ret = 0;
    } else if (lrec_current_record.raw[1] != 0 || lrec_current_record.f.cardslot_time_ref_u32 < ts) {
        ret = 2;
    } else if ((int32_t)ts <= 0) {              /* 2.12: signed test (2.11: ts == 0) */
        ret = 1;
        task_signal(TASK_CALL_UI_EVENTS, 0x10);
    } else {
        ret = 1;
        memcpy(&buf, lrec_current_record.raw, 16);
        lrec_current_record.f.cardslot_time_ref_u32 = lrec_current_record.f.cardslot_time_ref_u32 - ts;
        r = cmd_entry_call_handler_4(ts, k, &buf);
        switch (r) {
        case DR_PENDING:
            cmd_busy_flags |= 0x20;
            break;
        case DR_DONE:
            cmd_busy_flags &= 0xDF;
            if (buf.ts <= lrec_current_record.f.cardslot_time_ref_u32) {
                memcpy(lrec_current_record.raw, &buf, 16);
                task_signal(TASK_CALL_UI_EVENTS, 0x10);
            } else {
                task_signal(TASK_CALL_UI_EVENTS, 0x100);
            }
            break;
        case DR_FAILED:
        default:
            cmd_busy_flags &= 0xDF;
            ret = 2;
            break;
        }
    }
    if (ret == 1) {
        memcpy(lrec_prev_copy_a, lrec_current_record.raw, 16);
        cardslot_time_rounded = cdr_call_record_buf.f.cardslot_timestamp_seconds;   /* 2.12: no rounding to whole minutes */
    }
    return ret;
}

void cardslot_copy_result_on_ok(void *buf, uint16_t result)
{
    cmd_busy_flags &= 0xDF;
    switch (result) {
    case DR_DONE:
        *(uint32_t *)((uint8_t *)buf + 0x0c) = lrec_current_record.f.cardslot_time_ref_u32;   /* 2.12: keep the current time reference */
        if (!(*(uint32_t *)((uint8_t *)buf + 0x0c) > lrec_current_record.f.cardslot_time_ref_u32)) {
            memcpy(lrec_current_record.raw, buf, 0x10);
            task_signal(TASK_CALL_UI_EVENTS, 0x10);
        } else
            task_signal(TASK_CALL_UI_EVENTS, 0x100);
        break;
    case DR_FAILED:
    case DR_PENDING:
    default:
        task_signal(TASK_CALL_UI_EVENTS, 0x100);
        break;
    }
}

void cardslot_clear_tsvalid_call(void)
{
    cmd_busy_flags &= 0xDF;
    cmd_entry_call_handler_8();
}

uint8_t lrec_cur_id_if_source_is_1(void) { return card_cmd_enable_flag == 1 ? lrec_current_record.raw[0] : 0; }

uint8_t lrec_get(void) { return lrec_current_record.raw[1]; }

/* cardslot_time_ref_get: a cardslot routine between lrec routines -- the ROM places it here (link order kept) */

uint32_t cardslot_time_ref_get(void)
{
    uint32_t r;
    if (lrec_current_record.raw[0] == 0 || card_cmd_enable_flag == 0)
        r = 0;
    else
        r = lrec_current_record.f.cardslot_time_ref_u32;
    return r;
}

uint8_t lrec_current_equals_prev(void)
{
    uint8_t a, b;
    a = memcmp(lrec_current_record.raw, lrec_prev_copy_b.raw, 1);
    b = memcmp(lrec_current_record.raw + 2, lrec_prev_copy_b.raw + 2, 10);
    return (a || b) ? 0 : 1;
}

uint8_t lrc_latch_a_exceeds_limit(void)
{
    uint8_t cur = lrc_latch_a_update(2);
    uint8_t lim = latch_limit_aae5;
    if (cur > lim) return 1;
    return 0;
}

uint8_t latch_both_below_limits(void)
{
    uint8_t a, b, c, d, r;
    r = 0;
    a = lrc_latch_b_update(2);
    b = latch_limit_aae4;
    c = lrc_latch_a_update(2);
    d = latch_limit_aae5;
    if (a < b)
        if (c < d)
            r = 1;
    return r;
}

uint8_t lrec_current_differs_prev(void)
{
    uint8_t a, b;
    a = memcmp(lrec_current_record.raw, lrec_prev_copy_a, 1);
    b = memcmp(lrec_current_record.raw + 2, lrec_prev_copy_a + 2, 10);
    return (a || b) ? 1 : 0;
}

void card_digits_snapshot_save(void)
{
    memcpy(call_card_digits_snapshot, card_digits, 10);
    call_card_aux_snapshot = card_slot_aux_byte;
}

uint8_t lrc_latch_a_update(uint8_t mode)
{
    switch (mode) {
    case 0: lrc_latch_a = 1; break;
    case 1: if (call_sub_state == 0x24 || call_open_count_a > 0) u8_inc_saturate(&lrc_latch_a); break;
    case 2: break;
    }
    return lrc_latch_a;
}

uint8_t lrc_latch_b_update(uint8_t mode)
{
    switch (mode) {
    case 0: lrc_latch_b = 1; break;
    case 1: if (call_sub_state == 0x24) u8_inc_saturate(&lrc_latch_b); break;
    case 2: break;
    }
    return lrc_latch_b;
}

void lrec_load_current(void *src16)
{
    memcpy(lrec_current_record.raw, src16, 0x10);
}
