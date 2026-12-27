/* CALTYPE.C -- Call setup type/class resolve, dial finish/restart, coin accept.
 * 12 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void call_digits_display_loop(uint8_t *digits);
extern uint8_t digit_buf_populated_check();
extern void digit_buf_pack_if_ready();

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "CDRRECT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "ALMLOG.H"
#include "AUXDEV.H"
#include "AUXSTAGE.H"
#include "CALEVENT.H"
#include "CALROUTE.H"
#include "CALRTINI.H"
#include "CALSTATE.H"
#include "CALTONE.H"
#include "CALTYPE.H"
#include "CALWTMR.H"
#include "DIAVALID.H"
#include "DIGBPACK.H"
#include "DIGBUF.H"
#include "DIGPACK.H"
#include "DLAHAND.H"
#include "ERRCTR.H"
#include "FARFETCH.H"
#include "KIPC.H"
#include "KSCHED.H"
#include "LINCTL.H"
#include "LINFLAGS.H"
#include "PERTXQ.H"

#include <STRING.H>

/* ---- functions this module calls ---- */

extern void *_memcpy();
extern uint8_t dialstr_parse_prefix(uint8_t *p);
extern void periph_txq_put_char_alt(uint8_t code);

/* ---- functions defined in this module ---- */
void call_enter_state9_set_substate(uint8_t sub);
uint8_t dial_entry_bit7_no_aux_test(void);
void call_dial_finish(void);
void call_setup_type_cls_resolve(void);
void call_type_code_from_class(void);
void coin_accept(uint8_t arg);
void call_type_code_resolve_pub(void);
void call_dial_restart(void);
uint8_t call_dial_driver(uint8_t arg);
void call_enter_state9_prepare(void);
uint8_t call_dial_digit_append(uint16_t flags, uint8_t *s);
void dial_buf_repack_rec_to_work(void);

void call_enter_state9_set_substate(uint8_t sub)
{
    if (!(c654 & 1) && digit_buf_populated_check() && call_alt_digit_src[0])
        call_mode_busy_flag = 4;
    else
        call_mode_busy_flag = sub;
    call_state = 9;
}

/* dial_entry_bit7_no_aux_test: a dial routine between call routines -- the ROM places it here (link order kept) */

uint8_t dial_entry_bit7_no_aux_test(void)
{
    uint8_t ent[17];
    uint8_t line;

    line = 0;
    if (call_line_rec_in_use && (line_records.rows[ui_call_screen_tab_index][0] & 1))
        line = 1;
    entry_fetch(ent, dial_matched_entry_idx);
    if (((!line && call_class_a.status == 1 && (call_class_a.flags & 1) && (ent[0] & 0x80))
         || (line && (line_records.rows[ui_call_screen_tab_index][0] & 0x80))) && !(ui_dial_flags & 0x2000))
        return 1;
    return 0;
}

void call_dial_finish(void)
{
    if ((event_grp23.w & 0x80) && dial_pack_state_9582 == 0 && call_card_digits_out[0] && ui_dial_flag0_test() && (ui_dial_flags & 0x2000)) {
        if ((call_mode_flags_9464 & 1) && (call_mode_flags_9464 & 2)) {
            call_dial_restart_flag = 1;
            call_mode_flags_9464 &= 0xfe;
        } else
            call_enter_state9_prepare();
    } else if ((event_grp23.w & 0x80) && (rec33_table.rows[coin_class_idx][0x1b] & 1)) {
        if ((call_mode_flags_9464 & 1) && (call_mode_flags_9464 & 2)) {
            call_dial_restart_flag = 1;
            call_mode_flags_9464 &= 0xfe;
        } else
            call_enter_state9_prepare();
    } else
        call_enter_state9_prepare();
}

void call_setup_type_cls_resolve(void)
{
    uint8_t ent;
    uint8_t buf[17];

    ent = rec33_table.rows[coin_class_idx][0x20];
    if (call_class_a.status != 1)
        call_type_code_from_class();
    if (call_mode_flags_9464 & 2)
        call_class_a.type = 0x26;
    call_mode_9465 = call_class_a.type;
    if (rec33_table.rows[coin_class_idx][0x1b] & 1) {
        if (call_hold_pending_flag & 1)
            memcpy(dial_digit_save_buf, dial_digit_buf, 0x34);
        else
            dial_buf_repack_rec_to_work();
    }
    memset(dial_digit_buf, 0, 0x34);
    dial_digit_cursor = dial_digit_buf;
    entry_fetch(buf, ent - 1);
    nibble_unpack(buf + 4, dial_digit_cursor, 16);
    call_flags_9466 |= 0x40;
    call_setup_compare(0x20);
    periph_txq_put_char_alt(0x2d);
    call_mode_busy_flag = 1;
    call_state = 7;      /* 2.12: state 7 is set before the state step */
    call_state_step(0);
}

