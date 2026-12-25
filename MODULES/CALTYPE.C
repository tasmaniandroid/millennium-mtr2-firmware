/* CALTYPE.C -- Call setup type/class resolve, dial finish/restart, coin accept.
 * Window 39, logical 664D-746C; 11 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern uint8_t call_mode_9465_select();
extern void call_digits_display_loop_alt(const uint8_t *s);
extern uint8_t call_digits_display_loop();
extern uint8_t digit_buf_populated_check(void);
extern void digit_buf_pack_if_ready();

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
#include "CALL.H"



#include "CPUZ180.H"                 /* di()/ei()/outp() _asm intrinsics */
#include "AUXDEV.H"
#include "CALEVENT.H"
#include "CALREC.H"
#include "CALROUTE.H"
#include "CALRTINI.H"
#include "CALTONE.H"
#include "CALTYPE.H"
#include "CALWTMR.H"
#include "DIAALT.H"
#include "DIGBPACK.H"
#include "DIGPACK.H"
#include "DLAHAND.H"
#include "FARFETCH.H"
#include "LINCTL.H"
#include "LINFLAGS.H"
/* prototypes from CALSTATE.H, DIAPARSE.H, DIAVALID.H, DIGBUF.H, KIPC.H, KSCHED.H, PERTXQ.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */


/* ---- functions this module calls ---- */

extern void *_memcpy();
extern uint16_t _strlen();
extern void call_state_step(uint16_t a);
extern void context_push();
extern uint8_t dialstr_parse_prefix(uint8_t *p);
extern void dialstr_stack_top_check();
extern void digit_quad_copy_by_mode(uint8_t *d, uint8_t *s);
extern void error_report();
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void * memset();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void nibble_unpack_alt();
extern void periph_txq_put_char_alt2(uint8_t code);
extern uint8_t periph_txq_put_char(uint8_t ch);
extern void sys_event_word_or_hl();
extern void task_clear_flags_alt();
extern void task_set_flags_alt();
extern void task_signal();

/* ---- functions defined in this module ---- */
void call_enter_state9_set_substate(uint8_t sub);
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
        if (call_hold_pending_flag)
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
    periph_txq_put_char_alt2(0x2d);
    call_mode_busy_flag = 1;
    call_state_step(0);
    call_state = 7;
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
            nibble_unpack_alt(buf + 4, dial_digit_cursor, 0x10);
        }
        speech_prompt_reset_on_wait();
        call_class_a.type = 8;
        sys_event_word_or_hl(0x0400);
        context_push(0x10, 0, 0);
        periph_txq_put_char(0x41);
        if (dial_pack_state_9582 == 2 && line_sub == 9)
            dialstr_stack_top_check(0x0240, card_digit_field_11);
        else
            dialstr_stack_top_check(0x0240, dial_digit_buf);
    } else {
        task_set_flags_alt(9, 4, 100);
    }
}

