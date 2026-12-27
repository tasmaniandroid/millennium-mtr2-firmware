/* CALACT.C -- Call release, carrier-code resolve, enter-active and state 3/11 entry.
 * 9 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_call_release
	.public	_call_enter_state_3_or_11
	.public	_call_setup_commit_and_route
#endasm

#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void call_mode_set_bit2_dispatch();
extern void call_dial_buffer_assemble();
extern uint8_t call_class_table_scan(uint16_t v);
extern void call_dial_rec_flags_build();
extern void packed_digits_append_bcd(void *dst, const void *src, uint16_t n);
extern uint8_t call_mode_9465_select();
extern void call_setup_type_cls_resolve();
extern uint8_t call_enter_state3_943f_bit1();
void call_dial_start_dispatch(void);
extern void call_commit_dialed_number(void);
void call_dial_compare_step2(void);
extern void call_dial_set_nibble8_step0(void);
extern void call_save_dial_buf_by_type(uint8_t a);
extern void call_dial_complete_route(void);
extern uint8_t call_cfg_flag_by_coinbox(void);
extern uint8_t call_alloc_wrapper();
void call_class_prefix_redecode(void);
extern uint8_t call_forced_idle_signal();
extern void call_phase_update_by_event(uint8_t *a, const uint8_t *b, uint8_t n);
extern uint8_t call_dial_confirm_check();

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "ALMLOG.H"
#include "AUXCRKEY.H"
#include "AUXSTAGE.H"
#include "CALACT.H"
#include "CALALLOC.H"
#include "CALEVENT.H"
#include "CALFRIDL.H"
#include "CALMODCH.H"
#include "CALSTATE.H"
#include "CALTONE.H"
#include "CALTYPE.H"
#include "DLAHAND.H"
#include "KIPC.H"
#include "LINEND.H"
#include "LINFLAGS.H"
#include "LRCSTATE.H"
#include "PERTXQ.H"
#include "RATTARIF.H"
#include "UIMODE.H"
/* prototypes from CALCLTBL.H, CALDIAL.H, CALPHNRM.H, DIAVALID.H, DIGPACK.H, FARFETCH.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void call_dial_compare_step2(void);
extern void call_dial_start_dispatch(void);
extern uint8_t call_rate_not2_or_flag_chk(void);
extern void call_record_setup(void);

#include <STRING.H>

/* ---- functions this module calls ---- */

extern void dial_class_match_route(uint8_t *a, const uint8_t *b);
extern void entry_fetch(uint8_t *buf, uint16_t v);

/* ---- functions defined in this module ---- */
void call_release(void);
void call_carrier_code_resolve(void);
void call_enter_active(void);
void call_27_release_route_select(void);
void call_27_release_pre_route(void);
void call_enter_state_3_or_11(void);
void call_route_dispatch(void);
void call_27_route_by_rate_mode(void);
void call_setup_commit_and_route(void);

