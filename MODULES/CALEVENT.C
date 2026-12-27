/* CALEVENT.C -- Call event entry/secondary events, setup compare, hold toggle.
 * 6 C function(s).
 */
#include "TYPES.H"

/* far-call stub order: declared before the other headers (SC180 emits externs in reverse order of first declaration; this reproduces the ROM table -- do not reorder) */
extern void call_phase_set_from_slot(void);
extern void call_tone_state_select(void);
extern void call_record_setup(void);
extern uint8_t call_cond_line_flg_bit3_set(void);
extern void call_sub_state_demote_34_35(void);
extern void call_sub_state_norm_group(void);

#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "AUXSTAGE.H"
#include "CALDIAL.H"
#include "CALDIGCP.H"
#include "CALEV44.H"
#include "CALEVDSP.H"
#include "CALEVENT.H"
#include "CALPHNRM.H"
#include "CALPHVAL.H"
#include "CALPOST.H"
#include "CALSTATE.H"
#include "CALTONE.H"
#include "CDRRESET.H"
#include "DLAHAND.H"
#include "ERRCTR.H"
#include "KIPC.H"
#include "KSCHED.H"
#include "LINEND.H"
#include "LRCSTATE.H"
#include "NCCSESS.H"
#include "PERTXQ.H"
#include "UIMODE.H"
#include "UISLOT.H"

#undef diag_inc_thunk

#define diag_inc_thunk(a) ncc_diag_inc((uint16_t *)(uintptr_t)(a))

/* ---- functions this module calls ---- */

extern uint16_t call_class_table_lookup(uint16_t a);
extern void dial_class_match_route(uint8_t *a, const uint8_t *b);
extern void dtmf_sess_entry_init(uint16_t a);

/* ---- functions defined in this module ---- */
void call_event_entry_not_st12(void);
void call_event_entry(void);
void call_event_secondary(uint8_t unused);
uint8_t call_setup_compare(uint8_t kind);
uint8_t call_dial_reset_decode(void);
uint8_t call_hold_toggle_check(uint8_t kind);

void call_event_entry_not_st12(void)
{
    if (call_state != 0x12) {
        call_charge_update_pending_flag = 0;
        ram_u8_bf2a = 0;
        if (call_dial_flag0_in_phase3() == 0 && ui_dial_flag0_test() && call_state != 0x13 && call_state != 3 &&
            ((craft_session_active == 0 && ui_dial_flag1_test()) || ram_u8_bf29 == 0 || craft_session_active == 1)) {
            if ((call_state == 1 || call_state == 2) && ram_u8_bf29 == 0)
                call_phase_epilogue();
        } else if ((craft_session_active == 1 && call_state != 0x10 && call_state != 0x11) || call_dial_flag0_in_phase3())
            call_event_entry();
    }
}

