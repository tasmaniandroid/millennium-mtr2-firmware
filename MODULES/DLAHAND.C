/* DLAHAND.C -- DLA hand-off: try complete/idle check/finish call, call result dispatch.
 * 22 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern uint8_t dialstr_get_state(void);
extern void ring_post_pend_c38_idx_img(uint8_t a);
extern uint8_t cdr_pending_bank_busy();
extern void dla_warm_jump(uint16_t a);

#include "TIMERREQ.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "NCCRING.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "NCCQDESC.H"
#include "NCCPROV.H"
#include "CFGTYPE.H"
#include "CDRRECT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "CDRSUM.H"
#include "DLAHAND.H"
#include "ERRCTR.H"
#include "EVTFLAG.H"
#include "HWBOOT.H"
#include "KUTIL.H"
#include "LINEND.H"
#include "NCCSESS.H"
#include "STABLOCK.H"
#include "TMRSLOT.H"
/* prototypes from CFGEEP.H, DIASTR.H, DIGPACK.H, KIPC.H, RNGREC.H, RTCCAL.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern uint8_t ring_header_init(uint8_t mode);
extern uint16_t ring_poll_pending_flush(struct ring *r);
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags_cur(uint8_t timer, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal_grp(uint8_t task, uint16_t flags);   /* hand asm, RESIDENT/KIPC.ASM */

#include <STRING.H>

#undef diag_inc_thunk

#define diag_inc_thunk(a) ncc_diag_inc((uint16_t *)(uintptr_t)(a))

extern const uint32_t k_long5;   /* 0014: 5L in the resident long-constant pool */

#define P24_RING_STORED(r) (*(uint16_t *)&(r)[10])   /* struct ring .stored (+0a) of a byte-array ring cell */

#define P24_BUSY_COND (craft_display_index > 0 || (ui_cardslot_flags.b.lo & 8) != 0 || (ncc_dla_state_flags.b.craft_call_mode_flags & 1) != 0 || (dla_handoff_flags & 3) != 0)

/* ---- functions this module calls ---- */

extern uint8_t config_save(void *src, uint8_t off, uint16_t len);
extern uint16_t crc16_calc_buf_bank51(uint16_t a, uint16_t b);
extern uint8_t ncc_queue_pending(struct ncc_queue_desc *q, uint8_t flags);
extern void nibble_unpack(uint16_t dst, uint16_t src, uint8_t n);
extern void rtc_field_to_epoch_5(uint8_t *k, uint32_t *out);
extern void task_clear_flags4_locked(uint8_t task, uint16_t flags);

/* ---- functions defined in this module ---- */
uint16_t dla_handoff_try_complete(uint8_t code);
uint16_t dla_handoff_try_idle_check(uint8_t mode);
uint8_t ncc_pending_mask(uint8_t mask);
uint8_t dla_handoff_clear_state(uint8_t flag);
void dla_handoff_finish_call(void);
void line_call_state_update(uint16_t arg, uint8_t arg2);
void line_call_result_disp_fin();
uint8_t dla_request_by_mode(uint8_t mode);
uint16_t ncc_call_req_finish(void);
void ncc_tx_cancel(void);
void ncc_call_req_cancel_forced(void);
void dla_timer_request(uint8_t flag);
uint8_t ncc_tx_select(void);
int dla_handoff_check(uint16_t unused);
uint8_t config_checksum_verify(void);
void config_checksum_store(void);
void dl_request_block_build(void);
void dl_block_fill_settings(void);
void dl_block_fill_misc(void);
void dl_block_fill_status(void);
void dla_session_end_arm(void);
void dla_window_switch(void);

uint16_t dla_handoff_try_complete(uint8_t code)
{
    if (stream_guard == 0)
        return 1;
    if ((ui_cardslot_flags.b.lo & 0x10) != 0 || dialstr_get_state() != 0) {
        if (code != 8)
            return 0;
    }
    craft_op_msg_index = code;
    dla_handoff_finish_call();
    return 1;
}

