/* CALTONE.C -- Call tone-state select, flag bit test, dial buffer assemble and dial marker build; call dial record flags assemble. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * 11 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void ctrl_code_translate_copy(uint8_t *d, uint8_t *s, uint16_t n);
void call_slot_busy_check(void);
extern void call_record_build();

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

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "AUXSTAGE.H"
#include "CALCLTBL.H"
#include "CALPHNRM.H"
#include "CALSTATE.H"
#include "CALTONE.H"
#include "DIAVALID.H"
#include "KIPC.H"
#include "KSCHED.H"
#include "MSGQ.H"
#include "PERTXQ.H"

#include <STRING.H>

/* prototypes from DIGPACK.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern uint8_t nibble_unpack(const uint8_t *src, uint8_t *dst, uint8_t n);

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void call_tone_state_select(void);
void call_dial_buffer_assemble(void);
uint8_t call_flag_bit_test(void);
uint8_t call_dial_marker_build(uint8_t *p);
uint8_t route_list_find_type(uint8_t *digits, uint8_t hi, uint8_t lo, uint8_t *pos, uint8_t *idx);
void call_dial_rec_flags_build(void);
void event_need_more(void);
uint8_t call_line_rec_plain_test(uint8_t v);
void call_slot_start_or_busy_context(uint8_t slot);
void call_line_slot_select_start(uint16_t flags, uint8_t slot);
void call_state_key_noop(uint16_t key);

void call_tone_state_select(void)
{
    if (call_flags_9466 & 4) {
        if (line_records.rows[ui_call_screen_tab_index][0] & 2)
            call_tone_state = 2;
        else
            call_tone_state = 1;
    } else if (((uint8_t *)&call_route_hdr)[0] != 1) {
        call_tone_state = 2;
    } else if (call_route_hdr.dial_byte_9444 & 2) {
        call_tone_state = 2;
    } else {
        call_tone_state = 1;
    }
}

void call_dial_buffer_assemble(void)
{
    uint8_t i;
    uint8_t *dst;
    uint8_t n;
    dial_digit_cursor = dial_digit_buf;
    memset(dial_class_entry_buf, 0, 0x34);
    dst = dial_class_entry_buf;
    call_route_hdr.call_state_9445 = 0x2f;
    if (call_mode_flags_9464 & 0x10) {
        for (i = 0; i < route_list_count; i++) {
            if (!(route_list.a0[i][1] & 1)) {
                line_rec_cur_ptr.p = route_entry_pool.raw + route_list.a0[i][0];
                n = line_rec_cur_ptr.p[5];
                if ((line_rec_cur_ptr.p[3] & 0xf0) == 0x10) {
                    if (line_rec_cur_ptr.p[2] & 0x10) {
                        dial_digit_cursor += n;
                        line_rec_cur_ptr.p = route_entry_pool.raw + (line_rec_cur_ptr.p + 6)[n];
                        while ((line_rec_cur_ptr.p[3] & 0xf0) == 0x10) {
                            for (n = 0; n < line_rec_cur_ptr.p[5]; n++)
                                *dst++ = (line_rec_cur_ptr.p + 6)[n];
                            if (call_route_hdr.call_state_9445 == 0x2f)
                                call_route_hdr.call_state_9445 = line_rec_cur_ptr.p[4];
                            line_rec_cur_ptr.p = route_entry_pool.raw + (n = line_rec_cur_ptr.p[1]);
                            if (n != 0)
                                continue;
                            break;
                        }
                    } else {
                        dial_digit_cursor += n;
                        if (call_route_hdr.call_state_9445 == 0x2f)
                            call_route_hdr.call_state_9445 = line_rec_cur_ptr.p[4];
                    }
                } else {
                    while (n-- > 0)
                        *dst++ = *dial_digit_cursor++;
                    if (call_route_hdr.call_state_9445 == 0x2f)
                        call_route_hdr.call_state_9445 = line_rec_cur_ptr.p[4];
                }
            }
        }
        while (*dial_digit_cursor)
            *dst++ = *dial_digit_cursor++;
    }
    if ((call_class_a.type & 0x0f) == 8)
        call_route_hdr.call_state_9445 = (call_route_hdr.call_state_9445 & 0xf0) | 3;
}

uint8_t call_flag_bit_test(void)
{
    uint8_t v;
    uint8_t mask;

    mask = 1;
    if (call_mode_sel_code == 0xff)
        return 1;
    if (card_type_idx < 8) {
        mask <<= card_type_idx;
        v = rec33_table.rows[call_mode_arg_942b][3];
    } else if (card_type_idx < 0x10) {
        mask <<= card_type_idx - 8;
        v = *(rec33_table.rows[call_mode_arg_942b] + 1 + 1 + 1 + 1);
    } else if (card_type_idx < 0x18) {
        mask <<= card_type_idx - 16;
        v = *(rec33_table.rows[call_mode_arg_942b] + 1 + 1 + 1 + 1 + 1);
    } else {
        mask <<= card_type_idx - 24;
        v = *(rec33_table.rows[call_mode_arg_942b] + 1 + 1 + 1 + 1 + 1 + 1);
    }
    return (v & mask) ? 1 : 0;
}

uint8_t call_dial_marker_build(uint8_t *p)
{
    uint8_t t;
    *p++ = 1;
    *p++ = 0x0a;
    if ((carrier_code_nibbles.b.call_dial_marker_byte & 0x0f) != 0x0e)
        *p++ = 1;
    t = carrier_code_nibbles.b.lo & 0xf0;
    t = t >> 4;
    if (t & 0x0f)
        *p++ = t & 0x0f;
    else
        *p++ = 0x0a;
    if (carrier_code_nibbles.b.lo & 0x0f)
        *p++ = carrier_code_nibbles.b.lo & 0x0f;
    else
        *p++ = 0x0a;
    t = carrier_code_nibbles.b.call_dial_marker_byte & 0xf0;
    t = t >> 4;
    if (t & 0x0f)
        *p++ = t & 0x0f;
    else
        *p++ = 0x0a;
    if ((carrier_code_nibbles.b.call_dial_marker_byte & 0x0f) != 0x0e) {
        if (carrier_code_nibbles.b.call_dial_marker_byte & 0x0f)
            *p++ = carrier_code_nibbles.b.call_dial_marker_byte & 0x0f;
        else
            *p++ = 0x0a;
    }
    return (carrier_code_nibbles.b.call_dial_marker_byte & 0x0f) != 0x0e ? 1 : 0;
}

/* route_list_find_type: a route routine between call routines -- the ROM places it here (link order kept) */

