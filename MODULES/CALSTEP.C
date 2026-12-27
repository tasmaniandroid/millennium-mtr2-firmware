/* CALSTEP.C -- Call step advance/save, step-table run, call state machine, type gating; the 2.12 state handlers (1, 2, 4, 6, 7, 8), seize, proceed tone, PIN entry.
 * 15 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void call_state_key_noop();
extern uint8_t dialstr_stack_top_check();
extern void call_route_buffers_init();
extern void call_tone();
extern uint8_t call_line_rec_plain_test();
extern void event_need_more();
extern uint8_t call_dial_driver();
void call_state_enter_3_sig_task(void);
extern void coin_accept();
void coin_hook_return(void);
extern void portc3_release_seq();
extern void call_route_fetch();
extern void call_msg_display_fsm();
extern void alt_dial_finish_to_state_64();
extern uint8_t dialstr_check_and_flag();
extern uint8_t dialstr_input_event_encode();
extern uint8_t dialstr_input_event_decode();
extern void call_msg_display_poll();
extern void call_state_auto_dial_hdlr();
extern uint8_t call_route_auto_entry();
extern void call_state_0d_handler();
extern void call_state_0d_enter();
extern void aux_dev_reset_list();

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "CDRRECT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "ALMLOG.H"
#include "ALTDLFIN.H"
#include "AUXIO.H"
#include "AUXSTAGE.H"
#include "CALACT.H"
#include "CALCDRPF.H"
#include "CALCLTBL.H"
#include "CALDIAL.H"
#include "CALEV44.H"
#include "CALEVENT.H"
#include "CALGATE.H"
#include "CALMODCH.H"
#include "CALMSG.H"
#include "CALPHSET.H"
#include "CALPOST.H"
#include "CALRTINI.H"
#include "CALSTATE.H"
#include "CALSTEP.H"
#include "CALTONE.H"
#include "CALWTMR.H"
#include "CDRREC.H"
#include "CNHOOK.H"
#include "DIANUM.H"
#include "DIAVALID.H"
#include "DLAHAND.H"
#include "FARFETCH.H"
#include "HWPORTC3.H"
#include "KSCHED.H"
#include "LINEND.H"
#include "LRCSTATE.H"
#include "MSGQ.H"
#include "PERTXQ.H"
#include "UISLOT.H"
#include "UISTATE.H"
#include "UTLCONV.H"
/* prototypes from CALTYPE.H, DIAALT.H, DIGPACK.H, ERRCTR.H, KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void call_setup_type_cls_resolve(void);
extern uint8_t nibble_unpack(const uint8_t *src, uint8_t *dst, uint8_t n);
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal_grp(uint8_t task, uint16_t flags);   /* hand asm, RESIDENT/KIPC.ASM */

#include <STRING.H>

/* ---- functions this module calls ---- */

extern uint8_t call_alt_dial();
extern void error_report();
extern void packed_digits_append_bcd(void *dst, const void *src, uint16_t n);
extern void task_or_byte6();
extern void task_set_flags_cur();

/* ---- functions defined in this module ---- */
void call_step_advance_save(void);
void call_step_table_run_P2a(uint16_t flags, uint8_t *ptr);
uint16_t call_state_machine(uint16_t key);
uint8_t call_dial_pack_entry_check(void);
uint8_t call_type_is_special(uint8_t t);
uint8_t call_type_gate(void);
void call_state_2_handler(uint16_t key);
void call_state_4_handler(void);
void call_seize_enter_state_8(void);
void call_proceed_tone_notify(void);
void call_pin_entry_handler(uint16_t key);
void call_state_8_handler(uint16_t key);
void call_state_7_handler(uint16_t key);
void call_state_6_handler(void);
void call_state_1_handler(uint16_t key);

void call_step_advance_save(void)
{
    uint8_t buf[0x34];
    memcpy(buf, dial_digit_save_buf, 0x34);
    call_route_buffers_init();
    call_msg_digit_buf.call_route_step_idx++;
    memcpy(dial_digit_buf, buf, 0x34);
}