uint16_t dla_handoff_try_idle_check(uint8_t mode)
{
    dla_handoff_idle_flag = 1;
    task_clear_flags4_locked(TASK_CALL_STATE, 0x30);
    task_clear_flags4_locked(TASK_CALL_UI_EVENTS, 3);
    if (mode != 2) {
        if ((ncc_call_req_cur.w & 0x18f8) != 0)
            return 0;
        if (stream_guard != 0 && (ui_cardslot_flags.b.ncc_call_req_flags & 3) != 0)
            return 0;
        if (mode == 0 && (dla_handoff_pending_a != 0 || dla_handoff_pending_b.b.lo != 0))
            return 0;
    }
    return dla_handoff_try_complete(7);
}

/* ncc_pending_mask: a ncc routine between dla routines -- the ROM places it here (link order kept) */

uint8_t ncc_pending_mask(uint8_t mask)
{
    if (dla_handoff_pending_a == 0 && dla_handoff_pending_b.b.lo == 0)
        return 0;
    return ncc_tx_build_flags & mask;
}

uint8_t dla_handoff_clear_state(uint8_t flag)
{
    stream_guard = 0;
    dla_handoff_flags &= 0xfd;
    if ((ui_cardslot_flags.b.lo & 0x10) != 0) {
        term_fault_word_b.b.lo |= 2;
        ui_cardslot_flags.b.lo &= 0xef;
        ncc_dla_state_flags.b.craft_call_mode_flags = (uint16_t)ncc_dla_state_flags.b.craft_call_mode_flags | 0x80;
    }
    if (((uint16_t)ncc_dla_state_flags.b.craft_call_mode_flags & 0x80) != 0)
        provision_flags_sync(1);
    if (flag == 0)
        stat_flags_update_by_op(0, 0);
}

void dla_handoff_finish_call(void)
{
    if (craft_op_msg_index != 0x0c)
        line_tdown_tone_stop_slots();
    if (dla_handoff_pending_a != 0 || dla_handoff_pending_b.b.lo != 0)
        ncc_session_reset();
    line_call_result_disp_fin(craft_op_msg_index, 0, 0);
}

void line_call_state_update(uint16_t arg, uint8_t arg2)
{
    line_tdown_tone_stop_slots();
    if (arg & 0xfff0) {
        line_call_result_disp_fin(4, arg, arg2);
        return;
    }
    line_retry_count = 0;
    craft_op_msg_index = 0;
    dla_handoff_clear_state(0);
    if (ui_cardslot_flags.b.lo & 8) {
        if (!ncc_session_flag_b4a2)
            task_signal(TASK_MENU, 0x2000);
        else
            task_signal(TASK_MENU, 0x8000);
    }
    if (ncc_call_req_cur.w)
        ncc_call_req_finish();
}