void call_type_code_from_class(void)
{
    switch (dial_class_variant) {
    case 0:  call_class_a.type = 0x23; break;
    case 1:  call_class_a.type = 0x24; break;
    case 2:  call_class_a.type = 0x25; break;
    default: call_class_a.type = 0x2f; break;
    }
}

/* coin_accept: a coin routine between call routines -- the ROM places it here (link order kept) */

void coin_accept(uint8_t arg)
{
    uint8_t ent;
    uint8_t buf[0x11];
    (void)arg;

    dla_handoff_try_idle_check(1);
    if (dla_handoff_status == 0) {
        call_route_buffers_init();
        if (dial_pack_state_9582 == 2 && line_sub == 9) {
            dial_class_variant = 0;
            _memcpy(dial_digit_buf, card_digit_field_11, 12);
        } else {
            ent = rec33_table.rows[call_mode_arg_942b][0x20];
            dial_digit_cursor = dial_digit_buf;
            entry_fetch(buf, (uint8_t)(ent - 1));
            nibble_unpack(buf + 4, dial_digit_cursor, 0x10);
        }
        speech_prompt_reset_on_wait();
        call_class_a.type = 8;
        sys_event_word_or_hl(0x0400);
        context_push(TASK_UI_CALL_SCREEN, 0, 0);
        periph_txq_put_char(0x41);
        if (dial_pack_state_9582 == 2 && line_sub == 9)
            dialstr_stack_top_check(0x0240, card_digit_field_11);
        else
            dialstr_stack_top_check(0x0240, dial_digit_buf);
    } else {
        task_set_flags(TASK_CALL_STATE, 4, 100);
    }
}

void call_type_code_resolve_pub(void)
{
    call_dial_rec_flags_build();
    if (call_digit_appended_flag == 1) {
        dial_class_variant = 0;
        if (call_mode_9465_select() != 0)
            call_type_code_from_class();
        else
            call_class_a.type = 0x2f;
    } else {
        call_class_a.type = 0x2f;
    }
    if (call_mode_flags_9464 & 2)
        call_class_a.type = 0x26;
    call_mode_9465 = call_class_a.type;
}

void call_dial_restart(void)
{
    p40_set_bit0_clear_bit2();
    line_poll_p41_2c_latch = 0;
    call_dial_restart_flag = 1;
    periph_txq_put_char(0x2b);
    periph_txq_put_char(0x28);
}