void call_release(void)
{

    if (call_hold_pending_flag & 1) {
        call_state = 0x13;
        call_pin_digits_remaining = 4;
        call_hold_pending_flag &= 0xfe;
        if (!ui_dial_flag0_test())
            periph_txq_put_char(0x2e);
        task_signal(TASK_UI_CALL_SCREEN, 0x20);
        return;
    }
    periph_txq_put_char(0x2d);                      /* 43f0(0x2d) */
    call_dial_rec_flags_build();                   /* veneer 3c58 */

    if (ui_dial_flag0_test() && !(ui_dial_flags & 0x0400)) {
        if (((call_class_a.type & 0x0f) == 9 || (call_class_a.type & 0x0f) == 8 ||
             (call_class_a.flags & 0x80)) && aux_dev_capture_threshold_a != 0) {
            ui_dial_flags |= 0x0200;
            if ((call_class_a.type & 0x0f) == 8)
                ui_dial_flags |= 0x0010;
            ui_dial_flags &= (uint16_t)~0x1000;
            call_aux_stage = 3;
            return;
        }
        ui_dial_flags |= 0x0400;                        /* 687e */
        ui_dial_flags &= (uint16_t)~0x1000;
    }

    if (ui_dial_flag0_test() && !call_enter_state3_943f_bit1())
        return;
    if (call_input_mode == 4 && !call_forced_idle_signal())
        return;
    line_event_notify(1);                               /* 3e26 */

    if (call_flags_a & 8) {
        if (call_mode_sel_code == 0xff ||
            (call_mode_sel_code != 0xff && call_coin_route_pending == 0 && dial_class_enable_flag == 0 &&
             !(dial_pack_flags_9586 & 8)))
            call_carrier_code_resolve();                        /* call 69d2 */
    }

    if ((call_flags_a & 8) && call_class_a.status != 1 && !(call_flags_9466 & 4) &&
        call_line_rec_in_use == 0)
        call_class_prefix_redecode();              /* 2.11 call_27_77a8 */

    if (call_class_a.status == 1 && (call_class_a.flags & 1))
        call_mode_flags_9464 &= 0xef;
    dial_valid_flag_9476 = 0;
    call_mode_busy_flag = 0;

    if (dial_pack_state_9582 == 2 && !(dial_pack_flags_9586 & 8) &&
        !(rec33_table.rows[coin_class_idx][0x1b] & 1) && call_coin_route_pending != 0) {
        call_dial_set_nibble8_step0();                            /* 7072 */
    } else if (ui_dial_flag0_test() && (call_class_a.type & 0x0f) == 9 && (call_class_a.flags & 1) &&
               !(call_class_a.flags & 0x80) && call_class_a.b3 != 0xff)
        call_class_a.flags &= 0xfe;

    if ((call_class_a.status == 1 && (call_class_a.type & 0x0f) != 0x0b && (call_class_a.flags & 1)) ||
        ((call_flags_9466 & 4) && (line_records.rows[ui_call_screen_tab_index][0] & 1)))
        call_enter_active();                            /* 6a99 */
    else
        call_27_release_route_select();                 /* 6b16 */

    if (((call_class_a.w4 & 8) && call_class_a.status == 1) ||
        ((call_flags_9466 & 4) && (line_records.rows[ui_call_screen_tab_index][0x37] & 2)))
        call_msg_digit_buf.cdr_rec_valid_flag = 1;
}

void call_carrier_code_resolve(void)
{
    memset(&carrier_code_nibbles, 0xee, 2);
    if (call_dial_record_type_flag == 1)
        packed_digits_append_bcd(RA_carrier_code_nibbles, (RA_dial_digit_buf + 3), 4);
    else
        packed_digits_append_bcd(RA_carrier_code_nibbles, (RA_dial_digit_buf + 2), 3);
    call_mode_sel_code = call_class_table_scan(carrier_code_nibbles.w);
    call_route_index_sel = call_mode_sel_code;
    if ((call_class_a.type & 0x0f) != 8 && (call_class_a.type & 0x0f) != 7) {
        if (call_mode_sel_code == 0xff) {
            call_class_a.type = (call_class_a.type & 0xf0) | 0x0b;
        } else {
            call_mode_sel_code = 0xff;
            dial_class_flags_942c = 0;
        }
    } else {
        if ((dial_pack_flags_9586 & 8) || ui_mode_phase_request == 3) {
            if ((call_class_a.type & 0x0f) == 8) {
                if (call_mode_sel_code == 0xff) {
                    call_class_a.type = (call_class_a.type & 0xf0) | 0x0b;
                    call_class_a.flags = 0;
                    call_class_a.status = 0;
                } else {
                    call_mode_sel_code = 0xff;
                    dial_class_flags_942c = 0;
                }
            }
        }
    }
    if (dial_pack_state_9582 == 2)
        call_record_setup();
}

