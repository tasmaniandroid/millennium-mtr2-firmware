/* CALCLTBL.C -- Call class table scan/lookup, term checks, timing fetch, state-11 enter, event-code by 9xxx.
 * 11 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void call_rec_tmp_nv_byte_copy(uint8_t *p);
extern void opt0_latched_set_if_on();
extern void opt_flag_set_bit7_cond();
extern void packed_digits_append_keyed(uint8_t *d, uint8_t *s, uint8_t n, uint8_t key);

#include "BUFPOOL.H"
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

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "AUXSTAGE.H"
#include "CALCLTBL.H"
#include "CALPHNRM.H"
#include "CALROUTE.H"
#include "KIPC.H"
#include "NCCSESS.H"
#include "PERLINK.H"
#include "RATTARIF.H"
#include "SWPCTL.H"
#include "UIMODE.H"

#include <STRING.H>

/* ---- functions this module calls ---- */

extern void ctrl_code_translate_copy(uint8_t *d, uint8_t *s, uint16_t n);
extern void packed_digits_append_bcd(uint8_t *d, uint8_t *s, uint16_t n);
extern void periph_txq_put_char(uint8_t ch);

/* ---- functions defined in this module ---- */
void call_record_setup(void);
void call_record_build(uint8_t *digits);
void call_record_publish(void);
void call_wait_in_substate_23(void);
uint8_t call_timing_fetch(void);
uint8_t term_check_b(void);
uint8_t term_check_a(void);
uint8_t call_class_table_scan(uint16_t code);
uint16_t call_class_table_lookup(uint8_t code);
void call_state_enter_11(void);
void call_evcodes_29_2a_28_arg(uint8_t a);

void call_record_setup(void)
{
    if (call_phase == 0x10) {
        dial_pack_flag_953f = 0;
        cdr_accum_state_flags &= 0xfe;
        cdr_accum_state_flags |= 0x20;
        cdr_pin_digits_rec.raw[0] = 0xee;
        cdr_pin_digits_rec.f.cdr_swipe_flag2_empty = 0xee;
        cdr_card_digits2_rec.raw[0] = 0xee;
        cdr_card_digits2_rec.f.cdr_swipe_flag_empty = 0xee;
    }
    opt_flag_set_bit7_cond();
    if (dial_pack_flag_953f == 0)
        memcpy(cdr_card_digits_rec, card_digits, 0x0a);
    else
        memcpy(cdr_card_digits_rec, card_swipe_field_buf, 0x14);
    ram_u8_b4f7 = 2;
    cdr_card_slot_aux_byte = card_slot_aux_byte;
    if (call_mode_flags_9464 & 2) {
        cdr_accum_state_flags |= 2;
        if (call_mode_flag_a5a2)
            dial_class_variant = 2;
        else
            dial_class_variant = 1;
    }
    cdr_call_record_byte = call_route_select_index(cdr_call_mode_code);
    if (call_flags_9540 & 2)
        cdr_accum_state_flags |= 0x10;
    if ((call_class_a.type & 0x0f) != 8)
        cdr_call_mode_code = call_class_a.type;
    else
        cdr_call_mode_code = (call_class_a.type & 0xf0) | 3;
    call_phase_update_by_event(&cdr_call_mode_code, &call_class_a.status, 3);
    if (call_flags_9466 & 0x80)
        cdr_accum_state_flags |= 4;
}

void call_record_build(uint8_t *digits)
{
    uint8_t buf[20];
    uint8_t c;

    if (call_mode_sel_code == 0xff) {
        if (call_route_index_sel == 0xff) {
            if (dial_class_variant == 2)
                c = rate_triple_0.f.cdr_accum_byte_cfg;
            else
                c = 0;
        } else
            c = call_route_index_sel;
    } else
        c = call_mode_sel_code;
    if (call_mode_flags_9464 & 2)
        cdr_accum_state_flags |= 2;
    if (call_flags_9466 & 0x80)
        cdr_accum_state_flags |= 4;
    memset(dial_digits.raw, 0xee, 10);
    memset(call_rec_dial_digits.raw, 0xee, 10);
    memset(buf, 0x0e, 0x14);
    if (!(cdr_accum_state_flags & 2)) {
        if (route_triple_a[0] == 0) {
            read_b2a3_b2a4_pair_delay(buf);
            if (route_triple_b[0] == 0) {
                ctrl_code_translate_copy(buf + 3, digits, 0x11);
                packed_digits_append_keyed(dial_digits.raw, buf, 0x14, 0x0e);
            } else {
                memcpy(buf + 3, &route_triple_b[0], 3);
                packed_digits_append_keyed(dial_digits.raw, buf, 6, 0x0e);
                packed_digits_append_bcd(dial_digits.f.cdr_call_digits_bcd, digits + 3, 0x0e);
            }
        } else {
            packed_digits_append_bcd(dial_digits.raw, digits, 0x14);
        }
    } else {
        packed_digits_append_bcd(dial_digits.raw, digits, 0x14);
    }
    memcpy(call_rec_dial_digits.raw, dial_digits.raw, 10);
    cdr_call_record_byte = c;
}

