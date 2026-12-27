/* CALDIAL.C -- Call dial start/setup/commit and dial compare/mark steps.
 * 16 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void call_gate_dispatch_check(uint8_t a);
extern uint8_t call_event_flag_gate(void);
extern uint8_t call_flag_bit_test();
extern uint8_t call_route_copy_digits();
extern void call_route_rebuild_string();
extern uint8_t coin_vend_threshold_check(void);
extern uint8_t cdr_flag_filter();
extern uint8_t call_route_select_index();
extern uint8_t line_cfg_b2_get();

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
#include "GLOBALS.H"
#include "CALL.H"
#include "CALACT.H"
#include "CALALLOC.H"
#include "CALCLTBL.H"
#include "CALDIAL.H"
#include "CALDIGCP.H"
#include "CALEVENT.H"
#include "CALMODCH.H"
#include "CALROUTE.H"
#include "CALSTATE.H"
#include "CALTONE.H"
#include "CDRRESET.H"
#include "CMDTAB.H"
#include "KSCHED.H"
#include "LRCSTATE.H"

#include <STRING.H>

/* ---- functions this module calls ---- */

extern void call_phase_update_by_event(uint8_t *a, const uint8_t *b, uint8_t n);

/* ---- functions defined in this module ---- */
void call_flag_mode_unrouted(void);
void call_dial_start_dispatch(void);
uint8_t call_setup_dialed_number(void);
void call_commit_dialed_number(void);
void call_dial_sel_rate_mode_start(void);
void call_dial_compare_step2(void);
void call_dial_set_nibble8_step0(void);
void call_save_dial_buf_by_type(uint8_t kind);
void call_dial_complete_route(void);
uint8_t call_cond_line_flg_bit3_set(void);
uint8_t call_cond_line_flg_bit3_clr(void);
uint8_t call_rate_not2_or_flag_chk(void);
uint8_t call_cfg_flag_by_coinbox(void);
uint8_t call_gate_by_cls_rate_mode(uint8_t a, uint8_t b);
uint8_t call_gate_ok_mode_bit1_cfg_bit5(void);
uint8_t call_alloc_route_code_gate(void);

void call_flag_mode_unrouted(void)
{
    uint8_t r;
    r = call_route_select_index(call_class_a.type);
    if (cdr_flag_filter(call_class_a.type)) {
        if (r == 0 || r == 0xff || r == rate_triple_2[1])
            call_flags_a |= 2;
    }
}

void call_dial_start_dispatch(void)
{
    uint8_t k;
    if ((call_phase == 2 || call_phase == 1) && (dial_option_flags_aab6 & 1)
        && (call_class_a.type & 0x0f) == 8) {
        if (!(call_mode_flags_9464 & 2) && !(call_flags_a & 8)) {
            k = dial_class_variant == 2 ? 2 : 1;
            call_save_dial_buf_by_type(k);
        }
        call_dial_sel_rate_mode_start();
        return;
    }
    if ((ui_prompt_mode_flags & 1) && ((call_class_a.type & 0x0f) != 8 || call_commit_flag)) {
        if (call_setup_dialed_number() == 0)
            return;
        context_push(TASK_UI_CALL_SCREEN, 0x80, 0);
        call_state = 4;
        call_mode_set_bit2_dispatch();
        return;
    }
    if (lrec_cur_id_if_source_is_1()) {
        if (call_setup_dialed_number() == 0)
            return;
        context_push(TASK_UI_CALL_SCREEN, 0x80, 0);
        if (call_event_flag_gate() && coin_vend_threshold_check())
            return;
        call_state = 4;
        return;
    }
    if ((call_class_a.type & 0x0f) == 8) {
        if (call_mode_flags_9464 & 2) {
            if (call_mode_flag_a5a2)
                dial_class_variant = 2;
            else
                dial_class_variant = 1;
        }
        call_state_step(0);
        dial_valid_flag_9476 = 1;
        return;
    }
    context_push(TASK_UI_CALL_SCREEN, 0x80, 0);
    call_mode_set_bit2_dispatch();
    call_state = 4;
}

uint8_t call_setup_dialed_number(void)
{
    uint8_t ok = 0;
    if (call_alloc_wrapper() == 0) {
        call_commit_dialed_number();
        call_phase_update_by_event(&call_class_a.type, &call_class_a.status, 3);
        call_flag_mode_unrouted();
        if (lrec_cur_id_if_source_is_1()) {
            call_mode_set_bit2_dispatch();
            call_gate_dispatch_check(1);
        }
        ok = 1;
    }
    return ok;
}