void call_enter_active(void)
{
    uint8_t buf[17];
    entry_fetch(buf, dial_matched_entry_idx);
    if (call_class_a.status == 1 && (buf[0] & 0x80))
        call_flags_9466 |= 0x40;
    call_flags_a |= 0x11;
    call_mode_flags_9464 &= 0xef;
    call_setup_compare(0x20);
    if (dial_pack_state_9582 == 2 && line_sub == 9) {
        dial_valid_flag_9476 = 1;
        call_class_a.type = (call_class_a.type & 0xf0) | 8;
    }
    if (call_hold_pending_flag & 1)
        call_state = 0x13;
    else
        call_state_step(0);
}

void call_27_release_route_select(void)
{
    uint8_t t;
    if ((call_class_a.type & 0x0f) == 0x0b) {
        call_dial_buffer_assemble();
        if ((t = call_route_hdr.call_state_9445 & 0x0f) != 0x0b) {
            call_mode_flags_9464 &= 0xef;
            memcpy(dial_digit_buf, dial_class_entry_buf, 0x34);
            memcpy(&call_class_a, &call_route_hdr, 8);
            if (t == 8) {
                call_mode_flags_9464 |= 0x20;
                if (dial_pack_state_9582 == 2 && !(dial_pack_flags_9586 & 8))
                    call_27_release_pre_route();
                else
                    call_enter_state_3_or_11();
            } else {
                call_mode_flags_9464 &= 0xdf;
                if (call_route_hdr.raw_0[0] == 1 && (call_route_hdr.dial_byte_9444 & 1))
                    call_enter_active();
                else if ((call_phase == 3 && call_commit_flag) || call_phase == 0x10 ||
                         (dial_pack_state_9582 == 2 && ((dial_pack_flags_9586 & 8) ||
                          (!(dial_pack_flags_9586 & 0x80) && cdr_list_ring.f.stored.s < cdr_list_ring.f.capacity.s))))
                    call_27_release_pre_route();
                else
                    call_enter_state_3_or_11();
            }
        } else
            call_enter_state_3_or_11();
    } else if (!((call_class_a.type & 0x0f) == 0x0b || (dial_pack_state_9582 == 2 && line_sub == 9)) ||
        ((call_class_a.flags & 0x40) != 0 && (dial_pack_state_9582 != 2 || call_phase == 3)))
        call_27_release_pre_route();
    else
        call_enter_state_3_or_11();
}

void call_27_release_pre_route(void)
{
    call_dial_buffer_assemble();
    if (call_mode_flags_9464 & 0x10) {
        call_route_hdr.dial_state_clear_flag = 0;
        dial_class_match_route(RA_dial_class_entry_buf, RA_call_route_hdr);
        if (((uint8_t *)&call_route_hdr)[0] == 1 && (call_route_hdr.call_state_9445 & 0x0f) == 0x0b)
            call_mode_flags_9464 &= 0xef;
    }
    call_flags_a |= 0x10;
    if (!(call_mode_flags_9464 & 0x10) && (call_mode_flags_9464 & 0x20)) {
        if ((call_class_a.type & 0x0f) == 8) {
            dial_valid_flag_9476 = 1;
            if (call_phase == 0x10 || call_phase == 3 ||
                (dial_pack_state_9582 == 2 && (dial_pack_flags_9586 & 8))) {
                task_signal(TASK_UI_CALL_SCREEN, 0x18);
                call_state = 3;
                return;
            }
            if (!call_mode_9465_select()) {
                task_signal(TASK_UI_CALL_SCREEN, 0x18);
                call_state = 3;
                return;
            }
            if (!(call_flags_a & 8) && dial_class_enable_flag == 0 && dial_class_variant != 2 &&
                !(call_mode_flags_9464 & 2))
                call_save_dial_buf_by_type(1);
        } else
            call_flags_a |= 1;
        call_setup_compare(0x20);
        call_state_step(0);
    } else {
        call_route_dispatch();
    }
}

void call_enter_state_3_or_11(void)
{
    call_mode_9465 = (call_mode_9465 & 0xf0) | 0x0b;
    if (call_class_a.flags & 0x40) {
        ui_post_result_to_task10(0);
        dla_handoff_try_idle_check(1);
        call_state = 0x11;
    } else {
        task_signal(TASK_UI_CALL_SCREEN, 0x10);
        call_state = 3;
    }
}