void call_step_table_run_P2a(uint16_t flags, uint8_t *ptr)
{
    uint8_t r;
    uint8_t cont;
    uint8_t *p;
    const struct step_ent *ent;

    cont = 0;
    if (flags & 0x20) {
        if (flags & 0x10)
            route_dig_merge_flags(ptr, 3);
        else if (ram_u8_bf29)
            route_dig_merge_flags(ptr, 1);
        flags &= ~0x20;
    }
    ent = &step_tab[call_msg_digit_buf.call_route_step_idx];
    do {
        p = ptr;
        r = (*ent->fn)(flags, p);
        if (ent->kind != 3) {
            if (r == 1) {
                call_msg_digit_buf.call_route_step_idx++;
                ent++;
                cont = 1;
                flags &= 0x0200;
                flags |= 0x80;
            } else if (r == 3) {
                if (ent->kind == 0) {
                    call_route_buffers_init();
                    aux_dev_reset_list(0);
                    if (call_aux_stage_flags & 1) {
                        cont = 0;
                        call_state = 3;
                    }
                    cont = 0;
                } else if (ent->kind == 1 && !(call_class_a.flags & 1) && dial_pack_state_9582 == 2 &&
                           (call_coin_route_pending ||
                            (dial_class_enable_flag && (call_class_a.type == 5 || !(dial_class_flags_942c & 0x20))))) {
                    ent++;
                    call_step_advance_save();
                    ptr = dial_digit_buf;
                    cont = 1;
                    flags = 0x0210;
                } else {
                    call_release();
                    cont = 0;
                }
            } else if (r == 5) {
                call_release();
                cont = 0;
            } else if (r == 0xff) {
                event_need_more();
                cont = 0;
            } else {
                cont = 0;
            }
        } else {
            cont = 0;
        }
    } while (cont);
}