void line_call_result_disp_fin(code)   /* K&R: ROM callers push (code, x, y) */
    uint8_t code;
{
    uint8_t mode;            /* ix-1 */
    uint8_t retry = 1;       /* ix-2 */

    dla_handoff_clear_state(1);
    craft_op_msg_index = code;
    if ((ui_cardslot_flags.b.lo & 8) != 0)
        task_signal(TASK_MENU, 0x4000);

    mode = 2;
    switch (code) {
    case 0xc:
        retry = 0;
    case 1:
    case 2:
    case 5:
    case 6:
        break;
    default:
    case 9:
    case 10:
        error_report(0x2030);
        /* fall through */
    case 3:
    case 4:
    case 0xb:
        if (line_retry_count++ < 2)
            mode = 1;
        break;
    case 7:
    case 8:
        retry = 0;
        mode = 2;
        break;
    }

    if (dla_handoff_retry_limit != 0) {
        if (retry != 0 && ncc_retry_index == dla_handoff_retry_limit) {
            stat_flags_update_by_op(3, 4);
            ncc_retry_index++;
            diag_inc_thunk((RA_startup_rec_b2db_buf + 86));
        } else {
            stat_flags_update_by_op(0, 0);
            if (retry != 0 && ncc_retry_index < dla_handoff_retry_limit)
                ncc_retry_index++;
        }
    }

    if (retry != 0) {
        diag_inc_thunk((RA_startup_rec_b2db_buf + 78));
        if (ncc_call_event_counter != 0xff)
            ncc_call_event_counter++;
        if (ncc_call_idle_counter_b != 0xff && ncc_call_event_counter >= dial_flag_interval_cfg && (ncc_call_req_pend & 0x700) == 0 &&
            (ncc_call_req_pend & 0x20) != 0)
            ncc_call_idle_counter_b++;
        if (ncc_tx_gate_enable_cfg != 0 && ncc_call_event_counter >= ncc_tx_gate_enable_cfg && ncc_tx_suppress_flag == 0)
            ncc_tx_suppress_flag = 1;
        if (ncc_call_event_limit_b != 0 && ncc_call_event_counter >= ncc_call_event_limit_b)
            event_flag_update(0x23, 1, 0);          /* a listing also shows (b9df - aade) as a leading value: arg path unclear */
        if (dial_flag_interval_cfg != 0 && ncc_call_event_counter >= dial_flag_interval_cfg && (call_dial_flags_aab9 & 0x10) == 0)
            ncc_busy_flag_970b = 1;
        if (ncc_call_event_limit_a != 0 && ncc_call_event_counter >= ncc_call_event_limit_a) {
            ncc_busy_flag_970b = 0;
            stat_flags_update_by_op(3, 4);
            diag_inc_thunk((RA_startup_rec_b2db_buf + 86));
            ncc_call_event_counter = 0;
            ncc_call_idle_counter_b = 0;
            ncc_tx_suppress_flag = 0;
            ncc_call_req_active_flag = 1;
            boot_state_tab_master.ev_latched.ncc_call_status_flags_b4db &= 0xf7;
            ncc_call_status_flags_b4c5 &= 0xf7;
            boot_state_tab_copy_b.ev_pend_c.ncc_call_status_flags_b4ba |= 0x08;
        }
    }

    ncc_call_req_pend = (uint16_t)((ncc_call_req_pend & 0xfffe) | ncc_call_req_cur.w);

    if ((ncc_call_req_pend & 0x704) != 0) {
        if (dla_handoff_idle_flag == 0 && (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) != 0) {
            if ((ncc_call_req_pend & 0x400) != 0) {
                task_signal(TASK_CALL_STATE, 0x20);
                if ((dial_pack_flags_9586 & 4) != 0)
                    task_signal_grp(TASK_UI_CALL_SCREEN, 0x8000);
            }
            if ((ncc_call_req_pend & 0x200) != 0) {
                task_signal(TASK_CALL_UI_EVENTS, 2);
                task_signal_grp(TASK_UI_CALL_SCREEN, 0x1000);
            }
        }
        ncc_call_req_pend &= 0xf8fb;
        mode = 2;
    }

    ncc_call_req_cur.w = 0;
    if (ncc_call_req_pend == 0) {
        if ((term_fault_word_b.b.lo & 4) == 0)
            return;
        ncc_call_req_pend |= 0x10;
    }
    if (config_hook_count > 0 && (ui_cardslot_flags.b.lo & 1) == 0)
        mode = 3;

    dla_request_by_mode(mode);
}

uint8_t dla_request_by_mode(uint8_t mode)
{
    if (mode != 0) {
        if (mode == 3) {
            timer_slot_start(TASK_DLA, 0x8000, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, 0x1e, 0, 0);
        } else if ((ui_cardslot_flags.b.lo & 8) == 0) {
            if ((term_fault_word_b.b.lo & 4) != 0 && mode == 1)
                mode = 2;
            if (mode == 1)
                task_set_flags(TASK_DLA, 1, 0xc8);
            else
                dla_timer_request(0);
        }
    }
}