void call_commit_dialed_number(void)
{
    if (!(call_flags_a & 8) && dial_class_variant == 0 && (dial_option_flags_aab6 & 0x20) &&
        (call_class_a.type & 0x0f) != 7 && (call_class_a.type & 0x0f) != 9 && (call_class_a.type & 0x0f) != 0x0a)
        call_save_dial_buf_by_type(0);
}

void call_dial_sel_rate_mode_start(void)
{
    if (call_mode_flags_9464 & 2) {
        if (call_mode_flag_a5a2 != 0)
            dial_class_variant = 2;
        else
            dial_class_variant = 1;
    }
    call_state_step(0);
    dial_valid_flag_9476 = 1;
}

void call_dial_compare_step2(void)
{
    call_setup_compare(0x20);
    call_state_step(2);
    dial_valid_flag_9476 = 1;
}

void call_dial_set_nibble8_step0(void)
{
    call_mode_9465 = (call_mode_9465 & 0xf0) | 2;
    call_flags_9466 |= 0x40;
    call_setup_compare(0x20);
    call_class_a.type = (call_class_a.type & 0x0f) | 8;
    call_mode_busy_flag = 1;
    call_state_step(0);
}

void call_save_dial_buf_by_type(uint8_t kind)
{
    uint8_t *w;
    uint8_t buf[52];
    uint8_t i;
    uint8_t n;
    uint8_t slot;
    uint8_t cls;
    memset(buf, 0, 0x34);
    dial_digit_cursor = dial_digit_buf;
    w = buf;
    if (call_flags_a & 8) {
        if (call_dial_record_type_flag == 1) n = 7; else n = 5;
        for (i = 0; i < n; i++)
            *w++ = *dial_digit_cursor++;
    }
    switch (kind) {
    case 0:
        if (call_class_a.status == 1 || (call_class_a.type & 0x0f) == 0x0b)
            break;
        if (tariff_code_word != 0 && ((tariff_load_flags & 1) || (call_dial_flags_aab9 & 0x80)))
            break;
        if (*dial_digit_cursor == 1 || *dial_digit_cursor == 0x0a)
            *dial_digit_cursor++;
        if (call_dial_buf_saved_flag == 0 && (dial_option_flags_aab6 & 0x80) &&
            (call_msg_digit_buf.line_flags_93cc & 2)) {
            for (i = 0; i < 3; i++)
                *dial_digit_cursor++;
        }
        while (*dial_digit_cursor)
            *w++ = *dial_digit_cursor++;
        *w++ = 0;
        memcpy(dial_digit_buf, buf, 0x34);
        call_mode_flags_9464 &= 0xdf;
        switch (call_phase) {
        case 3:
            call_class_a.type = 0x33;
            break;
        case 0x10:
            slot = slot_find_first_active();
            cls = line_cfg_b2_get(slot);
            call_class_a.type = cls | 3;
            break;
        case 1:
            call_class_a.type = 0x43;
            break;
        }
        break;
    case 1:
    case 2:
        if (*dial_digit_cursor != 1 && *dial_digit_cursor != 0x0a)
            *w++ = 0x0a;
        if (*dial_digit_cursor == 0x0a)
            *w++ = *dial_digit_cursor++;
        if (*dial_digit_cursor == 1) {
            *dial_digit_cursor++;
            *w++ = 0x0a;
        }
        if (call_dial_buf_saved_flag != 0 && !(dial_pack_flags_aab5 & 8) && kind == 1) {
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
        while (*dial_digit_cursor)
            *w++ = *dial_digit_cursor++;
        *w++ = 0;
        memcpy(dial_digit_buf, buf, 0x34);
        call_mode_flags_9464 |= 0x20;
        memcpy(dial_class_entry_buf, dial_digit_buf, 0x34);
        call_class_a.type = (call_class_a.type & 0xf0) | 8;
        break;
    }
}

void call_dial_complete_route(void)
{
    if ((call_flags_a & 8) && dial_class_enable_flag == 0) {
        if (dial_option_flags_aab6 & 1) {
            if (!(call_mode_flags_9464 & 2))
                call_save_dial_buf_by_type(1);
            call_mode_clear_bit2_revert();
            call_dial_compare_step2();
        } else {
            call_setup_commit_and_route();
        }
        return;
    }
    if (dial_class_enable_flag != 0) {
        call_class_table_lookup(call_mode_sel_code);
        if (dial_class_flags_942c & 0x20) {
            if (call_flags_a & 8)
                call_route_rebuild_string(call_mode_sel_code);
            call_mode_sel_code = 0xff;
            if ((dial_option_flags_aab6 & 1)
                && ((dial_pack_flags_9586 & 0x80) || (cdr_list_ring.f.stored.s >= cdr_list_ring.f.capacity.s))) {
                if (!(call_mode_flags_9464 & 2))
                    call_save_dial_buf_by_type(1);
                call_mode_clear_bit2_revert();
                call_dial_compare_step2();
            } else {
                call_setup_commit_and_route();
            }
        } else {
            if (!(dial_class_flags_942c & 0x20) && (dial_option_flags_aab6 & 1)) {
                if (!(call_mode_flags_9464 & 2))
                    call_save_dial_buf_by_type(1);
                call_mode_clear_bit2_revert();
                call_dial_compare_step2();
            } else {
                call_setup_commit_and_route();
            }
        }
    } else {
        call_mode_sel_code = 0xff;
        if ((dial_option_flags_aab6 & 1)
            && ((dial_pack_flags_9586 & 0x80) || (cdr_list_ring.f.stored.s >= cdr_list_ring.f.capacity.s))) {
            if (!(call_mode_flags_9464 & 2))
                call_save_dial_buf_by_type(1);
            call_mode_clear_bit2_revert();
            call_dial_compare_step2();
        } else {
            call_setup_commit_and_route();
        }
    }
}

uint8_t call_cond_line_flg_bit3_set(void)
{
    uint8_t r = 0;
    if (call_phase == 1 && dial_pack_state_9582 == 2 && (dial_pack_flags_9586 & 8) && lrec_cur_id_if_source_is_1() == 0)
        r = 1;
    return r;
}

uint8_t call_cond_line_flg_bit3_clr(void)
{
    uint8_t r = 0;
    if (call_phase == 1 && dial_pack_state_9582 == 2 && !(dial_pack_flags_9586 & 8) && lrec_cur_id_if_source_is_1() == 0)
        r = 1;
    return r;
}

uint8_t call_rate_not2_or_flag_chk(void)
{
    uint8_t r = 0;
    if (dial_class_variant != 2 || ((call_mode_flags_9464 & 2) && call_mode_flag_a5a2 == 0))
        r = 1;
    return r;
}

uint8_t call_cfg_flag_by_coinbox(void)
{
    uint8_t r = 0;
    uint8_t f = dial_pack_flags_aab5;
    if (call_flags_9540 & 2) {
        if (f & 4)
            r = 1;
    } else if (f & 1)
        r = 1;
    return r;
}

uint8_t call_gate_by_cls_rate_mode(uint8_t a, uint8_t b)
{
    uint8_t x, f, r;
    if (dial_pack_state_9582 == 2) {
        if (call_cond_line_flg_bit3_set())
            x = 2;
        else
            x = 0;
    } else if (b == 8 || b == 7) {
        x = 0;
    } else {
        x = 1;
    }
    b &= 0x0f;
    f = rec33_table.rows[a][0x1f];
    if (dial_class_variant == 1) {
        if (x == 2) r = (f & 4) != 0;
        else if (x == 1) r = (f & 8) != 0;
        else r = 1;
    } else if (dial_class_variant == 2) {
        if (x == 2) r = (f & 0x10) != 0;
        else if (x == 1) r = (f & 0x20) != 0;
        else r = 1;
    } else {
        if (x == 2) r = (f & 1) != 0;
        else if (x == 1) r = (f & 2) != 0;
        else r = 1;
    }
    return r;
}

uint8_t call_gate_ok_mode_bit1_cfg_bit5(void)
{
    uint8_t r = 0;
    if (call_gate_by_cls_rate_mode(call_mode_arg_942b, call_mode_param_b49d[0]) == 0 && (ui_prompt_mode_flags & 2) && (call_dial_flags_aab9 & 0x20))
        r = 1;
    return r;
}

uint8_t call_alloc_route_code_gate(void)
{
    uint8_t r = 1;
    if ((call_flags_a & 8) && dial_class_enable_flag == 0)
        call_mode_sel_code = call_route_copy_digits();
    if (call_mode_sel_code != 0xff) {
        if (dial_pack_state_9582 == 2 && lrec_cur_id_if_source_is_1() == 0) {
            if ((!(call_flags_9540 & 2) && call_flag_bit_test() == 0) || call_gate_ok_mode_bit1_cfg_bit5())
                r = 0;
        } else {
            if ((ui_prompt_mode_flags & 1) || (event_grp0.b.line_call_status_flags & 0x20) || call_phase == 2 || call_phase == 0x10 ||
                lrec_cur_id_if_source_is_1()) {
                if (!(dial_class_flags_942c & 4) || call_gate_ok_mode_bit1_cfg_bit5())
                    r = 0;
            }
        }
    }
    return r;
}