uint16_t call_state_machine(uint16_t key)
{
    uint8_t  la;

    if ((event_grp23.w & 1) && ui_dial_flag012_test() && call_state == 0x64 &&
        !(periph_txq_option_flags & 0x10) && call_key_buf_wr_ptr < &call_key_buf[29]) {
        *call_key_buf_wr_ptr++ = key;
        task_signal(TASK_CALL_STATE_EVENT, 0x10);
    }
    if ((event_grp23.w & 2) && (line_records.rows[key][0x37] & 8) && craft_session_active == 0) {
        if (rec_b2d6_hdr.w == 0 && rec_b2d8_hdr.w == 0)
            cdr_open_record_stage();
        call_route_buffers_init();
        if (call_aux_stage_flags & 1)
            call_state = 3;
        if (call_line_rec_plain_test(key) == 0) {
            speech_prompt_reset_on_wait();
            call_mode_9465 = (call_mode_9465 & 0xf0) | 2;
            call_state = 0;
            call_line_slot_select_start(2, key);
        } else
            context_push(TASK_UI_CALL_SCREEN, 6, 0);
    }
    if ((event_grp0.b.line_call_status_flags & 0x40) && swipe_rx_status_code)
        call_phase_set1_clear_tasks();
    if (event_grp0.b.line_call_status_flags & 0x20) {
        call_state_enter_3_sig_task();
        task_signal(TASK_CALL_UI_EVENTS, 0x1000);
    }
    if ((event_grp23.w & 0x2000) && (call_flags_9540 & 1)) {
        call_phase = 0x10;
        task_signal(TASK_CALL_UI_EVENTS, 0x1000);
    }
    if (event_grp23.w & 0x4000) {
        call_record_setup();
        if (call_state == 1 || call_state == 2 || call_state == 3)
            call_setup_compare(8);
        task_signal(TASK_CALL_UI_EVENTS, 0x1000);
    }
    if ((event_grp23.w & 0x4000) && call_state != 2 && (call_hold_pending_flag & 1)) {
        call_state = 0x13;
        call_pin_digits_remaining = 4;
        call_hold_pending_flag &= 0xfe;
        if (!ui_dial_flag0_test())
            periph_txq_put_char(0x2e);
        task_signal(TASK_UI_CALL_SCREEN, 0x20);
    }
    if (event_grp23.w & 0x800) {
        if (call_state == 0x64)
            call_phase_epilogue();
        else if (craft_session_active == 1) {
            call_state_post_disp();
            ui_event_handler(4, 0);
        } else
            call_event_dispatch_switch(1);
    }
    if ((dial_pack_state_9582 == 2 && line_sub == 9 && call_state != 0x13) ||
        (dial_pack_state_9582 == 2 && !(dial_pack_flags_9586 & 8) && !(rec33_table.rows[coin_class_idx][0x1b] & 1) &&
         call_coin_route_pending != 0 && call_state != 0x13)) {
        if (event_grp23.w & 0x2000)
            call_state = 4;
        if (event_grp0.b.ctl_events & 8)
            task_signal(TASK_CALL_STATE, 0x2000);
    }
    if (dial_valid_flag_9476 != 9 && ((dial_class_flags_942c & 2) || (call_mode_sel_code == 0xff && !(call_flags_a & 8))) &&
        (event_grp0.b.ctl_events & 4) && call_state != 5 &&
        (!(call_flags_9466 & 0x40) || (call_state != 0x64 && call_state != 0x13)))
        task_signal_grp(TASK_UI_CALL_SCREEN, 0x100);
    switch (call_state) {
    case 0:
        if (event_grp23.w & 0x100) {
            task_signal_grp(TASK_UI_CALL_SCREEN, 0x20);
            call_state = 0xf;
            if (!(call_dial_flags_aab9 & 4))
                portc3_release_seq();
        }
        break;
    case 1:
        call_state_1_handler(key);
        break;
    case 2:
        call_state_2_handler(key);
        break;
    case 3:
        if (event_grp23.w & 0x4000)
            call_release();
        break;
    case 4:
        call_state_4_handler();
        break;
    case 5:
        if (((event_grp23.w & 1) || (event_grp0.b.ctl_events & 4)) && swipe_active_flag != 1) {
            if (ui_dial_flag0_test())
                ui_event_handler(0x10, 0);
            dial_number_validate(&key);
        }
        if ((event_grp23.w & 0x4000) || ((event_grp23.w & 0x2000) && (call_flags_9540 & 1))) {
            call_flags_a &= 0x7f;
            task_clear_flags(TASK_CALL_STATE, 3);
            ui_prompt_mode_flags &= 0xfffe;
            if (call_mode_sel_code == 0)
                call_mode_sel_code = 0xff;
            call_release();
        }
        break;
    case 6:
        call_state_6_handler();
        break;
    case 7:
        call_state_7_handler(key);
        break;
    case 8:
        if (event_grp0.b.line_call_status_flags & 2)
            call_state_8_handler(key);
        break;
    case 22:
        call_msg_display_fsm();
        break;
    case 9:
        call_dial_driver(key);
        break;
    case 11:
        call_alt_dial(key);
        break;
    case 12:
        break;
    case 26:
        call_state_auto_dial_hdlr();
        break;
    case 13:
        call_state_0d_handler();
        break;
    case 14:
        break;
    case 100:
        if (call_dial_confirm_check())
            call_msg_display_poll();
        call_state_key_noop(key);
        if ((call_flags_9466 & 0x40) && (event_grp0.b.ctl_events & 4)) {
            task_signal(TASK_RATE_MSG, 0x10);
            if (ui_dial_flag0_test())
                call_timer_start_task_26();
        }
        break;
    case 15:
        if (event_grp23.w & 0x200) {
            task_signal_grp(TASK_UI_CALL_SCREEN, 0x40);
            call_state = 0;
        }
        break;
    case 16:
        if (event_grp0.b.line_call_status_flags & 2) {
            if (call_cfg_flag_aab8 != 0)
                task_set_flags_cur(4, 0x19);
            else
                call_proceed_tone_notify();
        }
        if (event_grp0.b.ctl_events & 8) {
            periph_txq_put_char(0x27);
            la = 0x1c;
            periph_txq_put_byte_flag10(la);
            periph_txq_put_char(0x26);
            call_proceed_tone_notify();
        }
        break;
    case 17:
        break;
    case 18:
        if (event_grp0.b.ctl_events & 1) {
            if (dla_handoff_flags & 2)
                task_set_flags(TASK_CALL_STATE, 1, 0x1f4);
            else {
                if (ram_u8_9804 == 0x80)
                    ram_u8_9804 = 0;
                if (craft_session_active == 0) {
                    call_state = 1;
                    call_event_dispatch_switch(1);
                } else {
                    call_state = 0;
                    call_reset_to_idle();
                }
            }
        }
        break;
    case 19:
        call_pin_entry_handler(key);
        break;
    case 20:
        if (event_grp0.b.ctl_events & 2) {
            call_hold_pending_flag |= 2;
            call_state = call_state_next_code;
            call_state_next_code = 0x13;
            task_signal_grp(TASK_UI_CALL_SCREEN, 0x80);
            cdr_pin_digits_rec.raw[0] = 0xee;
            cdr_pin_digits_rec.raw[1] = 0xee;
            packed_digits_append_bcd(cdr_pin_digits_rec.raw, pin_buf, 4);
        }
        if ((dial_pack_state_9582 == 2 && line_sub == 9) ||
            (dial_pack_state_9582 == 2 && !(dial_pack_flags_9586 & 8) && !(rec33_table.rows[coin_class_idx][0x1b] & 1) && call_coin_route_pending != 0))
            coin_accept();
        else if (call_state == 4)
            coin_hook_return();
        else if (call_state > 1 && call_state < 0x14 && line_sub != 9)
            call_release();
        else if (call_state == 1 || call_state == 2 || call_state == 3)
            call_setup_compare(8);
        break;
    case 21:
        if (event_grp23.w & 1) {
            if (key == 0xa) {
                ui_screen_id = ui_screen_prev;
                call_state = call_state_next_code;
                task_clear_flags(TASK_CALL_STATE, 2);
                if (call_coin_route_pending)
                    call_setup_type_cls_resolve();
                else
                    call_dial_route_start(1);
            }
        } else if (event_grp0.b.ctl_events & 2) {
            ram_u8_9459 &= 0xf0;
            ui_screen_id = ui_screen_prev;
            call_state = call_state_next_code;
            task_clear_flags(TASK_CALL_STATE, 2);
            if (call_coin_route_pending)
                call_setup_type_cls_resolve();
            else
                call_dial_route_start(0);
        }
        break;
    default:
        error_report(0x53);
        error_report(0x1c28);
        break;
    }
    return 0;
}