uint8_t route_list_find_type(uint8_t *digits, uint8_t hi, uint8_t lo, uint8_t *pos, uint8_t *idx)
{
    uint8_t off;
    uint8_t start;
    uint8_t i;
    uint8_t found;

    off = *pos;
    start = *idx;
    found = 0;
    for (i = start; i < route_list_count; i++) {
        if (!(route_list.a0[i][1] & 1)) {
            line_rec_cur_ptr.p = route_entry_pool.raw + route_list.a0[i][0];
            if ((line_rec_cur_ptr.p[3] & 0xf0) == hi
                && ((line_rec_cur_ptr.p[3] & 0x0f) == lo || (line_rec_cur_ptr.p[3] & 0x0f) == 0x0f)) {
                *idx = i;
                *pos = off;
                found = 1;
            } else {
                off += line_rec_cur_ptr.p[5];
            }
        }
    }
    return found;
}

void call_dial_rec_flags_build(void)
{
    uint8_t i;
    uint8_t j;
    uint8_t *dst;
    uint8_t buf[0x34];

    ram_u8_c11e = 0;
    call_msg_digit_buf.line_flags_93cc = 0;
    call_msg_flags = 0x20;
    call_mode_flags_9464 = 0;
    call_flags_a = 0;
    call_dial_record_type_flag = 0;
    memset(buf, 0, 0x34);
    dst = buf;
    dial_digit_cursor = dial_digit_buf;
    for (i = 0; i < route_list_count; i++) {
        if (!(route_list.a0[i][1] & 1)) {
            line_rec_cur_ptr.p = route_entry_pool.raw + route_list.a0[i][0];
            if ((line_rec_cur_ptr.p[3] & 0xf0) == 0x10) {
                call_msg_digit_buf.line_flags_93cc |= 4;
                ram_u8_c11e = line_rec_cur_ptr.p[5];
                if (line_rec_cur_ptr.p[2] & 0x20) {
                    call_msg_flags |= 8;
                    if (call_class_a.type != 0x0b)
                        call_class_a.type = (call_class_a.type & 0xf0) | 8;
                } else {
                    call_msg_flags |= 0x10;
                }
            }
            if ((line_rec_cur_ptr.p[3] & 0xf0) != 0x30) {
                dial_digit_cursor += line_rec_cur_ptr.p[5];
            } else {
                if ((line_rec_cur_ptr.p[3] & 0xf0) == 0x30) {
                    if ((line_rec_cur_ptr.p[3] & 0x0f) == 1) {
                        ctrl_code_translate_copy(route_triple_a, dial_digit_cursor, 3);
                        call_msg_digit_buf.line_flags_93cc |= 1;
                    }
                    if ((line_rec_cur_ptr.p[3] & 0x0f) == 2) {
                        ctrl_code_translate_copy(route_triple_b, dial_digit_cursor, 3);
                        call_mode_flags_9464 |= 4;
                        call_msg_digit_buf.line_flags_93cc |= 2;
                    }
                }
                for (j = 0; j < line_rec_cur_ptr.p[5]; j++)
                    *dst++ = *dial_digit_cursor++;
            }
            if (call_class_a.type == 0x2f)
                call_class_a.type = line_rec_cur_ptr.p[4];
            if ((call_class_a.type & 0x0f) == 0x0b && call_dial_rec_byte == 0x2f)
                call_dial_rec_byte = line_rec_cur_ptr.p[4];
            call_mode_flags_9464 |= line_rec_cur_ptr.p[2] & 0x30;
            if (line_rec_cur_ptr.p[2] & 8)
                call_mode_flags_9464 &= 0xfe;
            if (line_rec_cur_ptr.p[2] & 0x40)
                call_mode_flags_9464 |= 1;
            if (line_rec_cur_ptr.p[4] & 0x80)
                call_mode_flags_9464 |= 2;
            if ((line_rec_cur_ptr.p[3] & 0xf0) == 0x20) {
                call_flags_a |= 8;
                call_dial_record_type_flag = 0;
            }
            if ((line_rec_cur_ptr.p[3] & 0xf0) == 0x40) {
                call_flags_a |= 8;
                call_dial_record_type_flag = 1;
            }
        }
    }
    if (call_flags_a & 8)
        call_msg_flags |= 1;
    switch (call_class_a.type & 0x0f) {
    case 4:
        if (!(call_mode_flags_9464 & 2))
            call_class_a.type = (call_class_a.type & 0xf0) | 3;
        break;
    case 8:
        break;
    }
    while (*dial_digit_cursor)
        *dst++ = *dial_digit_cursor++;
    call_record_build(buf);
}

