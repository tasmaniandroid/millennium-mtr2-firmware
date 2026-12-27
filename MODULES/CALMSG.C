/* CALMSG.C -- Call message display/entry advance/line build.
 * 7 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

#include "ALMLOG.H"
#include "ALTDLFIN.H"
#include "AUXSTAGE.H"
#include "CALCDRPF.H"
#include "CALMSG.H"
#include "CALSTATE.H"
#include "DIAALT.H"
#include "DIGPACK.H"
#include "KIPC.H"

#include <STRING.H>

/* ---- functions this module calls ---- */
extern uint8_t timer_slot_start(uint8_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t e, uint32_t *f);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
void call_msg_display_fsm(void);
void call_msg_entry_advance(void);
void call_msg_line_build_by_selector(void);
void msg_bcd_digits_from_tbl_idx(uint8_t *out, uint8_t idx);
void craft_tel_number_digits(uint8_t *out);
void call_msg_append_ctl_char_next(void);
void call_msg_append_ctl_char(void);

void call_msg_display_fsm(void)
{
    uint8_t i = 0;
    uint16_t t = 0;
    switch (call_msg_digit_buf.call_msg_display_state) {
    case 0:
        if ((call_flags_a & 4) && call_state != 0x0b) {
            task_set_flags(TASK_CALL_STATE, 1, call_task9_timeout_d);
            call_msg_digit_buf.call_msg_display_state = 1;
            call_dial_restart_reset();
        } else {
            call_msg_entry_advance();
        }
        break;
    case 1:
        if ((event_grp23.w & 0x8080) || (event_grp0.b.ctl_events & 1)) {
            alt_dial_end_clr_task_flags();
            task_clear_flags(TASK_CALL_STATE, 1);
            if (ui_dial_flag0_test())
                call_dial_stage_flags |= 4;
            memset(call_msg_digit_buf.digits, 0, 0x19);
            while (dial_class_entry_copy[i] != 0) i++;
            if (i < 0x19)
                memcpy(call_msg_digit_buf.digits, dial_class_entry_copy, i);
            else
                memcpy(call_msg_digit_buf.digits, dial_class_entry_copy, 0x18);
            call_msg_append_ctl_char();
            call_msg_len_posted_latch = 0;
            call_digits_display_loop(call_msg_digit_buf.digits);
            call_msg_digit_buf.call_msg_display_state = 2;
        }
        break;
    case 2:
        if (event_grp0.b.ctl_events & 4) {
            if (ui_dial_flag0_test()) {
                if (call_msg_len_posted_latch != 0) {
                    call_msg_entry_advance();
                } else {
                    call_msg_len_posted_latch = 1;
                    i = 0;
                    while (call_msg_digit_buf.digits[i] != 0) i++;
                    t = (uint8_t)(ledger_aaca.b.lo + ledger_aaca.b.hi);
                    t = i * t;
                    task_set_flags(TASK_CALL_STATE, 3, t);
                }
            } else {
                call_msg_entry_advance();
            }
        }
        break;
    case 3:
        if (event_grp23.w & 0x8080) {
            alt_dial_end_clr_task_flags();
            task_clear_flags(TASK_CALL_STATE, 1);
            if (dial_pack_state_9582 == 2 && (dial_class_flags_942c & 0x10))
                task_set_flags(TASK_CALL_STATE, 2, call_task9_timeout_c);
            else
                task_set_flags(TASK_CALL_STATE, 2, call_task9_timeout_b);
            call_msg_digit_buf.call_msg_display_state = 4;
        } else if (event_grp0.b.ctl_events & 1) {
            if ((*(card_type_tbl.raw + (uint16_t)card_type_idx * 0x24 + 0x0b + 0x0a + call_msg_entry_idx) & 0xf0) >> 4)
                alt_dial_end_clr_task_flags();
            task_set_flags(TASK_CALL_STATE, 2, 1);
            call_msg_digit_buf.call_msg_display_state = 4;
        }
        break;
    case 4:
        if (event_grp0.b.ctl_events & 2) {
            call_msg_line_build_by_selector();
            call_msg_append_ctl_char_next();
            call_digits_display_loop(call_msg_digit_buf.digits);
            call_msg_digit_buf.call_msg_display_state = 5;
        }
        break;
    case 5:
        if (event_grp0.b.ctl_events & 4) {
            call_msg_entry_idx++;
            if (call_dial_confirm_check())
                call_msg_entry_advance_timed();
            else
                call_msg_entry_advance();
        }
        break;
    default:
        break;
    }
}