uint8_t call_dial_pack_entry_check(void)
{
    uint8_t r = 0;
    if ((call_class_a.status == 1 && (call_class_a.flags & 0x80) && (call_class_a.flags & 1))
     || (!(dial_pack_flags_9586 & 8) && dial_pack_state_9582 == 2 && call_coin_route_pending)
     || (call_line_rec_in_use
         && (*(uint8_t *)(RA_line_records + (uint16_t)ui_call_screen_tab_index * 0x39) & 1)
         && (*(uint8_t *)(RA_line_records + (uint16_t)ui_call_screen_tab_index * 0x39) & 0x80)))
        r = 1;
    return r;
}

uint8_t call_type_is_special(uint8_t t)
{
    return (t == 0x63 || t == 0x83 || t == 0xa3 || t == 0x93 || t == 0xb3) ? 1 : 0;   /* 2.12 adds 0x93 */
}

uint8_t call_type_gate(void)
{
    return (!((call_flags_a & 8) && call_mode_sel_code == 0xff && call_type_gate_flag == 0 && (call_class_a.type & 0x0f) == 8) &&
            dial_pack_state_9582 == 2 && !(call_flags_9540 & 2) &&
            ((!(dial_pack_flags_9586 & 8) && (call_mode_flags_9464 & 0x20)) || call_coin_route_pending || line_sub == 9) &&
            (call_class_a.type & 0x0f) != 7 && !(call_flags_a & 1) && !call_route_auto_entry()) ? 1 : 0;   /* 2.12: + flags bit0, 57:6cc9 */
}

void call_state_2_handler(uint16_t key)
{
    if ((event_grp23.w & 1) && !(call_flags_9466 & 4)) {
        if (ui_dial_flag0_test() == 0) {
            context_push(TASK_UI_CALL_SCREEN, 1, 0);
            call_step_table_run_P2a(0x120, (uint8_t *)&key);
        }
    } else {
        if (event_grp23.w & 2) {
            if (call_line_rec_plain_test(key) == 0) {
                task_signal_grp(TASK_UI_CALL_SCREEN, 0x10);
                return;
            }
            context_push(TASK_UI_CALL_SCREEN, 6, 0);
        }
        if (event_grp23.w & 8) {
            if ((call_class_a.type & 0xf) == 8)
                call_state_step(3);
            else
                call_state_step(0);
        }
        if (event_grp0.b.ctl_events & 1)
            call_step_table_run_P2a(1, 0);
    }
}