void call_route_dispatch(void)
{
    if ((call_mode_flags_9464 & 0x10) && ((uint8_t *)&call_route_hdr)[0] == 1) {
        if (((ui_prompt_mode_flags & 1) || lrec_cur_id_if_source_is_1()) && !(call_route_hdr.dial_byte_9444 & 1) && call_commit_flag)
            memcpy((uint8_t *)&call_class_a, (uint8_t *)&call_route_hdr, 8);
        if (call_route_hdr.dial_byte_9444 & 1) {
            memcpy((uint8_t *)&call_class_a, (uint8_t *)&call_route_hdr, 8);
            call_flags_a |= 1;
            call_setup_compare(0x20);
            call_state_step(3);
            return;
        }
    }
    if (call_mode_9465_select() == 0) {
        task_signal(TASK_UI_CALL_SCREEN, 0x18);
        call_state = 3;
    } else if (!(ui_prompt_mode_flags & 2) && call_class_a.status != 1 && rate_elt_cur_is_free()) {
        call_commit_dialed_number();
        if (call_mode_flags_9464 & 0x20) {
            memcpy(dial_digit_buf, dial_class_entry_buf, 0x34);
            memcpy(&call_class_a, &call_route_hdr, 8);
            call_mode_flags_9464 &= 0xdf;
        }
        call_enter_active();
    } else if (call_phase == 1 && dial_pack_state_9582 == 2) {
        if ((call_flags_a & 8) && call_alloc_wrapper())
            return;
        if (dial_pack_flags_9586 & 8)
            call_setup_commit_and_route();
        else
            call_27_route_by_rate_mode();
    } else {
        call_dial_start_dispatch();
    }
}

void call_27_route_by_rate_mode(void)
{
    call_record_setup();
    if (call_coin_route_pending) {
        if (rec33_table.rows[coin_class_idx][0x1b] & 1) {
            call_mode_clear_bit2_revert();
            if (call_dial_confirm_check())
                call_dial_confirm_enter();
            else
                call_setup_type_cls_resolve();
        }
    } else if ((dial_option_flags_aab6 & 1) && (call_class_a.type & 0x0f) == 8 && dial_class_variant == 2) {
        call_class_a.type = (call_class_a.type & 0xf0) | 8;
        call_mode_clear_bit2_revert();
        call_dial_compare_step2();
    } else if (call_rate_not2_or_flag_chk()) {
        call_dial_complete_route();
    } else if ((dial_option_flags_aab6 & 1) && dial_class_variant == 2) {
        if (!(call_mode_flags_9464 & 2))
            call_save_dial_buf_by_type(1);
        call_mode_clear_bit2_revert();
        call_dial_compare_step2();
    } else {
        call_setup_commit_and_route();
    }
}

void call_setup_commit_and_route(void)
{
    if (cdr_list_ring.f.stored.s >= cdr_list_ring.f.capacity.s) {
        task_signal_grp(TASK_UI_CALL_SCREEN, 0x8000);
        call_state = 0x11;
        return;
    }
    call_flags_a |= 2;
    call_commit_dialed_number();
    call_phase_update_by_event(&call_class_a.type, &call_class_a.status, 3);
    if ((ui_cardslot_flags.b.lo & 1) && dial_class_variant == 0
        && call_cfg_flag_by_coinbox() == 0 && !(call_flags_a & 8) && call_setup_compare(0x10) != 0) {
        if (call_dial_flags_aab9 & 0x40) {
            task_signal(TASK_CALL_UI_EVENTS, 0x400);
        } else {
            call_mode_clear_bit2_revert();
            if ((call_class_a.type & 0x0f) == 8)
                call_state_step(3);
            else
                call_state_step(0);
        }
    } else {
        call_setup_compare(0x40);
    }
    if (!(call_dial_flags_aab9 & 0x40))
        return;
    call_mode_set_bit2_dispatch();
    if (call_state == 6)
        return;
    if (!(ui_prompt_mode_flags & 4))
        return;
    call_state = 4;
}