void call_msg_entry_advance(void)
{
    if (((*(card_type_tbl.raw + (uint16_t)card_type_idx * 0x24 + 0x0b + 0x0a + call_msg_entry_idx)) & 0x0f) == 0 || call_msg_entry_idx >= 9) {
        call_tone(4);
        alt_dial_finish_to_state_64();
        return;
    }
    call_msg_len_posted_latch = 0;
    call_msg_digit_buf.call_msg_display_state = 3;
    if (call_state == 0x16) {
        if ((uint16_t)((*(card_type_tbl.raw + (uint16_t)card_type_idx * 0x24 + 0x0b + 0x0a + call_msg_entry_idx)) & 0xf0) >> 4)
            call_dial_restart_reset();
        task_set_flags(TASK_CALL_STATE, 1, ((uint16_t)((*(card_type_tbl.raw + (uint16_t)card_type_idx * 0x24 + 0x0b + 0x0a + call_msg_entry_idx)) & 0xf0) >> 4) * 100);
        return;
    }
    if ((call_state == 0x0b || call_state == 0x09) && !(ui_screen_id & 0x08)) {
        task_clear_flags(TASK_CALL_STATE, 2);
        task_set_flags(TASK_CALL_STATE, 1, ((uint16_t)((*(card_type_tbl.raw + (uint16_t)card_type_idx * 0x24 + 0x0b + 0x0a + call_msg_entry_idx)) & 0xf0) >> 4) * 100);
    } else {
        task_set_flags(TASK_CALL_STATE, 1, 1);
    }
    call_state = 0x16;
    task_signal(TASK_UI_CALL_SCREEN, 0x1000);
}

void call_msg_line_build_by_selector(void)
{
    uint8_t z;
    uint8_t tmp[2];
    uint8_t *p;
    uint8_t i;
    uint8_t line[10];

    i = 0;
    p = call_msg_digit_buf.digits;
    memset(p, 0, 0x19);
    switch (card_type_tbl.m54_rec[card_type_idx].in.a[call_msg_entry_idx] & 0x0f) {
    case 0:
        break;
    case 1:
        if (call_dial_confirm_check())
            break;
        if (dial_class_resolved_flag) {
            while (dial_class_entry_copy[i] != 0)
                i++;
            if (i < 0x19)
                memcpy(p, dial_class_entry_copy, i);
            else
                memcpy(p, dial_class_entry_copy, 0x18);
        } else if (call_coin_route_pending) {
            while (dial_digit_save_buf[i] != 0)
                i++;
            if (i < 0x19)
                memcpy(p, dial_digit_save_buf, i);
            else
                memcpy(p, dial_digit_save_buf, 0x18);
        } else {
            while (dial_digit_buf[i] != 0)
                i++;
            if (i < 0x19)
                memcpy(p, dial_digit_buf, i);
            else
                memcpy(p, dial_digit_buf, 0x18);
            call_state_adjust_c(p);
            z = 0;
            if ((call_mode_flags_9464 & 2) && (call_msg_flags & 0x10))
                call_state_dispatch_sub(p, 2, 1, &z);
        }
        break;
    case 2:
        while (call_card_digits_out[i] != 0)
            i++;
        if (i < 0x19)
            memcpy(p, call_card_digits_out, i);
        else
            memcpy(p, call_card_digits_out, 0x18);
        call_flags_9466 |= 0x10;
        break;
    case 3:
        nibbles_unpack_count(card_type_tbl.m54_rec2[card_type_idx].f23, p, 2, 0);
        break;
    case 4:
        memcpy(p, pin_buf, 4);
        break;
    case 5:
        msg_bcd_digits_from_tbl_idx(tmp, 1);
        memcpy(p, tmp, 2);
        msg_bcd_digits_from_tbl_idx(tmp, 0);
        memcpy(p + 2, tmp, 2);
        break;
    case 6:
        memcpy(p, card_trailing_digits_4, 4);
        break;
    case 7:
        msg_bcd_digits_from_tbl_idx(tmp, 0);
        memcpy(p, tmp, 2);
        msg_bcd_digits_from_tbl_idx(tmp, 1);
        memcpy(p + 2, tmp, 2);
        break;
    case 8:
        craft_tel_number_digits(line);
        memcpy(p, line, 10);
    }
}

