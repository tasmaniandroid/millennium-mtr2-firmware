/* CALREC.C -- Call record setup/build/publish; call slot busy far-b3c check. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 2d, logical 6586-68F5; 4 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void call_rec_tmp_nv_byte_copy(uint8_t *p);
extern void opt0_latched_set_if_on();
extern void opt_flag_set_bit7_cond();
extern void packed_digits_append_keyed(uint8_t *d, uint8_t *s, uint8_t n, uint8_t key);

#include "TIMERREQ.H"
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
#include "AUXDEV.H"
#include "CALPHNRM.H"
#include "CALREC.H"
#include "CALROUTE.H"
#include "NCCSESS.H"





/* ---- functions this module calls ---- */

extern void call_phase_nibble_validate(uint8_t a, uint8_t b);
extern uint8_t call_route_select_index(uint8_t k);
extern void ctrl_code_translate_copy(uint8_t *d, uint8_t *s, uint16_t n);
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void *memset_alt(void *d, uint8_t v, uint16_t n);
extern void packed_digits_append_bcd(uint8_t *d, uint8_t *s, uint16_t n);

/* ---- functions defined in this module ---- */
void call_slot_busy_check(void);
void call_record_setup(void);
void call_record_build(void);
void call_record_publish(void);

void call_slot_busy_check(void)
{
    uint8_t busy;

    if (call_flags_9466 & 4) {
        if (line_records.raw[(uint16_t)ui_call_screen_tab_index * (uint16_t)0x39] & 0x40) {
            busy = 1;
        } else {
            switch (call_mode_9465 & 0xf) {
            case 1:
            case 2:
            case 0xb:
            case 0xf:
                busy = 0;
                break;
            default:
                busy = 1;
                break;
            }
        }
        if (busy)
            call_phase_nibble_validate(2, 7);
    }
}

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
    if (dial_pack_flags_9586 & 0x40) {
        if (call_mode_flags_9464 & 2)
            cdr_accum_state_flags |= 8;
    }
}

void call_record_build(void)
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
    memset_alt(dial_digits.raw, 0xee, 10);
    memset_alt(call_rec_dial_digits.raw, 0xee, 10);
    memset_alt(buf, 0x0e, 0x14);
    if (!(cdr_accum_state_flags & 2)) {
        if (route_triple_a[0] == 0) {
            read_b2a3_b2a4_pair_delay(buf);
            if (route_triple_b[0] == 0) {
                ctrl_code_translate_copy(buf + 3, route_scratch_a.raw, 0x11);
                packed_digits_append_keyed(dial_digits.raw, buf, 0x14, 0x0e);
            } else {
                memcpy(buf + 3, &route_triple_b[0], 3);
                packed_digits_append_keyed(dial_digits.raw, buf, 6, 0x0e);
                packed_digits_append_bcd(dial_digits.f.cdr_call_digits_bcd, route_scratch_a.f.call_record_digits_buf, 0x0e);
            }
        } else {
            packed_digits_append_bcd(dial_digits.raw, route_scratch_a.raw, 0x14);
        }
    } else {
        packed_digits_append_bcd(dial_digits.raw, route_scratch_a.raw, 0x14);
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