void call_record_publish(void)
{
    uint8_t tmp;

    call_rec_pub_const_3f = 0x3f;
    call_rec_pub_flag_bit1 = (call_mode_flags_9464 & 2) ? 1 : 0;
    if (call_rec_pub_flag_bit1) {
        if (call_mode_flag_a5a2)
            dial_class_variant = 2;
        else
            dial_class_variant = 1;
    }
    call_mode_param_b49d[0] = call_class_a.type;
    switch (call_class_a.type & 0xf) {
    case 0xb:
        call_mode_param_b49d[0] = call_dial_rec_byte;
        break;
    case 8:
        call_mode_param_b49d[0] = (call_class_a.type & 0xf0) | 3;
        break;
    }
    call_phase_update_by_event(&call_mode_param_b49d[0], &call_class_a.status, 3);
    call_rec_tmp_nv_byte_copy(&tmp);
    call_rec_pub_tmp_byte = tmp;
    call_rec_pub_route_index = call_route_select_index(call_mode_param_b49d[0]);
    memcpy(call_rec_pub_date6, rtc_date_time_bytes.raw, 6);
    opt0_latched_set_if_on();
    call_rec_pub_flags |= 1;
}

void call_wait_in_substate_23(void)
{
    if (call_sub_state != 0x24)
        return;
    while (call_msg_pending_w == 0 && !(ui_prompt_mode_flags & 0x0110))
        tariff_table_fsm_step(0x87);
}

uint8_t call_timing_fetch(void)
{
    uint8_t buf[14];
    if ((ui_prompt_mode_flags & 2) || !(call_event_flags & 0x80)) {
        ui_template_value_u32 = 0;
        call_timing_msg_w = 0xffff;
        if (!(ui_prompt_mode_flags & 0x10)) {
            memcpy(buf, call_timing_block, 14);
            tariff_table_fsm_step(7);
            ui_template_value_u32 = call_timing_word_b;
            call_timing_msg_w = call_timing_word_a;
            memcpy(call_timing_block, buf, 14);
        }
        return 1;
    }
    return 0;
}

uint8_t term_check_b(void)
{
    periph_phase_request_push(7);
    return 1;
}

uint8_t term_check_a(void)
{
    swipe_disable();
    return 1;
}

uint8_t call_class_table_scan(uint16_t code)
{
    uint8_t r = 0xff;
    uint8_t i;
    uint16_t x;
    uint16_t w;
    dial_class_flags_942c = 0;
    for (i = 0; i < 0x21; i++) {
        ((uint8_t *)&w)[0] = rec33_table.rows[i][1];
        ((uint8_t *)&w)[1] = rec33_table.rows[i][2];
        x = w;
        if (x == code) {
            r = rec33_table.rows[i][0];
            dial_class_flags_942c = rec33_table.rows[i][0x1c];
            call_mode_arg_942b = i;
            break;
        }
    }
    return r;
}

uint16_t call_class_table_lookup(uint8_t code)
{
    uint16_t result = 0;
    int      i;
    uint16_t w;

    dial_class_flags_942c = 0;
    if (code == 0xff)
        return result;
    for (i = 0; i < 0x21; i++) {
        if (code == rec33_table.rows[i][0]) {
            ((uint8_t *)&w)[0] = rec33_table.rows[i][1];
            ((uint8_t *)&w)[1] = rec33_table.rows[i][2];
            result = w;
            dial_class_flags_942c = rec33_table.rows[i][0x1c];
            call_mode_arg_942b = (uint8_t)i;
            break;
        }
    }
    return result;
}

void call_state_enter_11(void)
{
    if (call_state == 0x0c || call_state == 8 || call_state == 7)
        call_mode_9465 = (call_mode_9465 & 0xf0) | 1;
    call_state = 0x11;
    task_clear_flags_lo4_all(TASK_CALL_STATE);
    periph_txq_put_char(0x2d);
    dla_handoff_flags &= 0xfa;
    if (swipe_sensor_any)
        dla_handoff_flags |= 0x10;
    ram_u8_9804 = 0x10;
    ui_lang_msg_timer_update(0);
}

void call_evcodes_29_2a_28_arg(uint8_t a)
{
    if (a == 1) {
        if (dla_handoff_status == 4) {
            periph_txq_put_char(0x29);
            periph_txq_put_char(0x2a);
            periph_txq_put_char(0x28);
        }
    } else {
        if (dla_handoff_status == 4) {
            periph_txq_put_char(0x29);
            periph_txq_put_char(0x2b);
            periph_txq_put_char(0x28);
        }
    }
}