uint16_t ncc_call_req_finish(void)
{
    uint8_t i, sum;

    if (ncc_retry_index != 0) {
        ncc_retry_index = 0;
        stat_flags_update_by_op(4, 4);
    }
    if (ncc_call_req_active_flag == 1) {
        stat_flags_update_by_op(4, 4);
        boot_state_tab_master.ev_latched.ncc_call_status_flags_b4db &= 0xf7;
        ncc_call_status_flags_b4c5 &= 0xf7;
        boot_state_tab_copy_b.ev_pend_c.ncc_call_status_flags_b4ba |= 8;
        ncc_call_req_active_flag = 0;
    } else {
        ncc_busy_flag_970b = 0;
        ncc_call_event_counter = 0;
        ncc_call_idle_counter_b = 0;
        ncc_tx_suppress_flag = 0;
    }
    switch (ncc_call_req_cur.w) {
    case 0x200:
        if (dla_handoff_idle_flag == 0 && (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) != 0) {
            if (ncc_tx_pending_flag == 0)
                task_signal(TASK_CALL_UI_EVENTS, 2);
            else
                task_signal(TASK_CALL_UI_EVENTS, 1);
        }
        dla_timer_request(1);
        break;
    case 0x400:
        if (dla_handoff_idle_flag == 0 && (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) != 0) {
            if (ncc_call_req_pending_flag == 0)
                task_signal(TASK_CALL_STATE, 0x20);
            else
                task_signal(TASK_CALL_STATE, 0x10);
        }
        dla_timer_request(1);
        break;
    case 0x1000:
        if (ncc_session_flag_b4a2 == 0)
            craft_status_bytes.raw[(uint8_t)(ncc_call_reason_code - 0x28)] = 0;
        sum = 0;
        for (i = 0; i < 8; i++) {
            if (craft_status_bytes.raw[i] != 0) {
                if (tbl_entry_find_by_key(i + 0x28) == 0) {
                    error_report(0x2035);
                    craft_status_bytes.raw[i] = 0;
                }
            }
            if ((craft_status_bytes.raw[i] & 0x80) == 0)
                sum |= craft_status_bytes.raw[i] & 0x7f;
        }
        if (sum == 0)
            ui_cardslot_flags.b.ncc_call_req_flags &= 0xfb;
        else if ((ui_cardslot_flags.b.lo & 8) == 0)
            ncc_call_req_pend |= 0x1000;
        break;
    case 0x800:
        ui_cardslot_flags.b.ncc_call_req_flags &= 0xfc;
        if (ncc_queue_pending(ncc_alarm_queue.raw, 1) == 0) {
            ncc_dla_state_flags.b.lo &= 0xdf;
            ncc_call_req_pend &= 0xf7ff;
        } else {
            ncc_call_req_pend |= 0x800;
        }
        break;
    case 0x2000:
        ncc_call_req_cancel_forced();
        break;
    case 0x20:
        nvram_time_window_adjust(0);
        ncc_call_event_counter = 0;
        ncc_call_idle_counter_b = 0;
        ncc_tx_suppress_flag = 0;
        boot_state_tab_master.ev_latched.ncc_call_status_flags_b4db &= 0xf7;
        ncc_call_status_flags_b4c5 &= 0xf7;
        boot_state_tab_copy_b.ev_pend_c.ncc_call_status_flags_b4ba |= 8;
        if ((hook_count_flags_b9c7 & 1) != 0 && (hook_count_flags_b9c7 & 2) != 0)
            hook_count_flags_b9c7 |= 8;
    case 0x10:
        ncc_tx_cancel();
        break;
    case 0x40:
        if (ncc_queue_pending(&ncc_maint_queue.f, 1) == 0)
            ncc_dla_state_flags.b.lo &= 0xbf;
        else
            ncc_call_req_pend |= 0x40;
        break;
    case 0x80:
        if ((ncc_dla_state_flags.b.lo & 4) == 0)
            stats_record_clear_and_seal();
        break;
    case 0x100:
        break;
    }
    return ncc_call_req_cur.w = 0;
}

void ncc_tx_cancel(void)
{
    ncc_call_req_cancel_forced();
    if (ncc_session_flag_b4a9 == 0) {
        ncc_call_req_pend &= 0xffef;
        ncc_dla_state_flags.b.lo &= 0x7f;
        timer_cancel(TASK_DLA, 0x10, 0xc000);
        task_clear_flags4_locked(TASK_DLA, 0x10);
    }
}