void call_state_4_handler(void)
{
    if (call_hold_pending_flag & 1) {
        call_state = 0x13;
        call_pin_digits_remaining = 4;
        call_hold_pending_flag &= 0xfe;
        if (!ui_dial_flag0_test())
            periph_txq_put_char(0x2e);
        task_signal(TASK_UI_CALL_SCREEN, 0x20);
    } else {
        if ((event_grp23.w & 0x2000) && dial_pack_state_9582 == 2 && line_sub == 9)
            coin_accept();
        if ((event_grp23.w & 0x2000) && dial_pack_state_9582 == 2 && !(dial_pack_flags_9586 & 8) &&
            !(rec33_table.rows[coin_class_idx][0x1b] & 1) && call_coin_route_pending != 0)
            coin_accept();
    }
    if (event_grp0.b.line_call_status_flags & 0x60)
        task_clear_flags(TASK_CALL_STATE, 1);
    if ((event_grp0.b.line_call_status_flags & 0x20) && call_setup_dialed_number())
        call_mode_set_bit2_dispatch();
    if ((event_grp23.w & 0x2000) && (call_flags_9540 & 1) && call_setup_dialed_number()) {
    }
    if ((event_grp23.w & 0x4000) && line_sub != 9)
        coin_hook_return();
    if (event_grp23.w & 0x1000) {
        call_state = 0x11;
        return;
    }
    if (event_grp23.w & 8) {
        if (lrec_cur_id_if_source_is_1() && call_type_is_special(call_class_a.type) && (call_class_a.type & 0xf) != 7 &&
            dial_class_variant == 0 && (dial_option_flags_aab6 & 0x20))
            call_state_step(0);
        else
            call_state_step(1);
    }
    if (event_grp0.b.ctl_events & 1)
        call_state_step(0);
}

void call_seize_enter_state_8(void)
{
    speech_prompt_state_reset();
    task_signal(TASK_RELAY_SEQ_A, 1);
    task_or_byte6(TASK_CALL_STATE, 2);
    call_state = 8;
}

void call_proceed_tone_notify(void)
{
    call_tone(1);
    context_push(TASK_UI_CALL_SCREEN, 0x400, 0);
}

void call_pin_entry_handler(uint16_t key)
{
    call_hold_pending_flag &= 0xfd;
    if (event_grp0.b.ctl_events & 2) {
        task_set_flags(TASK_CALL_STATE, 2, 0x32);
        call_state = 0x14;
        pin_buf[4 - call_pin_digits_remaining] = 0;
        call_pin_digits_remaining = 4;
        return;
    }
    if (key == 0xb)
        return;
    if (key == 0xc)
        return;
    pin_buf[4 - call_pin_digits_remaining] = key;
    if (call_pin_digits_remaining != 0) {
        if (event_grp23.w & 1) {
            if (call_pin_digits_remaining == 1)
                task_clear_flags(TASK_CALL_STATE, 2);
            context_push(TASK_UI_CALL_SCREEN, 1, 0);
            call_pin_digits_remaining--;
        }
    }
    if (dial_pack_flags_9586 & 0x20) {
        if (call_pin_digits_remaining == 0) {
            task_set_flags(TASK_CALL_STATE, 2, 0x32);
            call_pin_digits_remaining = 4;
            call_state = 0x14;
        }
    } else if (ram_u8_9459 & 0x10) {
        if (call_pin_digits_remaining == 0) {
            task_set_flags(TASK_CALL_STATE, 2, 0x32);
            call_pin_digits_remaining = 4;
            call_state = 0x14;
        } else if (call_pin_digits_remaining == 1)
            task_set_flags(TASK_CALL_STATE, 2, dialstr_task_timeout);
    }
}

