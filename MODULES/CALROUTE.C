/* CALROUTE.C -- Call route translate/select/build dial string/finalise; call route rebuild string. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 2a, logical 6DCC-72CE; 8 C function(s).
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
#include "CALL.H"
#include "CALCLTBL.H"
#include "CALDIAL.H"
#include "CALDIGCP.H"
#include "CALROUTE.H"
#include "CALRTINI.H"
#include "CALTONE.H"
#include "DIANUM.H"
#include "DIAPARSE.H"





/* ---- functions this module calls ---- */
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void * memset();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void packed_digits_append_bcd(void *dst, const void *src, uint16_t n);
extern uint8_t route_select_by_rate_mode_alt(uint8_t t);

/* ---- functions defined in this module ---- */
void call_route_translate(void);
void call_route_translate_tail(void);
uint8_t call_route_select_byte(uint8_t k, uint8_t a, uint8_t b, uint8_t c);
void route_select_by_rate_mode(uint8_t v);
uint8_t call_route_select_index(uint8_t k);
void call_build_dial_string(void);
void call_route_finalize(void);
void call_route_rebuild_string(uint8_t sel);

void call_route_translate(void)
{
    uint8_t buf[4];

    if (call_mode_flags_9464 & 2) {
        if (call_mode_flag_a5a2)
            dial_class_variant = 2;
        else
            dial_class_variant = 1;
    }
    if (call_cond_line_flg_bit3_clr() && line_sub == 9)
        call_mode_sel_code = 0;
    else if (!(call_flags_9466 & 0x40) && !dial_class_select()) {
        if (call_flags_a & 1)
            call_route_translate_tail();
        else {
            call_mode_sel_code = call_route_select_index(call_route_hdr.call_state_9445);
            call_build_dial_string();
        }
    }
    memset(cdr_field_946e, 0xee, 2);
    if (dial_class_entry_buf[0] == 1 && dial_class_entry_buf[1] == 0x0a) {
        if (dial_class_entry_buf[2] == 1)
            memcpy(buf, &dial_class_entry_buf[3], 4);
        else {
            buf[0] = 0x0a;
            memcpy(buf + 1, &dial_class_entry_buf[2], 3);
        }
        packed_digits_append_bcd(cdr_field_946e, buf, 4);
    }
}

void call_route_translate_tail(void)
{
    if ((call_class_a.type & 0x0f) == 7 && dial_class_entry_buf[0] == 0x0a && dial_class_entry_buf[1] == 0x0a)
        call_mode_sel_code = rate_triple_0.raw[0];
    else if ((call_flags_a & 8) && (call_flags_9466 & 4))
        call_mode_sel_code = call_route_copy_digits();
    else
        call_mode_sel_code = 0;
    carrier_code_nibbles.w = call_class_table_lookup(call_mode_sel_code);
}

uint8_t call_route_select_byte(uint8_t k, uint8_t a, uint8_t b, uint8_t c)
{
    uint8_t r;
    if (dial_pack_state_9582 == 2) {
        if (call_cond_line_flg_bit3_set())
            r = c;
        else
            r = a;
    } else if (k == 8 || k == 7)
        r = a;
    else
        r = b;
    return r;
}

/* route_select_by_rate_mode: a route routine between call routines -- the ROM places it here (link order kept) */

void route_select_by_rate_mode(uint8_t v)
{
    uint8_t v1;
    uint8_t v2;
    uint8_t v3;
    v1 = 0;
    v2 = 0;
    v3 = 0;
    v &= 0x0f;
    if (dial_class_variant == 2 ||
        (dial_class_variant == 0 && (v == 5 || (v == 6 && call_mode_flag_a5a2 != 0)))) {
        v1 = rate_triple_0.raw[0];
        v2 = rate_triple_0.raw[1];
        v3 = rate_triple_0.f.cdr_accum_byte_cfg;
    } else if (dial_class_variant == 1 ||
        (dial_class_variant == 0 && (v == 4 || (v == 6 && call_mode_flag_a5a2 == 0)))) {
        v1 = rate_triple_1[0];
        v2 = rate_triple_1[1];
        v3 = rate_triple_1[2];
    } else if (v != 9 && v != 0x0a && v != 6) {
        v1 = rate_triple_2[0];
        v2 = rate_triple_2[1];
        v3 = rate_triple_2[2];
    }
    call_route_select_byte(v, v1, v2, v3);
}

uint8_t call_route_select_index(uint8_t k)
{
    uint8_t r;
    k &= 0x0f;
    if (dial_pack_state_9582 == 2 && dial_class_enable_flag != 0) {
        if (call_rate_not2_or_flag_chk() && (dial_class_flags_942c & 0x20) && k != 7)
            r = 0;
        else
            r = call_mode_sel_src;
    } else if (call_mode_sel_code != 0 &&
               (((call_flags_a & 8) && k == 8) || k == 7 ||
                (call_route_index_sel != 0xff && call_alloc_route_code_gate())))
        r = call_route_index_sel;
    else
        r = route_select_by_rate_mode_alt(k);
    return r;
}

void call_build_dial_string(void)
{
    uint8_t *dst;
    uint8_t buf[0x34];
    uint8_t *src;

    dst = buf;
    src = dial_class_entry_buf;
    carrier_code_nibbles.w = call_class_table_lookup(call_mode_sel_code);
    memset(buf, 0, 0x34);
    if (call_mode_sel_code != 0xff) {
        if (call_mode_sel_code) {
            if (call_dial_marker_build(dst) == 0)
                dst += 5;
            else
                dst += 7;
        }
        if (call_flags_a & 8) {
            if (call_dial_record_type_flag == 1)
                src += 7;
            else
                src += 5;
        }
        while (*src)
            *dst++ = *src++;
        memcpy(dial_class_entry_buf, buf, 0x34);
    }
}

void call_route_finalize(void)
{
    uint8_t sel;

    if (!(call_flags_a & 8))
        return;
    if (call_flags_9466 & 4)
        return;
    if (call_line_rec_in_use)
        return;
    if (call_cond_line_flg_bit3_clr()) {
        if (call_coin_route_pending)
            return;
        if (line_sub == 9)
            return;
    }
    sel = call_route_copy_digits();
    if (sel != 0xff) {
        if ((dial_class_variant == 0 && (rec33_table.rows[call_mode_arg_942b][0x1b] & 2)) ||
            (dial_class_variant == 1 && (rec33_table.rows[call_mode_arg_942b][0x1b] & 4)))
            call_route_rebuild_string(sel);
    }
    if (dial_pack_state_9582 == 2 && dial_class_enable_flag != 0)
        carrier_code_nibbles.w = call_class_table_lookup(call_mode_sel_code);
}

void call_route_rebuild_string(uint8_t sel)
{
    uint8_t buf[0x34];
    uint8_t *dst;
    uint8_t idx;

    if (sel == 0xff)
        return;
    memset(buf, 0, 0x34);
    if (call_dial_record_type_flag == 1)
        idx = 7;
    else
        idx = 5;
    dst = buf;
    dial_digit_cursor = dial_digit_buf + idx;
    while (*dial_digit_cursor)
        *dst++ = *dial_digit_cursor++;
    call_flags_a &= 0xf7;
    call_route_index_sel = 0xff;
    if (dial_pack_state_9582 != 2 || dial_class_enable_flag == 0) {
        call_mode_sel_code = 0xff;
        dial_class_flags_942c = 0;
    }
    call_route_buffers_init();
    memcpy(dial_digit_buf, buf, 0x34);
    dialstr_parse_prefix(dial_digit_buf);
    call_dial_rec_flags_build();
    call_dial_buffer_assemble();
}