void call_event_entry(void)
{
    uint8_t r;
    if (call_state != 0x13 && call_state != 0x14 && call_state != 0x1c && call_state != 0x1b && ui_dial_flag0_test()) {
        aux_dev_shutdown_clear_bufs();
        call_end_keep_acct_flag = 1;
    }
    if (call_phase != 1 && call_setup_compare(0x20) == 0)
        dla_handoff_try_idle_check(1);
    task_clear_flags_lo4_all(TASK_CALL_STATE);
    task_clear_flags_lo4_all(TASK_CALL_UI_EVENTS);
    r = 1;
    switch (call_state) {
    case 1:
        call_state_vars_reset();
        break;
    case 2:
        r = 2;
        call_state = 1;
        call_state_vars_reset();
        break;
    case 3:
        r = 2;
        periph_txq_put_char(0x2e);
        call_state_vars_reset();
        break;
    case 5:
        call_state_vars_reset();
        break;
    case 4:
        call_state_post_disp();
        dla_handoff_try_idle_check(1);
        periph_txq_put_char(0x32);
        ui_call_screen_state = 0;
        call_sub_state_demote_34_35();
        call_sub_state_norm_group();
        call_state_vars_reset();
        break;
    case 6:
        dla_handoff_try_idle_check(1);
        periph_txq_put_char(0x32);
        speech_prompt_state_reset();
        ui_call_screen_state = 0;
        call_sub_state_demote_34_35();
        call_sub_state_norm_group();
        call_state_vars_reset();
        break;
    case 7:
        call_state_post_disp();
        periph_txq_put_char(0x36);
        periph_txq_put_char(0x32);
        if (dial_pack_flags_9586 & 0x10) {
            ui_call_screen_state = 0;
            call_sub_state_demote_34_35();
        }
        call_sub_state_norm_group();
        call_state_vars_reset();
        break;
    case 8: case 9: case 0x0b: case 0x0c: case 0x0d: case 0x16: case 0x1a:
        speech_prompt_state_reset();
        call_state_post_disp();
        periph_txq_put_char(0x32);
        if (dial_pack_flags_9586 & 0x10) {
            ui_call_screen_state = 0;
            call_sub_state_demote_34_35();
        }
        call_sub_state_norm_group();
        call_state_vars_reset();
        call_mode_9465 = (call_mode_9465 & 0xf0) | 1;
        break;
    case 0x64:
        if (lrec_cur_id_if_source_is_1())
            cardslot_clear_tsvalid_call();
        periph_txq_put_char(0x32);
        call_state_post_disp();
        call_charge_commit_seq();
        speech_prompt_state_reset();
        if ((call_phase != 1 || call_open_count_a <= call_event_seq_limit) && (call_phase != 0x10 || !lrc_latch_b_exceeds_limit())) {
            if (cdr_list_ring.f.stored.u != cdr_list_ring.f.capacity.u || (call_dial_flags_aab9 & 1)) {
                r = 3;
                cdr_accum_fields_reset(1);
                call_state_vars_reset();
                call_flags_9466 |= 0x80;
            }
            call_sub_state_norm_group();
            if (ui_call_screen_state != 0 && cnt_9473 > call_event_cnt_limit && call_phase != 0x10) {
                cnt_9473 = 0;
                task_or_flags4_locked(TASK_CALL_STATE, 0x30);
                ui_call_screen_state = 0;
                call_sub_state_demote_34_35();
                call_setup_compare(8);
            }
        } else {
            if (cdr_list_ring.f.stored.u != cdr_list_ring.f.capacity.u || (call_dial_flags_aab9 & 1)) {
                r = 4;
                call_state = 0x11;
            }
        }
        call_phase_nibble_validate(2, 4);
        break;
    case 0x0e:
        call_state_post_disp();
        speech_prompt_state_reset();
        periph_txq_put_char(0x32);
        if (call_phase != 1 || call_open_count_a <= call_event_seq_limit) {
            if (cdr_list_ring.f.stored.u != cdr_list_ring.f.capacity.u || (call_dial_flags_aab9 & 1)) {
                call_state_vars_reset();
                cdr_accum_fields_reset(1);
                call_flags_9466 |= 0x80;
            }
            call_phase_nibble_validate(8, 0);
            if (ui_call_screen_state != 0 && cnt_9473 > call_event_cnt_limit && call_phase != 0x10) {
                cnt_9473 = 0;
                task_or_flags4_locked(TASK_CALL_STATE, 0x30);
                ui_call_screen_state = 0;
                call_sub_state_demote_34_35();
                call_setup_compare(8);
            }
        } else {
            if (cdr_list_ring.f.stored.u != cdr_list_ring.f.capacity.u || (call_dial_flags_aab9 & 1)) {
                r = 4;
                call_state = 0x11;
            }
        }
        call_phase_nibble_validate(0x22, 4);
        break;
    case 0x14:
        call_state = 0x13;
        /* fall through */
    case 0x13:
        r = 6;
        call_pin_digits_remaining = 4;
        break;
    case 0x12:
        call_teardown_idle_state();
        break;
    }
    switch (call_state) {
    default:
        call_event_secondary(r);
    case 0x13: case 0x14: case 0x1b: case 0x1c:
        if (cdr_list_ring.f.stored.u != cdr_list_ring.f.capacity.u || (call_dial_flags_aab9 & 1))
            ui_call_screen_enter_mode(r);
    }
}

void call_event_secondary(uint8_t unused)
{
    (void)unused;
    call_route_index_sel = 0xff;
    if (call_coin_route_pending != 0) {
        call_mode_sel_code = rec33_table.rows[coin_class_idx][0];
        carrier_code_nibbles.w = call_class_table_lookup(call_mode_sel_code);
    } else if (dial_class_enable_flag != 0) {
        call_mode_sel_code = call_mode_sel_src;
        carrier_code_nibbles.w = call_class_table_lookup(call_mode_sel_code);
    } else {
        call_mode_sel_code = 0xff;
        dial_class_flags_942c = 0;
    }
    dial_class_variant = 0;
    call_flags_a = 0;
    call_phase_valid_flags = 0;
    line_event_notify(2);
    cdr_accum_fields_reset(4);
    if ((dial_pack_state_9582 == 2 && line_sub == 9 && (call_flags_9540 & 4)) ||
        (dial_pack_state_9582 == 2 && !(dial_pack_flags_9586 & 8) && !(rec33_table.rows[coin_class_idx][0x1b] & 1) &&
         call_coin_route_pending != 0))
        task_signal(TASK_CALL_STATE, 0x2000);
}