void ncc_call_req_cancel_forced(void)
{
    ncc_call_req_pend &= 0xdfff;
    timer_cancel(TASK_DLA, 0x2000, 0xc000);
    task_clear_flags4_locked(TASK_DLA, 0x2000);
}

/* dla_timer_request: a dla routine between ncc routines -- the ROM places it here (link order kept) */

void dla_timer_request(uint8_t flag)
{
    if (ncc_call_req_pend != 0) {
        if (flag == 0 || (ncc_call_req_pend & 0xf8fb) != 0) {
            rtc_field_to_epoch_5((route_entry_pool.raw + 599), &timer_now.l);
            if (timer_now.l == 0)
                timer_now.l = k_long5;
            timer_slot_start(TASK_DLA, 0x8000, TREQ_RTC_RELATIVE, (uint16_t)&timer_now.l, 0, 0);
        }
    }
}

/* ncc_tx_select: a ncc routine between dla routines -- the ROM places it here (link order kept) */

uint8_t ncc_tx_select(void)
{
    uint8_t i;

    if (ncc_call_req_cur.w != 0)
        ncc_call_req_finish();

    if ((ncc_call_req_pend & 0x2000) != 0) {
        ncc_call_req_cur.w = 0x2000;
        ncc_call_reason_code = 0x24;
    } else if ((ncc_call_req_pend & 0x800) != 0 && (ui_cardslot_flags.b.ncc_call_req_flags & 1) != 0) {
        ncc_call_req_cur.w = 0x800;
        ncc_call_reason_code = 7;
    } else if ((ncc_call_req_pend & 0x704) != 0) {
        if ((ncc_call_req_pend & 0x200) != 0) {
            ncc_tx_pending_flag = 0;
            ncc_tx_build_flags &= 0xfd;
            ncc_call_req_cur.w = 0x200;
            ncc_call_reason_code = 0x3f;
        } else if ((ncc_call_req_pend & 0x400) != 0) {
            ncc_tx_build_flags &= 0xfe;
            ncc_call_req_cur.w = 0x400;
            ncc_call_reason_code = 2;
            ncc_call_req_pending_flag = 0;
        } else {
            error_report(0x1c28);            /* returns; falls on with the stale selection (asm) */
        }
        if ((ui_cardslot_flags.b.lo & 1) == 0) {
            ncc_call_req_pend &= (uint16_t)~ncc_call_req_cur.w;
            ncc_call_req_finish();
            return 0;
        }
    }

    if (ncc_call_req_cur.w == 0 && (ncc_call_req_pend & 0x1000) != 0) {
        for (i = 0; i < 8; i++) {
            if ((craft_status_bytes.raw[(uint8_t)(7 - i)] & 0x7f) != 0 && (craft_status_bytes.raw[(uint8_t)(7 - i)] & 0x80) == 0) {
                ncc_call_reason_code = (uint8_t)(7 - i) + 0x28;
                if (tbl_entry_find_by_key(ncc_call_reason_code) != 0) {
                    ncc_call_req_cur.w = 0x1000;
                    ncc_call_reason_code_copy = ncc_call_reason_code;
                    ncc_tx_slot_sel = craft_status_bytes.raw[(uint8_t)(7 - i)];
                    break;
                }
                error_report(0x2035);
                craft_status_bytes.raw[(uint8_t)(7 - i)] = 0;
            }
        }
        if (ncc_call_req_cur.w == 0)
            ncc_call_req_pend &= 0xefff;
    }

    if (ncc_call_req_cur.w == 0) {
        if ((ncc_call_req_pend & 0x800) != 0)      { ncc_call_req_cur.w = 0x800; ncc_call_reason_code = 7; }
        else if ((ncc_call_req_pend & 0x80) != 0)  { ncc_call_req_cur.w = 0x80;  ncc_call_reason_code = 0x33; }
        else if ((ncc_call_req_pend & 0x20) != 0)  { ncc_call_req_cur.w = 0x20;  ncc_call_reason_code = 8; ncc_dla_state_flags.b.lo |= 0x80; }
        else if ((ncc_call_req_pend & 0x10) != 0)  { ncc_call_req_cur.w = 0x10;  ncc_call_reason_code = 9; ncc_dla_state_flags.b.lo |= 0x80; }
        else if ((ncc_call_req_pend & 0x40) != 0)  { ncc_call_req_cur.w = 0x40;  ncc_call_reason_code = 6; }
        else                                       { ncc_call_reason_code = 0; }
    }

    ncc_call_req_pend &= (uint16_t)~ncc_call_req_cur.w;
    return ncc_call_reason_code;
}