uint8_t call_dial_driver(uint8_t arg)
{
    uint8_t n;

    if (call_state == 7 && (call_mode_busy_flag == 0 || call_mode_busy_flag == 1))
        return 0;
    switch (call_mode_busy_flag) {
    case 0:
        return 0;
    case 1:
        c654 = 0;
        task_clear_flags(TASK_CALL_STATE, 2);
        task_clear_flags(TASK_CALL_STATE, 1);
        call_flags_9540 &= 0xbf;
        if (ui_dial_flag0_test())
            call_dial_stage_flags &= 0xfb;
        if (dial_entry_bit7_no_aux_test()) {
            task_set_flags(TASK_CALL_STATE, 3, 0x10);
            periph_txq_put_char(0x2e);
            call_mode_busy_flag = 5;
            call_state = 9;
            break;
        }
        call_dial_restart();
        aux_dev_save_num_route_try();
        if (call_dial_confirm_check()) {
            task_set_flags(TASK_CALL_STATE, 3, 0x10);
            periph_txq_put_char(0x2e);
            call_mode_busy_flag = 5;
            call_state = 9;
            break;
        }
        if (rec33_table.rows[call_mode_arg_942b][0x1c] & 0x40) {
            if (ui_dial_flag0_test() && aux_dev_dial_ticks)
                task_set_flags(TASK_CALL_STATE, 2, aux_dev_dial_ticks);
            else
                task_set_flags(TASK_CALL_STATE, 2, rec33_table.v[call_mode_arg_942b].ticks);
            call_mode_busy_flag = 3;
        } else {
            if (ui_dial_flag0_test() && aux_dev_save_dial_ticks)
                task_set_flags(TASK_CALL_STATE, 1, aux_dev_save_dial_ticks);
            else
                task_set_flags(TASK_CALL_STATE, 1, rec33_table.v[call_mode_arg_942b].ticks);
            call_mode_busy_flag = 2;
        }
        break;
    case 2:
        if ((event_grp23.w & 0x80) || (event_grp0.b.ctl_events & 1)) {
            task_clear_flags(TASK_CALL_STATE, 1);
            call_dial_restart_flag = 0;
            p40_clear_bit0_clear_bit2();
            if (dial_entry_bit7_no_aux_test()) {
                task_set_flags(TASK_CALL_STATE, 3, 0x10);
                periph_txq_put_char(0x2e);
                call_mode_busy_flag = 5;
                call_state = 9;
                break;
            }
            if (call_mode_flags_9464 & 2) {
                n = (uint8_t)strlen(dial_digit_save_buf);
                dial_digit_save_buf[n] = 0x0c;
                dial_digit_save_buf[(uint8_t)(n + 1)] = 0;
                call_mode_flags_9464 |= 1;
            }
            if (ui_dial_flag0_test())
                call_dial_stage_flags |= 4;
            call_digits_display_loop(dial_digit_save_buf);
            call_flags_9540 |= 0x40;
            if (ui_dial_flag0_test() && dial_pack_state_9582 == 0 && call_card_digits_out[0] == 0 && (ui_dial_flags & 0x2000)) {
                call_mode_busy_flag = 5;
                call_state = 9;
                break;
            }
            if (rec33_table.rows[call_mode_arg_942b][0x1c] & 0x40) {
                call_mode_busy_flag = 5;
                call_state = 9;
                break;
            } else {
                call_mode_busy_flag = 3;
                call_state = 9;
                break;
            }
        } else {
            if (!(event_grp0.b.ctl_events & 4))
                break;
            if (!(call_flags_9540 & 0x40))
                break;
            if (ui_dial_flag0_test())
                call_dial_stage_flags &= 0xfb;
            call_flags_9540 &= 0xbf;
            if (ui_dial_flag0_test() && aux_dev_save_dial_ticks)
                task_set_flags(TASK_CALL_STATE, 1, aux_dev_save_dial_ticks);
            else
                task_set_flags(TASK_CALL_STATE, 1, call_task9_default_timeout);
            call_dial_restart();
            break;
        }
    case 3:
        if ((event_grp0.b.ctl_events & 4) && (call_flags_9540 & 0x40)) {
            if (ui_dial_flag0_test())
                call_dial_stage_flags &= 0xfb;
            call_flags_9540 &= 0xbf;
            if (ui_dial_flag0_test() && aux_dev_dial_ticks)
                task_set_flags(TASK_CALL_STATE, 2, aux_dev_dial_ticks);
            else
                task_set_flags(TASK_CALL_STATE, 2, call_task9_default_timeout);
            call_dial_restart();
        }
        if (!(event_grp23.w & 0x80) && !(event_grp0.b.ctl_events & 2))
            break;
        call_dial_finish();
        break;
    case 4:
        if (event_grp0.b.ctl_events & 4) {
            task_set_flags(TASK_CALL_STATE, 2, (uint16_t)alt_digit_timer_ticks * 10);
            call_dial_restart();
            break;
        }
        if (!(event_grp23.w & 0x80) && !(event_grp0.b.ctl_events & 2))
            break;
        if (ui_dial_flag0_test())
            call_dial_stage_flags |= 8;
        c654 |= 1;
        call_dial_finish();
        break;
    case 5:
        if (!(event_grp0.b.ctl_events & 4))
            break;
        periph_txq_put_char(0x2b);
        periph_txq_put_char(0x26);
        periph_txq_put_char(0x2e);
        task_signal(TASK_UI_CALL_SCREEN, 0x400);
        periph_txq_put_char(0x44);
        call_mode_busy_flag = 0;
        task_clear_flags(TASK_CALL_STATE, 2);
        task_clear_flags(TASK_CALL_STATE, 1);
        task_set_flags(TASK_CALL_STATE, 3, 500);
        call_state = 0x64;
        if (ui_dial_flag0_test())
            ui_dial_flags |= 0x40;
        break;
    default:
        error_report(0x853);
        task_signal(TASK_CALL_STATE, 0x800);
        break;
    }
    return 1;
}

void call_enter_state9_prepare(void)
{
    uint8_t *p;
    task_clear_flags(TASK_CALL_STATE, 2);
    task_clear_flags(TASK_CALL_STATE, 3);
    call_dial_restart_flag = 0;
    p40_clear_bit0_clear_bit2();
    if (call_mode_busy_flag == 4) {
        digit_quad_copy_by_mode(alt_digit_buf, &call_alt_digit_src[0]);
        call_alt_digit_flag = 0;
        p = alt_digit_buf;
    } else {
        digit_buf_pack_if_ready();
        p = &call_card_digits_out[0];
    }
    call_digits_display_loop(p);
    call_flags_9540 |= 0x40;
    call_flags_9466 |= 0x10;
    if (ui_dial_flag0_test() && dial_pack_state_9582 == 0 && dial_digit_save_buf[0] && (ui_dial_flags & 0x2000)
        && (rec33_table.rows[call_mode_arg_942b][0x1c] & 0x40))
        call_enter_state9_set_substate(2);
    else if (call_coin_route_pending && (rec33_table.rows[call_mode_arg_942b][0x1c] & 0x40) && (rec33_table.rows[call_mode_arg_942b][0x1b] & 1)
             && dial_digit_save_buf[0])    /* 2.12: a saved number is also required */
        call_enter_state9_set_substate(2);
    else
        call_enter_state9_set_substate(5);
}