uint8_t call_setup_compare(uint8_t kind)
{
    if (cdr_list_ring.f.stored.s >= cdr_list_ring.f.capacity.s) {
        if (kind == 0x40) {
            task_signal_grp(TASK_UI_CALL_SCREEN, 0x8000);
            call_state = 0x11;
        }
        return 0;
    }
    if (call_hold_toggle_check(kind)) {
        task_signal(TASK_UI_CALL_SCREEN, 0x10);
        dla_handoff_try_idle_check(1);
        call_state = 3;
        return 0;
    }
    if (kind & 0x08) {
        if (!(dial_pack_flags_aab5 & 2) && !(dial_pack_flags_9586 & 0x10)) {
            if ((call_hold_pending_flag & 1) == 0) {   /* 2.12: bit 0 only */
                task_signal(TASK_DLA, 0x400);
                ui_call_screen_state = 1;
                return 1;
            }
            return 0;
        }
        return 0;
    }
    if (kind & 0x10) {
        if (ui_call_screen_state == 1) {
            if (!ncc_pending_mask(1)) {
                dla_handoff_try_idle_check(1);
                ui_call_screen_state = 0;
                return 1;
            }
        } else
            return 1;
        return 0;
    }
    if (kind & 0x20) {
        if (ui_call_screen_state == 1) {
            dla_handoff_try_idle_check(1);
            ui_call_screen_state = 0;
            return 1;
        }
        if (ui_call_screen_state == 2)
            ui_call_screen_state = 0;
        return 0;
    }
    if (kind & 0x40) {
        switch (ui_call_screen_state) {
        default:
            error_report(0x53);
            error_report(0x2030);
        case 0:
        case 2:
            call_record_setup();
            task_signal(TASK_DLA, 0x400);
            if (dial_pack_flags_9586 & 4)
                task_set_flags(TASK_CALL_STATE, 1, call_setup_task9_timeout_a);
            else
                task_set_flags(TASK_CALL_STATE, 1, call_setup_timeout);
            context_push(TASK_UI_CALL_SCREEN, 0x1000, 0);
            line_event_notify(1);
            call_state = 6;
            task_clear_evt_bits(TASK_CALL_STATE, 0x30);
            ui_call_screen_state = 1;
            break;
        case 1:
            if (dial_pack_flags_9586 & 4)
                task_set_flags(TASK_CALL_STATE, 1, call_setup_task9_timeout_a);
            else
                task_set_flags(TASK_CALL_STATE, 1, call_setup_timeout);
            task_signal(TASK_CALL_STATE, 0x400);
            call_state = 6;
            task_clear_evt_bits(TASK_CALL_STATE, 0x30);
            break;
        case 3:
            if (call_setup_sel_index == 0) {
                if (call_phase == 0x10)
                    task_signal(TASK_CALL_UI_EVENTS, 0x400);
                else if (call_dial_flags_aab9 & 0x40)
                    task_signal(TASK_CALL_UI_EVENTS, 0x400);
                else
                    call_state_step(1);
            } else {
                task_signal(TASK_UI_CALL_SCREEN, 0x800);
                call_state = 0x11;
                break;
            }
            if (cnt_9473 > call_event_seq_limit)
                cnt_9473 = 0;
            line_event_notify(9);
            break;
        }
    }
    return 1;
}

uint8_t call_dial_reset_decode(void)
{
    uint8_t r;
    call_route_hdr.dial_state_clear_flag = 0;
    dial_class_match_route(dial_class_entry_buf, (uint8_t *)&call_route_hdr);
    if ((call_phase == 1 && lrec_cur_id_if_source_is_1() == 0 && (call_route_hdr.dial_byte_9444 & 0x40)) || (call_route_hdr.call_state_9445 & 0x0f) == 0x0b) {
        task_signal(TASK_UI_CALL_SCREEN, 0x10);
        call_state = 3;
        dla_handoff_try_idle_check(1);
        r = 0;
    } else {
        call_tone_state_select();
        if ((call_route_hdr.call_state_9445 & 0x0f) == 0x0b)
            call_route_hdr.call_state_9445 = call_dial_rec_byte;
        call_phase_set_from_slot();
        dtmf_sess_entry_init(TASK_CALL_STATE);
        context_push(TASK_UI_CALL_SCREEN, 0x100, 0);
        call_state = 7;
        r = 1;
    }
    return r;
}

uint8_t call_hold_toggle_check(uint8_t kind)
{
    uint8_t r = 0;
    if (dial_pack_state_9582 == 2 && (call_flags_a & 0x10) && (kind & 0x40)) {
        if ((call_class_a.flags & 0x40) && !(call_mode_flags_9464 & 0x20) &&
            (call_cond_line_flg_bit3_set() || !(dial_pack_flags_9586 & 0x80)))
            r = 1;
        else if ((call_class_a.type & 0x0f) == 8 && (call_route_hdr.dial_byte_9444 & 0x40) && (call_mode_flags_9464 & 0x20) &&
                 (call_cond_line_flg_bit3_set() || !(dial_pack_flags_9586 & 0x80)))
            r = 1;
    }
    return r;
}