/* event_need_more: a event routine between call routines -- the ROM places it here (link order kept) */

void event_need_more(void)
{
    extern void context_push(uint8_t task, uint16_t events, uint8_t arg);
    periph_txq_put_char(0x2d);
    periph_txq_put_char(0x36);
    periph_txq_put_char(0x40);
    context_push(TASK_UI_CALL_SCREEN, 8, 0);                 /* 032a(0x10, 8, 0) */
    call_state = 3;                            /* ld a,3; ld (952a),a -- A=3 is the store, not a return */
}

uint8_t call_line_rec_plain_test(uint8_t v)
{
    if ((line_records.rows[v][3] >> 4) == 0) {
        if (line_records.rows[v][0] & 0x40)
            return 0;
        return 1;
    }
    return 0;
}

void call_slot_start_or_busy_context(uint8_t slot)
{
    if (line_records.rows[slot][0] & 0x40)
        context_push(TASK_UI_CALL_SCREEN, 2, 0);
    else {
        nibble_unpack(line_records.rows[slot] + 3, dial_digit_cursor, 0x10);
        route_dig_merge_flags(dial_digit_cursor, 3);
        event_need_more();
    }
}

void call_line_slot_select_start(uint16_t flags, uint8_t slot)
{
    if (flags & 2) {
        ui_call_screen_tab_index = slot;
        call_line_rec_in_use = 1;
        if (line_records.rows[ui_call_screen_tab_index][0] & 0x40) {
            context_push(TASK_UI_CALL_SCREEN, 2, 0);
            call_flags_9466 |= 4;
            call_slot_busy_check();
            return;
        }
        dial_digit_cursor = dial_digit_buf;
        nibble_unpack(line_records.rows[ui_call_screen_tab_index = slot] + 3, dial_digit_cursor, 0x10);
        if (line_records.rows[ui_call_screen_tab_index][0] & 4) {
            call_flags_a |= 8;
            context_push(TASK_UI_CALL_SCREEN, 1, 0);
            call_msg_digit_buf.call_route_step_idx = 3;
            dialstr_stack_top_check(0x30, dial_digit_cursor);
        } else {
            call_flags_9466 |= 4;
            context_push(TASK_UI_CALL_SCREEN, 2, 0);
        }
    }
    if (flags & 4) {
        if (line_records.rows[ui_call_screen_tab_index][0x37] & 8) {
            if (craft_session_active == 1) {
                aux_dev_reset_list(0);
                aux_dev_capture_active_flag = 0;
            } else {
                ram_u8_9804 = 0;
                task_clear_flags(TASK_CALL_STATE_EVENT, 3);
                ram_u8_bf2a = 0;
                ram_u8_bf29 = 0;
                craft_session_active = 1;
                call_reset_to_idle();
                context_push(TASK_CALL_STATE, 1, 0x0c);
                context_push(TASK_CALL_STATE, 1, 0x0c);
                call_line_rec_in_use = 1;
                call_flags_9466 |= 4;
            }
        } else {
            dialstr_stack_top_check(0x210, dial_digit_cursor);
        }
    }
}

void call_state_key_noop(uint16_t key) { (void)key; }