void msg_bcd_digits_from_tbl_idx(uint8_t *out, uint8_t idx)
{
    uint8_t v;
    uint8_t hi;
    uint8_t lo;
    uint8_t d4;
    uint8_t d5;
    uint8_t t;

    v = card_bin_9590.raw[idx];
    if (v > 0x63)
        v = v - 100;
    hi = (v & 0xf0) >> 4;
    lo = v & 0x0f;
    d4 = (hi << 4) / 10;
    if (d4 > 9)
        d4 = d4 - 10;
    d5 = lo + (hi << 4) % 10;
    if (d5 > 9) {
        d5 = d5 - 10;
        d4 = d4 + 1;
    }
    if (d4 > 9)
        d4 = d4 - 10;
    t = d5;
    d5 = d4;
    d4 = t;
    if (d5 == 0)
        d5 = 10;
    if (d4 == 0)
        d4 = 10;
    memcpy(out, &d5, 2);
}

void craft_tel_number_digits(uint8_t *out)
{
    uint8_t i = 0;
    uint8_t j = 0;

    while (i < 10) {
        out[i] = (craft_tel_number_rec.raw[j] & 0xf0) >> 4;
        if (out[i] == 0)
            out[i] = 0x0a;
        i++;
        out[i] = craft_tel_number_rec.raw[j] & 0x0f;
        if (out[i] == 0)
            out[i] = 0x0a;
        i++;
        j++;
    }
}

void call_msg_append_ctl_char_next(void)
{
    uint8_t i;
    uint8_t sel;
    uint8_t ch;

    i = 0;
    if ((card_type_tbl.m54_rec[card_type_idx].in.a[(uint8_t)(call_msg_entry_idx + 1)] & 0x0f) == 0 || call_msg_entry_idx == 8) {
        sel = card_type_tbl.m54_rec[card_type_idx].in.f & 0x0f;
    } else {
        if (((card_type_tbl.m54_rec[card_type_idx].in.a[(uint8_t)(call_msg_entry_idx + 1)] & 0xf0) >> 4) == 0)
            sel = 0;
        else
            sel = card_type_tbl.m54_rec[card_type_idx].in.f & 0x0f;
    }
    while (call_msg_digit_buf.digits[i] != 0)
        i++;
    if (i >= 0x19)
        sel = 0;
    switch (sel) {
    default:
    case 0: ch = 0; break;
    case 1:
        if (call_msg_digit_buf.digits[i - 1] == 0x0c)
            ch = 0;
        else
            ch = 0x0c;
        break;
    case 3:
        if (call_msg_digit_buf.digits[i - 1] == 0x0b)
            ch = 0;
        else
            ch = 0x0b;
        break;
    }
    strncat((char *)call_msg_digit_buf.digits, (char *)&ch, 1);
}

void call_msg_append_ctl_char(void)
{
    uint8_t i;
    uint8_t sel;
    uint8_t ch;

    i = 0;
    sel = card_type_tbl.m54_rec[card_type_idx].in.f & 0x0f;
    while (call_msg_digit_buf.digits[i] != 0)
        i++;
    if (i >= 0x19)
        sel = 0;
    switch (sel) {
    default:
    case 0: ch = 0; break;
    case 1:
        if (call_msg_digit_buf.digits[i - 1] == 0x0c)
            ch = 0;
        else
            ch = 0x0c;
        break;
    case 3:
        if (call_msg_digit_buf.digits[i - 1] == 0x0b)
            ch = 0;
        else
            ch = 0x0b;
        break;
    }
    strncat((char *)call_msg_digit_buf.digits, (char *)&ch, 1);
}