int dla_handoff_check(uint16_t unused)
{
    if (ncc_queue_pending(ncc_alarm_queue.raw, 0) != 0)
        event_grp23.b.menu_event_flags |= 8;
    if (ncc_queue_pending(&ncc_maint_queue.f, 0) != 0)
        event_grp23.b.queue_events |= 0x40;
    if (event_grp0.b.ctl_events & 4) {
        if (P24_BUSY_COND)
            timer_slot_start(TASK_DLA, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, 0x1e, 0, 0);
        else
            dla_window_switch();
    }
    if (event_grp23.w & 2) {
        if (P24_BUSY_COND) {
            timer_slot_start(TASK_DLA, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, 0x1e, 0, 0);
        } else {
            boot_stage = 4;
            dl_block_check = crc16_calc_buf_bank51(dl_status_block, 0x7f);
            timer_cancel(TASK_DLA, 0x20, 0xc000);
            if (config_hook_count == 0 || config_checksum_verify() != 0) {
                ring_post_pend_c38_idx_img(1);
                if (cdr_pending_bank_busy(0) != 0 || cdr_pending_bank_busy(1) != 0) {
                    if (ring_poll_pending_flush(&cdr_list_ring.f) != 0)
                        cdr_summary_by_req(1);
                }
                task_signal(TASK_DLA, 0x20);
                hook_count_flags_b9c7 |= 2;
            } else {
                dla_window_switch();
            }
        }
    }
    if ((event_grp23.w & 0x7fff) != 0) {
        ncc_call_req_pend |= event_grp23.w & 0x7fff;
        if (event_grp23.b.menu_event_flags & 0x10)
            ncc_call_req_pend |= 0x2000;
        if (ncc_call_req_pend & 0x2000) {
            /* a forced call also uploads any record still held in the CDR / pending / index rings */
            if ((cdr_list_ring.f.stored.u != 0 || P24_RING_STORED(ring_rec_pending_class38) != 0
                 || P24_RING_STORED(ring_rec_pending_class25) != 0 || P24_RING_STORED(ring_rec_index_image) != 0)
                && (ui_cardslot_flags.b.lo & 8) == 0) {
                ncc_call_req_pend |= 0x1000;
                craft_status_bytes.f.craft_status_flags_9843 |= 8;
            }
        }
        if (event_grp23.b.menu_event_flags & 0x40) {
            if (cdr_list_ring.f.stored.u != 0 && (ui_cardslot_flags.b.lo & 8) == 0)
                ncc_call_req_pend |= 0x1000;
            ncc_call_req_pend &= 0xbfff;
        }
        if (event_grp23.b.menu_event_flags & 7) {
            if ((ui_cardslot_flags.b.lo & 1) == 0)
                ncc_call_req_pend |= 0x2000;
            dla_handoff_idle_flag = 0;
        }
        if (ncc_call_req_pend & 0x10)
            ncc_dla_state_flags.b.lo |= 0x80;
        if (ncc_call_req_pend & 0x800)
            ncc_dla_state_flags.b.lo |= 0x20;
        if (ncc_call_req_pend & 0x40)
            ncc_dla_state_flags.b.lo |= 0x40;
    }
    if ((ncc_dla_state_flags.b.craft_call_mode_flags & 0x40) == 0 && event_grp0.w == 0)
        return 0;
    if (event_grp0.b.ctl_events & 0x10) {
        dla_handoff_finish_call();
        return 0;
    }
    if ((ncc_call_req_pend == 0 && ncc_call_req_cur.w == 0) || (config_image.sig2 != 0x1f2e && (ui_cardslot_flags.b.lo & 8) == 0)) {
        if (stream_guard != 0)
            dla_handoff_try_complete(8);
        return 0;
    }
    switch (stream_guard) {
    case 0:
        if ((dla_handoff_retry_limit = dla_handoff_limit_a86b) == 0)
            dla_handoff_retry_limit = 0;
        if (((dla_handoff_flags & 7) == 0 || ((dla_handoff_flags & 2) == 0 && (ncc_call_req_pend & 0x704) != 0))
            && (call_state != 0xf || config_image.sig2 != 0x1f2e || (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) == 0)
            && dla_handoff_block_flag == 0) {
            if (ncc_busy_flag_970b != 0)
                nibble_unpack(RA_craft_ncc_num2_head, RA_dial_session_string_buf, 0x14);
            else
                nibble_unpack(RA_craft_ncc_num1_head, RA_dial_session_string_buf, 0x14);
            stream_guard = 1;
            dla_handoff_flags |= 2;
            if (call_end_cleanup_signal() == 0)
                dla_handoff_finish_call();
        } else if ((dla_handoff_flags & 2) != 0 && dialstr_get_state() != 0 && dialstr_get_state() != 4) {
            dla_timer_request(0);
        } else {
            craft_op_msg_index = 0xc;
            dla_handoff_finish_call();
        }
        break;
    case 1:
        if ((event_grp0.b.ctl_events & 0x40) == 0)
            break;
        modem_write_cr0_1b_cr3_00();
        if (dla_handoff_pending_flag != 0) {
            stream_guard = 2;
            task_signal_grp(TASK_DLA, 0x20);
            return 0;
        }
        event_grp0.b.ctl_events |= 0x20;
    case 2:
        if (event_grp0.b.ctl_events & 0x20) {
            dla_handoff_status = 2;
            if (ui_cardslot_flags.b.lo & 8)
                task_signal(TASK_MENU, 0x1000);
            if ((ncc_call_req_pend & 0xfffe) != 0) {
                ncc_call_req_pend &= 0xfffe;
                stream_guard = 4;
                task_signal(TASK_NCC_SESSION, 0x1004);
            } else {
                stream_guard = 3;
                task_set_flags_cur(2, 0xbb8);
            }
        }
        break;
    case 3:
        if ((ncc_call_req_pend & 0xfffe) != 0) {
            ncc_call_req_pend &= 0xfffe;
            stream_guard = 4;
            task_signal(TASK_NCC_SESSION, 0x1004);
        } else if (event_grp0.b.ctl_events & 2) {
            ncc_call_req_pend &= 0xfffe;
            dla_handoff_clear_state(0);
            line_tdown_tone_stop_slots();
        }
        break;
    case 4:
        if (ncc_call_req_cur.w == 0)
            dla_request_by_mode(1);
        break;
    }
    return 0;
}