void call_state_8_handler(uint16_t key)
{
    periph_txq_put_char(0x2b);
    if (call_type_gate() && !call_dial_confirm_check()) {
        call_state = 0x16;
        task_signal(TASK_UI_CALL_SCREEN, 0x1000);
        call_msg_digit_buf.call_msg_display_state = 0;
        call_msg_entry_idx = 0;
        periph_txq_put_char(0x2d);
        call_msg_display_fsm();
        return;
    }
    if ((call_class_a.status == 1 && (call_class_a.flags & 0x80) && (call_class_a.flags & 1)) ||
        (!(dial_pack_flags_9586 & 8) && dial_pack_state_9582 == 2 && call_coin_route_pending != 0) ||
        (call_line_rec_in_use != 0 && (line_records.rows[ui_call_screen_tab_index][0] & 1) &&
         (line_records.rows[ui_call_screen_tab_index][0] & 0x80))) {
        if (call_dial_driver(key) == 0) {
            call_proceed_tone_notify();
            if (call_class_a.status == 1 && (call_class_a.flags & 0x80)) {
                call_state = 9;
                call_tone(4);
            } else if ((call_route_hdr.dial_byte_9444 & 4) ||
                       ((call_flags_9466 & 4) && (line_records.rows[ui_call_screen_tab_index][0] & 0x20)))
                periph_txq_put_char(0x2e);
        } else {
            call_state = 9;
            call_tone(4);
        }
    } else if (call_0d_enable_check())
        call_state_0d_enter();
    else if (call_route_auto_entry())
        call_proceed_tone_notify();
    else if (call_alt_dial(key) == 0) {
        if (ui_dial_flag0_test() && (call_class_a.flags & 1) && (call_class_a.type & 0x0f) == 9)
            alt_dial_finish_to_state_64();
        else {
            call_proceed_tone_notify();
            if ((call_route_hdr.dial_byte_9444 & 4) ||
                ((call_flags_9466 & 4) && (line_records.rows[ui_call_screen_tab_index][0] & 0x20)))
                periph_txq_put_char(0x2e);
        }
    } else {
        call_state = 0xb;
        call_tone(4);
    }
}

void call_state_7_handler(uint16_t key)
{
    uint8_t lb;
    if (event_grp0.w & 0x10) {
        if (!(call_flags_9466 & 4) || !(line_records.rows[ui_call_screen_tab_index][0] & 1))
            context_push(TASK_UI_CALL_SCREEN, 0x200, 0);
        if ((dial_class_flags_942c & 2) || (call_mode_sel_code == 0xff && !(call_flags_a & 8)))
            task_set_flags(TASK_CALL_STATE, 3, 0xc8);
    }
    if (event_grp0.w & 0x40) {
        if (call_dial_pack_entry_check()) {
            if (dial_pack_state_9582 != 2 || call_class_a.status != 1 || !(call_flags_a & 1) || (call_class_a.flags & 0x80))
                call_flags_9466 |= 0x40;
            if (call_class_a.status == 1 && (call_class_a.flags & 0x80))
                goto L7336;
            if (call_line_rec_in_use != 0 && (line_records.rows[ui_call_screen_tab_index][0] & 1) &&
                (line_records.rows[ui_call_screen_tab_index][0] & 0x80)) {
L7336:
                if (call_coin_route_pending == 0 || (rec33_table.rows[coin_class_idx][0x1b] & 1)) {
                    call_route_fetch(&lb, dial_matched_entry_idx);
                    if (call_flags_9466 & 4)
                        call_mode_sel_code = line_records.rows[ui_call_screen_tab_index][2];
                    else
                        call_mode_sel_code = lb;
                    call_class_table_lookup(call_mode_sel_code);
                }
                call_mode_busy_flag = 1;
            }
            if (call_dial_driver(key) == 0)
                call_seize_enter_state_8();
            else
                call_state = 9;
        } else {
            if (call_alt_dial(key) == 0)
                call_seize_enter_state_8();
            else
                call_state = 0xb;
        }
    }
    if (event_grp0.w & 0x20)
        ui_event_handler(4, 0);
}

void call_state_6_handler(void)
{
    if (event_grp23.w & 0x10) {
        task_clear_flags(TASK_CALL_STATE, 1);
        ui_call_screen_state = 3;
        call_setup_compare(0x40);
    } else if ((event_grp0.b.ctl_events & 1) || (event_grp23.w & 0x20)) {
        ui_call_screen_state = 2;
        if (event_grp0.b.ctl_events & 1) {
            dla_handoff_try_complete(0xb);
            line_event_notify(0xa);
        } else {
            task_clear_flags(TASK_CALL_STATE, 1);
            line_event_notify(9);
        }
        call_msg_flags |= 0x40;
        if (!(ui_cardslot_flags.b.lo & 1) || (dial_pack_flags_9586 & 4))
            ui_event_handler(4, 0);
        else if (call_phase == 0x10)
            task_signal(TASK_CALL_UI_EVENTS, 0x400);
        else if (call_dial_flags_aab9 & 0x40)
            task_signal(TASK_CALL_UI_EVENTS, 0x400);
        else
            call_state_step(1);
    } else {
        if (event_grp23.w & 0x400)
            context_push(TASK_UI_CALL_SCREEN, 0x1000, 0);
        if ((event_grp23.w & 0x2000) && (call_flags_9540 & 1))
            call_gate_dispatch_check(1);
        if (event_grp23.w & 8) {
            if (call_phase == 0x10) {
                if (call_type_is_special(call_class_a.type) && (dial_option_flags_aab6 & 0x20))
                    call_state_step(0);
                else
                    call_state_step(1);
            } else if ((call_class_a.type & 0xf) == 8)
                call_state_step(3);
            else
                call_state_step(0);
        }
    }
}