uint8_t call_dial_digit_append(uint16_t flags, uint8_t *s)
{
    uint8_t i;
    uint8_t lim = 0x14;
    uint8_t r = 0;

    call_dial_digit_flag = 0;
    if ((flags & 0x0100) || (flags & 0x10)) {
        task_clear_flags(TASK_CALL_STATE, 1);
        flags &= 0xfffe;
        call_digit_appended_flag = 0;
        if ((((dial_match_flags & 2) && (call_dial_match_flags & 1)) || ((dial_match_flags & 4) && (call_dial_match_flags & 2))) && *s == 0x0c) {
            call_mode_flags_9464 |= 1;
            r = 1;
        } else if (*s == 0x0c) {
            call_mode_flags_9464 |= 1;
            r = 1;
        } else {
            if (flags & 0x50) {
                i = 0;
                while (*s) {
                    *dial_digit_cursor++ = *s++;
                    i++;
                }
                dial_digit_cursor -= i;
                call_digits_fed_count += i;
            } else {
                *dial_digit_cursor = *s;
                call_digits_fed_count++;
            }
            if ((dial_match_flags & 4) && (flags & 0x0100)) {
                call_class_a.status = 0;
                call_class_a.flags = 0;
                call_class_a.type = 0x2f;
                call_class_a.b3 = 0;
            }
            dial_match_flags &= 0xfb;
            switch (dialstr_parse_prefix(dial_digit_cursor)) {
            case 1:
                if (call_class_a.status == 0)
                    r = 1;
                else if (call_class_a.status == 1)
                    r = 1;
                break;
            case 2:
                for (i = 0; *dial_digit_cursor; i++) {
                    (void)dial_digit_cursor++;
                    if (i == lim)
                        r = 1;
                }
                break;
            case 3:
                r = 1;
                call_digit_appended_flag = 1;
                break;
            case 4:
                task_set_flags(TASK_CALL_STATE, 1, dial_length_limit_a598);
                call_dial_digit_flag = 1;
                call_digit_appended_flag = 1;
                dial_match_flags |= 4;
                break;
            default:
                r = 1;
                break;
            }
            dial_digit_cursor = dial_digit_buf + call_digits_fed_count;
        }
    }
    if (flags & 1)
        r = 1;
    return r;
}

void dial_buf_repack_rec_to_work(void)
{
    uint8_t *w;
    uint8_t buf[0x34];

    memset(buf, 0, 0x34);
    if (call_flags_a & 8)
        call_route_rebuild_string(call_mode_sel_code);
    dial_digit_cursor = dial_digit_buf;
    w = buf;
    if (!(call_mode_flags_9464 & 2)) {
        if (*dial_digit_cursor != 1 && *dial_digit_cursor != 0x0a)
            *w++ = 0x0a;
        if (*dial_digit_cursor == 0x0a)
            *w++ = *dial_digit_cursor++;
        if (*dial_digit_cursor == 1) {
            (void)dial_digit_cursor++;
            *w++ = 0x0a;
        }
        if (call_dial_buf_saved_flag && !(dial_pack_flags_aab5 & 8)) {
            call_dial_buf_saved_flag = 0;
            *w++ = (dial_digits.raw[0] & 0xf0) >> 4;
            if ((dial_digits.raw[0] & 0x0f) == 0)
                *w++ = 0x0a;
            else
                *w++ = dial_digits.raw[0] & 0x0f;
            if (((dial_digits.f.dial_buf_digit_nibbles & 0xf0) >> 4) == 0)
                *w++ = 0x0a;
            else
                *w++ = (dial_digits.f.dial_buf_digit_nibbles & 0xf0) >> 4;
        }
    } else {
        if (*dial_digit_cursor == 0x0a)
            *w++ = *dial_digit_cursor++;
        if (*dial_digit_cursor == 1) {
            *w++ = *dial_digit_cursor++;
            if (*dial_digit_cursor == 1)
                (void)dial_digit_cursor++;
        }
    }
    while (*dial_digit_cursor)
        *w++ = *dial_digit_cursor++;
    *w++ = 0;
    memcpy(dial_digit_save_buf, buf, 0x34);
}