uint8_t config_checksum_verify(void)
{
    uint8_t bad = 0;
    uint16_t s1 = 0;
    uint16_t s2 = 0;
    uint8_t *p = (call_stats_record_buf.raw + 14);
    if (cdr_list_ring.f.stored.u != 0)
        bad = 1;
    s1 = sum8_buf(p, 0x44);
    if (s1 != config_checksum_stored_1)
        bad = 1;
    if ((ring_flags_a829 & 2) != 0) {
        if (ring_header_init(0) != 0)
            bad = 1;
    }
    s2 = sum8_buf(&provision_table_checksum.provision_table_data, 0x3b);
    if (s2 != config_checksum_stored_2)
        bad = 1;
    return bad;
}

void config_checksum_store(void)
{
    uint8_t *p = (call_stats_record_buf.raw + 14);
    config_checksum_stored_1 = sum8_buf(p, 0x44);
    config_checksum_stored_2 = provision_table_checksum.sum8;
}

void dl_request_block_build(void) { dl_block_fill_settings(); dl_block_fill_misc(); dl_block_fill_status(); }

void dl_block_fill_settings(void)
{
    uint8_t buf[70];

    buf[6] = 1;
    buf[7] = dl_settings_block.sched_flags;
    memcpy(buf + 8, craft_tel_number_rec.raw, 5);
    memcpy(buf + 13, ncc_record_b40a_base.f.dl_settings_field_b40b, 7);
    memcpy(buf + 20, ncc_record_b40a_base.f.dl_settings_field_b412, 4);
    memcpy(buf + 24, dl_settings_block.fw_load_id, 7);
    memcpy(buf + 31, dl_settings_block.fw_version, 4);
    buf[35] = 0;
    buf[36] = 0;
    buf[37] = 0;
    memcpy(buf + 38, dl_settings_block.settings_ext, 32);
    config_save(buf + 6, 0x22, 0x40);
    memcpy(dl_settings_block_image, buf + 6, 0x40);
    memcpy(buf, dl_settings_block.tail_fields, 6);
    config_save(buf, 0x76, 6);
    memcpy(dl_settings_tail_image, buf, 6);
    dl_block_check = crc16_calc_buf_bank51(dl_status_block, 0x7f);
}