void call_type_code_resolve_pub(void)
{
    call_dial_rec_flags_build();
    call_record_build();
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
    uint8_t aux;
    uint8_t buf[17];
    uint8_t n;

    aux = 0;
    if (call_line_rec_in_use != 0 && (line_records.rows[ui_call_screen_tab_index][0] & 1))
        aux = 1;
    if (call_state == 7 && (call_mode_busy_flag == 0 || call_mode_busy_flag == 1))
        return 0;
    switch (call_mode_busy_flag) {
    case 0:
        return 0;
    case 1:
        c654 = 0;
        task_clear_flags_alt(9, 2);
        task_clear_flags_alt(9, 1);
        call_flags_9540 &= 0xbf;
        if (ui_dial_flag0_test())
            call_dial_stage_flags &= 0xfb;
        entry_fetch(buf, dial_matched_entry_idx);
        if ((((aux == 0 && call_class_a.status == 1 && (call_class_a.flags & 1) && (buf[0] & 0x80)) ||
              (aux != 0 && (line_records.rows[ui_call_screen_tab_index][0] & 0x80)))) && !(ui_dial_flags & 0x2000)) {
            call_mode_9465 = (call_mode_9465 & 0xf0) | 2;
            if ((dial_pack_state_9582 == 2 && call_coin_route_pending != 0 && !(rec33_table.rows[coin_class_idx][0x1b] & 1)) ||
                (aux == 0 && !(buf[0] & 4)) ||
                (aux != 0 && !(line_records.rows[ui_call_screen_tab_index][0] & 0x20))) {
                call_dial_restart();
                if (call_coin_route_pending != 0 && !(rec33_table.rows[coin_class_idx][0x1b] & 1)) {
                    task_set_flags_alt(9, 2, call_task9_default_timeout);
                    call_mode_busy_flag = 3;
                } else {
                    task_set_flags_alt(9, 1, rec33_table.v[call_mode_arg_942b].ticks);
                    call_mode_busy_flag = 2;
                }
                break;
            } else {
                task_set_flags_alt(9, 3, 0x0e);
                call_mode_busy_flag = 5;
                call_state = 9;
                break;
            }
        } else {
            call_dial_restart();
            if (rec33_table.rows[call_mode_arg_942b][0x1c] & 0x40) {
                task_set_flags_alt(9, 2, rec33_table.v[call_mode_arg_942b].ticks);
                call_mode_busy_flag = 3;
            } else {
                task_set_flags_alt(9, 1, rec33_table.v[call_mode_arg_942b].ticks);
                call_mode_busy_flag = 2;
            }
            break;
        }
    case 2:
        if ((event_grp23.w & 0x80) || (event_grp0.b.ctl_events & 1)) {
            task_clear_flags_alt(9, 1);
            call_dial_restart_flag = 0;
            p40_clear_bit0_clear_bit2();
            entry_fetch(buf, dial_matched_entry_idx);
            if ((((aux == 0 && call_class_a.status == 1 && (call_class_a.flags & 1) && (buf[0] & 0x80)) ||
                  (aux != 0 && (line_records.rows[ui_call_screen_tab_index][0] & 0x80)))) && !(ui_dial_flags & 0x2000)) {
                task_set_flags_alt(9, 3, 0x0e);
                periph_txq_put_char(0x2e);
                call_mode_busy_flag = 5;
                call_state = 9;
                break;
            }
            aux_dev_num_append_dial_rec();
            if (call_mode_flags_9464 & 2) {
                n = (uint8_t)_strlen(dial_digit_save_buf);
                dial_digit_save_buf[n] = 0x0c;
                dial_digit_save_buf[(uint8_t)(n + 1)] = 0;
                call_mode_flags_9464 |= 1;
            }
            if (ui_dial_flag0_test())
                call_dial_stage_flags |= 4;
            call_digits_display_loop(dial_digit_save_buf);
            call_flags_9540 |= 0x40;
            if (ui_dial_flag0_test() && dial_pack_state_9582 == 0 && _strlen(aux_dev_dtmf_buf_b) == 0 && (ui_dial_flags & 0x2000)) {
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
            if (!(event_grp0.b.ctl_events & 4)) break;
            if (!(call_flags_9540 & 0x40)) break;
            if (ui_dial_flag0_test())
                call_dial_stage_flags &= 0xfb;
            call_flags_9540 &= 0xbf;
            task_set_flags_alt(9, 1, call_task9_default_timeout);
            call_dial_restart();
            break;
        }
    case 3:
        if ((event_grp0.b.ctl_events & 4) && (call_flags_9540 & 0x40)) {
            if (ui_dial_flag0_test())
                call_dial_stage_flags &= 0xfb;
            call_flags_9540 &= 0xbf;
            task_set_flags_alt(9, 2, call_task9_default_timeout);
            call_dial_restart();
        }
        if (!(event_grp23.w & 0x80) && !(event_grp0.b.ctl_events & 2))
            break;
        call_dial_finish();
        break;
    case 4:
        if (event_grp0.b.ctl_events & 4) {
            task_set_flags_alt(9, 2, (uint16_t)alt_digit_timer_ticks * 10);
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
        task_signal(0x10, 0x400);
        periph_txq_put_char(0x44);
        entry_fetch(buf, dial_matched_entry_idx);
        call_mode_busy_flag = 0;
        if ((((aux == 0 && call_class_a.status == 1 && (call_class_a.flags & 1) && (buf[0] & 0x80)) ||
              (aux != 0 && (line_records.rows[ui_call_screen_tab_index][0] & 0x80))))) {
            if ((call_flags_9466 & 0x10) || (aux == 0 && buf[1] != 0x0f) ||
                (aux != 0 && (line_records.rows[ui_call_screen_tab_index][0] & 0x80) && line_records.rows[ui_call_screen_tab_index][1] != 0x0f)) {
                task_set_flags_alt(0x26, 3, 0x1e);
                call_route_buffers_init();
                call_state = 10;
            } else {
                task_clear_flags_alt(9, 1);
                call_class_a.type = 0x2f;
                call_mode_9465 = call_class_a.type;
                task_set_flags_alt(9, 3, 500);
                call_state = 0x0d;
            }
        } else {
            task_set_flags_alt(9, 3, 500);
            call_state = 0x0d;
        }
        break;
    default:
        error_report(0x853);
        task_signal(9, 0x800);
        break;
    }
    return 1;
}

void call_enter_state9_prepare(void)
{
    uint8_t *p;
    task_clear_flags(9, 2);
    task_clear_flags(9, 3);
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
    call_digits_display_loop_alt(p);
    call_flags_9540 |= 0x40;
    call_flags_9466 |= 0x10;
    if (ui_dial_flag0_test() && dial_pack_state_9582 == 0 && dial_digit_save_buf[0] && (ui_dial_flags & 0x2000)
        && (rec33_table.rows[call_mode_arg_942b][0x1c] & 0x40))
        call_enter_state9_set_substate(2);
    else if (call_coin_route_pending && (rec33_table.rows[call_mode_arg_942b][0x1c] & 0x40) && (rec33_table.rows[call_mode_arg_942b][0x1b] & 1))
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
        task_clear_flags(9, 1);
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
                task_set_flags(9, 1, dial_length_limit_a598);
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