void call_state_1_handler(uint16_t key)
{
    uint8_t buf[0x34];

    memset(buf, 0, 0x34);
    if (event_grp23.w & 1) {
        if (ram_u8_bf29)
            speech_prompt_reset_on_wait();
        if (rec_b2d6_hdr.w == 0 && rec_b2d8_hdr.w == 0)
            cdr_open_record_stage();
        call_route_buffers_init();
        call_mode_9465 = (call_mode_9465 & 0xf0) | 2;
        call_route_hdr.call_state_9445 = 0x2f;
        context_push(TASK_UI_CALL_SCREEN, 1, 0);
        call_state = 2;
        periph_txq_put_char(0x41);
        call_msg_digit_buf.call_route_step_idx = 0;
        if (ram_u8_bf29 == 0 && (ui_dial_flag0_test() || key == 0xc)) {
            dial_digit_buf[0] = dial_digit_buf[1] = 0xc;
            dial_digit_buf[2] = 0;
            call_step_table_run_P2a(0x10, dial_digit_buf);
        } else
            call_step_table_run_P2a(0x120, (uint8_t *)&key);
    }
    if (event_grp23.w & 2) {
        if (rec_b2d6_hdr.w == 0 && rec_b2d8_hdr.w == 0)
            cdr_open_record_stage();
        call_route_buffers_init();
        task_signal_grp(TASK_UI_CALL_SCREEN, 0x10);
        nibble_unpack(line_records.rows[key] + 3, buf, 0x10);
        if (buf[0] == 0xc && buf[1] == 0xc && (periph_txq_option_flags & 1)) {
            call_mode_9465 = (call_mode_9465 & 0xf0) | 2;
            call_route_hdr.call_state_9445 = 0x2f;
            call_state = 2;
            periph_txq_put_char(0x41);
            if (call_phase != 3) {
                aux_dev_reset_list(0);
                if (call_aux_stage_flags & 1)
                    call_state = 3;
            } else
                event_need_more();
            ui_dial_flags |= 1;
            aux_dev_reset_list(0);
            if (call_aux_stage_flags & 1)
                call_state = 3;
            return;
        }
        if (call_line_rec_plain_test(key) == 0) {
            speech_prompt_reset_on_wait();
            call_mode_9465 = (call_mode_9465 & 0xf0) | 2;
            call_state = 2;
            periph_txq_put_char(0x41);
            call_line_slot_select_start(2, key);
        } else {
            context_push(TASK_UI_CALL_SCREEN, 6, 0);
        }
    }
    if (((event_grp0.b.line_call_status_flags & 0x40) && swipe_rx_status_code) || (event_grp0.b.line_call_status_flags & 0x20)) {
        if (rec_b2d6_hdr.w == 0 && rec_b2d8_hdr.w == 0)
            cdr_open_record_stage();
    }
}

/* ---- CONST-pool tables owned by this module (resident CONST segment; pool order = link order of the owners) */
#pragma SEG(DATA,CONST)
#pragma SEG(CONST,CONST)
/* ==================================================================================================================
 * @section TAIL 2a  2ead-2ebc  tail table(s) of the module holding call_step_table_run_P2a (window 2a); 2.11 owner CALSTEP
 * ================================================================================================================== */
/* 2ead-2ebc (16 B) call-route step table {kind, handler} (2a call_step_table_run_P2a; coin_hook_return tests an entry's kind); 2.11 31e8 */
const struct step_ent step_tab[4] = {
    { 0x0000, (uint8_t (*)(uint16_t, uint8_t *))dialstr_check_and_flag },
    { 0x0001, (uint8_t (*)(uint16_t, uint8_t *))dialstr_input_event_decode },
    { 0x0002, (uint8_t (*)(uint16_t, uint8_t *))dialstr_input_event_encode },
    { 0x0003, (uint8_t (*)(uint16_t, uint8_t *))dialstr_stack_top_check }
};
#pragma SEG(DATA,DATA)