void dl_block_fill_misc(void)
{
    struct { uint8_t a[10]; uint8_t b[2]; uint16_t w; uint8_t c; } s;
    memcpy(&s, dl_settings_block.misc_fields, 14);
    memcpy(s.b, dl_settings_block.misc_pair, 2);
    s.w = dl_settings_block.misc_word_lo;
    s.c = dl_settings_block.misc_last_byte;
    config_save(&s, 0x62, 0x0f);
    memcpy(dl_misc_block_image, &s, 0x0f);
    dl_block_check = crc16_calc_buf_bank51(dl_status_block, 0x7f);
}

void dl_block_fill_status(void)
{
    dl_status_block[0] = *(volatile uint8_t *)&cfg_task_evt_flags_1;
    dl_status_block[1] = line_call_step_retry_limit;
    dl_status_block[2] = cfg_call_retry_limit;
    *(volatile uint16_t *)(RA_dl_status_block + 3) = cfg_line_dial_evt_flags_a;
    *(volatile uint16_t *)(RA_dl_status_block + 5) = cfg_line_dial_evt_flags_c;
    dl_status_block[7] = *(volatile uint8_t *)&cfg_line_dial_evt_flags_b;
    dl_status_block[8] = *(volatile uint8_t *)&cfg_task_evt_flags_2;
    dl_status_block[9] = ledger_aaca.b.lo;
    dl_status_block[10] = ledger_aaca.b.hi;
    dl_status_block[11] = line_call_status_flags_2;
    memcpy(&dl_status_block[12], slot_cfg_b9b1, 0x0f);
    ram_u8_8020 = 1;
    ram_u8_8021 = 0x0a;
    ram_u8_8022 = 5;
    ram_u8_8023 = 1;
    ram_u8_8024 = 0x0a;
    ram_u8_8025 = 5;
    dl_block_check = crc16_calc_buf_bank51(dl_status_block, 0x7f);
}

void dla_session_end_arm(void)
{
    if ((hook_count_flags_b9c7 & 1) == 0) return;
    if ((hook_count_flags_b9c7 & 2) == 0) return;
    if ((hook_count_flags_b9c7 & 8) == 0) return;

    config_checksum_store();
    hook_count_flags_b9c7 &= 0xfd;
    hook_count_flags_b9c7 &= 0xf7;

    if (cdr_pending_bank_busy(0) != 0 || cdr_pending_bank_busy(1) != 0) {
        if (ring_poll_pending_flush(&cdr_list_ring.f) != 0)
            cdr_summary_by_req(1);
        task_signal(TASK_DLA, 2);
    } else {
        task_set_flags(TASK_DLA, 3, 0xfa);
    }
}

void dla_window_switch(void) { dla_warm_jump(config_image.dla_window_index); }
