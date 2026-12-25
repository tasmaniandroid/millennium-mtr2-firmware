/* CALEVENT.C -- Call event entry/secondary events, setup compare, hold toggle.
 * Window 27, logical 6019-67E2; 6 C function(s).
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
#include "DIALTYPE.H"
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
#include "UI.H"
#include "CALL.H"
#include "CDR.H"
#include "CALPHVAL.H"
#include "CALTONE.H"
#include "CALREC.H"
#include "CALDIAL.H"
#include "CALPHNRM.H"
#include "AUXDEV.H"
#include "CALEVDSP.H"
#include "CALEVENT.H"
#include "CALPOST.H"
#include "CDRREC.H"
#include "CDRRESET.H"
#include "DIAVALID.H"
#include "DLAHAND.H"
#include "KSCHED.H"
#include "LINEND.H"
#include "LRCSTATE.H"
#include "UIMODE.H"
#include "UISLOT.H"
/* prototypes from CALCLTBL.H, CALSTATE.H, DTMSESS.H, KIPC.H, PERTXQ.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void call_event_dispatch_switch(uint8_t a);
extern void call_state_vars_reset(void);
extern void error_report(uint16_t err);   /* hand asm, ASM/PERTXQ.ASI */
extern void task_clear_flags_lo4_all(uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_or_flags4_locked(uint16_t a, uint16_t b);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */





/* ---- functions this module calls ---- */

extern uint16_t call_class_table_lookup(uint16_t a);
extern void call_state_step(uint16_t mode);
extern void context_push_alt(uint16_t a, uint16_t b, uint16_t c);
extern void dtmf_sess_entry_init(uint16_t a);
extern uint8_t lrc_latch_b_exceeds_limit(void);
extern void periph_txq_put_char(uint8_t code);
extern void task_clear_evt_bits(uint16_t a, uint16_t b);
extern void task_set_flags(uint16_t a, uint16_t b, uint16_t c);
extern void task_signal_alt(uint16_t a, uint16_t b);
extern void task_signal_grp(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
void call_event_entry_not_st12(void);
void call_event_entry(void);
void call_event_secondary(uint8_t unused);
uint8_t call_setup_compare(uint8_t kind);
uint8_t call_dial_reset_decode(void);
uint8_t call_hold_toggle_check(uint8_t kind);

void call_event_entry_not_st12(void) { if (call_state != 0x12) call_event_entry(); }

void call_event_entry(void)
{
    uint8_t r;
    call_charge_update_pending_flag = 0;
    if (craft_session_active == 0 && ui_dial_flag0_test() && aux_dev_bit1_test()) {
        aux_dev_shutdown_clear_bufs();
        call_event_dispatch_switch(0);
        return;
    }
    if (call_state != 0x13 && craft_session_active == 1 && ui_dial_flag0_test())
        aux_dev_shutdown_clear_bufs();
    if (craft_session_active != 1)
        return;
    if (call_state == 0x10)
        return;
    if (call_state == 0x11)
        return;
    if (call_phase != 1 && call_setup_compare(0x20) == 0)
        dla_handoff_try_idle_check(1);
    task_clear_flags_lo4_all(9);
    task_clear_flags_lo4_all(0x1c);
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
        call_state_vars_reset();
        break;
    case 6:
        dla_handoff_try_idle_check(1);
        periph_txq_put_char(0x32);
        speech_prompt_state_reset();
        ui_call_screen_state = 0;
        call_sub_state_demote_34_35();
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
    case 8: case 9: case 10: case 11: case 12: case 22:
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
    case 13:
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
            if (dial_pack_flags_9586 & 0x10) {
                ui_call_screen_state = 0;
                call_sub_state_demote_34_35();
            }
            if (ui_call_screen_state != 0 && cnt_9473 > call_event_cnt_limit && call_phase != 0x10) {
                cnt_9473 = 0;
                task_or_flags4_locked(9, 0x30);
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
    case 14:
        call_state_post_disp();
        speech_prompt_state_reset();
        periph_txq_put_char(0x32);
        if (call_phase != 1 || call_open_count_a <= call_event_seq_limit) {
            call_state_vars_reset();
            cdr_accum_fields_reset(1);
            cdr_open_record_stage();
            call_flags_9466 |= 0x80;
            call_phase_nibble_validate(8, 0);
            if (dial_pack_flags_9586 & 0x10) {
                ui_call_screen_state = 0;
                call_sub_state_demote_34_35();
            }
            if (ui_call_screen_state != 0 && cnt_9473 > call_event_cnt_limit && call_phase != 0x10) {
                cnt_9473 = 0;
                task_or_flags4_locked(9, 0x30);
                ui_call_screen_state = 0;
                call_sub_state_demote_34_35();
                call_setup_compare(8);
            }
        } else {
            r = 4;
            call_state = 0x11;
        }
        call_phase_nibble_validate(0x22, 4);
        break;
    case 19:
        r = 6;
        call_pin_digits_remaining = 4;
        break;
    case 20:
        r = 6;
        call_pin_digits_remaining = 4;
        call_state = 0x13;
        break;
    }
    if (call_state != 0x13)
        call_event_secondary(r);
    if (cdr_list_ring.f.stored.u != cdr_list_ring.f.capacity.u || (call_dial_flags_aab9 & 1))
        ui_call_screen_enter_mode(r);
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
        task_signal(9, 0x2000);
}

uint8_t call_setup_compare(uint8_t kind)
{
    if (cdr_list_ring.f.stored.s >= cdr_list_ring.f.capacity.s) {
        if (kind == 0x40) {
            task_signal_grp(0x10, 0x8000);
            call_state = 0x11;
        }
        return 0;
    }
    if (call_hold_toggle_check(kind)) {
        task_signal_alt(0x10, 0x10);
        dla_handoff_try_idle_check(1);
        call_state = 3;
        return 0;
    }
    if (kind & 0x08) {
        if (!(dial_pack_flags_aab5 & 2) && !(dial_pack_flags_9586 & 0x10)) {
            if (call_hold_pending_flag == 0) {
                task_signal_alt(8, 0x400);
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
            task_signal_alt(8, 0x400);
            if (dial_pack_flags_9586 & 4)
                task_set_flags(9, 1, call_setup_task9_timeout_a);
            else
                task_set_flags(9, 1, call_setup_timeout);
            context_push_alt(0x10, 0x1000, 0);
            line_event_notify(1);
            call_state = 6;
            task_clear_evt_bits(9, 0x30);
            ui_call_screen_state = 1;
            break;
        case 1:
            if (dial_pack_flags_9586 & 4)
                task_set_flags(9, 1, call_setup_task9_timeout_a);
            else
                task_set_flags(9, 1, call_setup_timeout);
            task_signal_alt(9, 0x400);
            call_state = 6;
            task_clear_evt_bits(9, 0x30);
            break;
        case 3:
            if (call_setup_sel_index == 0) {
                if (call_phase == 0x10)
                    task_signal_alt(0x1c, 0x400);
                else if (call_dial_flags_aab9 & 0x40)
                    task_signal_alt(0x1c, 0x400);
                else
                    call_state_step(1);
            } else {
                task_signal_alt(0x10, 0x800);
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
        task_signal(0x10, 0x10);
        call_state = 3;
        dla_handoff_try_idle_check(1);
        r = 0;
    } else {
        call_tone_state_select();
        if ((call_route_hdr.call_state_9445 & 0x0f) == 0x0b)
            call_route_hdr.call_state_9445 = call_dial_rec_byte;
        call_phase_set_from_slot();
        dtmf_sess_entry_init(9);
        context_push(0x10, 0x100, 0);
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
