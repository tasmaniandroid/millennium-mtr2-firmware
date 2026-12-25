/* CDRREC.C -- CDR open/close record commit and call record build; cDR open-record stage. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 39, logical 75C4-7CF5; 5 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void cdr_summary_accumulate_b();
extern void ring_rec_commit_and_notify(uint16_t entry, const uint8_t *rec, uint8_t flag);
extern void cdr_post_commit();
extern uint8_t nibble_insert_bounded();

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
#include "CDR.H"



#include "CPUZ180.H"                 /* di()/ei()/outp() _asm intrinsics */
#include "AUXDEV.H"
#include "CALPHNRM.H"
#include "CDRREC.H"
#include "CDRRESET.H"
#include "CDRSUM.H"
#include "DIGPACK.H"
#include "KUTIL.H"
#include "PERTXQ.H"


/* ---- functions this module calls ---- */

extern void *_memcpy();
extern void *_memset();
extern void error_report_alt();
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void * memset();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint16_t  ring_poll_pending_flush();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void *ring_poll_pending_flush_alt();
extern void seconds_to_duration3(uint32_t *a, uint8_t *b);
extern uint8_t sum8_buf_alt(uint8_t *p, uint16_t n);

/* ---- functions defined in this module ---- */
void cdr_open_record_stage(void);
void cdr_open_record_commit(uint8_t arg);
void cdr_call_record_build(uint32_t arg);
uint8_t stats_flags_active_test(void);
void cdr_close_record_commit(uint8_t arg);

void cdr_open_record_stage(void)
{
    rec_b2d6_hdr.w = 0;
    cdr_flags_98c8 = 0;
    if (ring_poll_pending_flush_alt(0x9aa0) == 0) {
        if (call_dial_flags_aab9 & 1)
            return;
        error_report_alt(0x1c28);
    }
    memset((uint8_t *)&cdr_open_record_buf, 0, 0x3b);
    memcpy(((uint8_t *)&cdr_open_record_buf + 34), rtc_date_time_bytes.raw, 6);
    *(volatile uint16_t *)0xb3b1 = call_charge_seq_counter;
    rec_b2d6_hdr.w = 0xb391;
    cdr_open_record_buf.cdr_open_rec_type_byte = 0x35;
    ((uint8_t *)&cdr_open_record_buf)[0] = sum8_buf(&cdr_open_record_buf.cdr_open_rec_type_byte, 0x3a);
}

void cdr_open_record_commit(uint8_t arg)
{
    uint16_t p;

    if (call_msg_digit_buf.cdr_rec_valid_flag) {
        if (!(ring_flags_a829 & 1)) {
            if ((call_mode_9465 & 0x0f) == 1 || (call_mode_9465 & 0x0f) == 2)
                rec_b2d6_hdr.w = 0;
        }
    } else {
        if (!(ui_cardslot_flags.b.lo & 0x20))
            rec_b2d6_hdr.w = 0;
    }
    if (!(ring_flags.b.lo & 0x20) || arg || !rec_b2d6_hdr.w || 0xb391 != rec_b2d6_hdr.w) {
        rec_b2d6_hdr.w = 0;
    } else if ((ring_flags_a829 & 0x1c) && ((call_mode_9465 & 0x0f) < 3 || (call_mode_9465 & 0x0f) == 0x0b || (call_mode_9465 & 0x0f) == 0x0f)) {
        rec_b2d6_hdr.w = 0;
    } else if ((ring_flags_a829 & 0x18) && call_mode_9465 == 0x33 && !call_msg_digit_buf.cdr_rec_valid_flag) {
        rec_b2d6_hdr.w = 0;
    } else {
        if (!(p = ring_poll_pending_flush(&cdr_list_ring.f))) {
            rec_b2d6_hdr.w = 0;
            error_report(0x2030);
        } else {
            cdr_open_record_buf.cdr_open_call_type = call_mode_9465;
            call_phase_update_by_event(&cdr_open_record_buf.cdr_open_call_type, &call_class_a.status, 1);
            switch (call_phase) {
            case 3:
                call_flags_9466 |= 1;
                break;
            case 1:
                call_flags_9466 = call_flags_9466;
                break;
            case 0x10:
                call_flags_9466 |= 8;
                break;
            }
            if (call_flags_9540 & 2)
                call_flags_9466 |= 0x20;
            cdr_open_record_buf.cdr_open_rec_flags |= call_flags_9466;
            cdr_open_record_buf.cdr_open_msg_flags |= call_msg_flags;
            memcpy(cdr_open_record_buf.cdr_open_card_digits, card_digits, 10);
            if (call_mode_flags_9464 & 2)
                cdr_open_record_buf.cdr_open_rec_flags |= 2;
            memcpy(cdr_open_record_buf.cdr_open_dial_digits, dial_digits.raw, 8);
            if ((uint16_t)(cdr_open_record_buf.cdr_open_dial_digits[0] & 0xf0) != 0xe0)
                memcpy(cdr_open_record_buf.cdr_open_route_code, cdr_field_946e, 2);
            else
                memset(cdr_open_record_buf.cdr_open_route_code, 0xee, 2);
            cdr_open_record_buf.cdr_open_v_copy = call_setup_sel_index;
            cdr_open_record_buf.cdr_open_status_flags = card_slot_aux_byte;
            memcpy(cdr_open_record_buf.cdr_open_auth_stage, auth_stage, 8);
            if (cdr_flags_9468 & 2) {
                if ((uint16_t)(cdr_open_record_buf.cdr_open_dial_digits[0] & 0xf0) != 0xe0) {
                    nibble_insert_bounded(cdr_open_record_buf.cdr_open_dial_digits, 0x10, cdr_field_ptr_946c, 4, 0, 0x0e);
                    cdr_open_record_buf.cdr_open_status_flags |= 0x40;
                }
            }
            if (ui_dial_flag0_test())
                cdr_open_record_buf.cdr_open_status_flags |= 0x80;
            cdr_open_record_buf.cdr_open_rec_type_byte = 0x35;
            if (call_mode_sel_code == 0xff && !(call_flags_a & 8))
                cdr_open_record_buf.cdr_open_mode_sel = 0;
            else
                cdr_open_record_buf.cdr_open_mode_sel = call_mode_sel_code;
            cdr_open_record_buf.cdr_open_charge_acc_b = call_charge_accum_b;
            cdr_open_record_buf.cdr_open_charge_acc_a = call_charge_accum_a;
            timer_now.l = *(uint32_t *)((uint8_t *)rec_b2d6_hdr.w + 0x37);
            timer_now.b.b3 = 0;
            seconds_to_duration3(&timer_now.l, cdr_open_record_buf.cdr_open_duration3);
            cdr_summary_accumulate_b(&cdr_open_record_buf.cdr_open_rec_type_byte, 0);
            if ((ring_flags_a829 & 0x10) && cdr_flag_filter(call_mode_9465) && !call_msg_digit_buf.cdr_rec_valid_flag)
                p = 0;
            else
                ring_rec_commit_and_notify(p, &cdr_open_record_buf.cdr_open_rec_type_byte, 1);
            rec_b2d6_hdr.w = 0;
            cdr_post_commit();
        }
    }
    call_msg_digit_buf.cdr_rec_valid_flag = 0;
}

void cdr_call_record_build(uint32_t arg)
{
    rec_b2d8_hdr.p = 0;
    rec_b2d6_hdr.w = 0;
    if (!ring_poll_pending_flush(&cdr_list_ring.f)) {
        if (call_dial_flags_aab9 & 1)
            return;
        error_report(0x1c28);
    }
    memset(cdr_call_record_buf.raw, 0, 0x3b);
    cdr_call_record_buf.f.cardslot_timestamp_seconds = arg;
    memcpy(cdr_call_record_buf.f.cdr_call_date_time6, rtc_date_time_bytes.raw, 6);
    cdr_call_record_buf.f.cdr_call_type = call_mode_9465;
    if (call_phase != 3) {
        call_flags_9466 = call_flags_9466;
        if (call_phase == 0x10)
            call_flags_9466 |= 8;
    } else
        call_flags_9466 |= 1;
    cdr_call_record_buf.f.cdr_record_flags_b3ce |= call_flags_9466;
    cdr_call_record_buf.f.cdr_flags_b400 |= call_msg_flags;
    cdr_call_record_buf.f.cdr_record_header_byte[0] = 0x35;
    cdr_call_record_buf.f.cdr_record_byte_b3d9 = call_mode_sel_code;
    if (dial_pack_flag_953f == 0)
        memcpy(cdr_call_record_buf.f.cdr_call_card_digits, card_digits, 10);
    else
        memcpy(cdr_call_record_buf.f.cdr_call_card_digits, card_digits, 10);
    cdr_call_record_buf.f.cdr_call_charge_word = call_charge_seq_counter;
    if (call_mode_flags_9464 & 2)
        cdr_call_record_buf.f.cdr_record_flags_b3ce |= 2;
    memcpy(cdr_call_record_buf.f.cdr_record_type_nibble_field, dial_digits.raw, 10);
    cdr_call_record_buf.f.cdr_call_v_copy = call_setup_sel_index;
    cdr_call_record_buf.f.cdr_flags_b401 = card_slot_aux_byte;
    if ((dial_digits.raw[0] & 0xf0) == 0xc0)
        cdr_call_record_buf.f.cdr_flags_b401 |= 0x40;
    memcpy(cdr_call_record_buf.f.cdr_call_auth_stage, auth_stage, 8);
    cdr_call_record_buf.raw[0] = sum8_buf_alt(&cdr_call_record_buf.f.cdr_record_header_byte[0], 0x3a);
    rec_b2d8_hdr.p = cdr_call_record_buf.raw;
    ncc_dla_state_flags.b.lo |= 8;
}

/* stats_flags_active_test: a stats routine between cdr routines -- the ROM places it here (link order kept) */

uint8_t stats_flags_active_test(void)
{
    return (ring_flags_a829 & 0x0d) ? 1 : 0;
}

void cdr_close_record_commit(uint8_t arg)
{
    void *entry;

    if (cdr_pending_flags_983c & 1)
        return;
    cdr_pending_flags_983c |= 1;
    if (call_msg_digit_buf.cdr_rec_valid_flag && (rec_b2d8_hdr.p == 0 || rec_b2d8_hdr.p != cdr_call_record_buf.raw) && rec_b2d6_hdr.p == (uint8_t *)&cdr_open_record_buf) {
        arg = 0;
        cdr_open_record_commit(arg);
    }
    if (rec_b2d8_hdr.p == 0 || rec_b2d8_hdr.p != cdr_call_record_buf.raw) {
        rec_b2d8_hdr.p = 0;
        cdr_open_record_commit(arg);
        cdr_pending_flags_983c &= 0xfe;
        return;
    }
    rec_b2d6_hdr.p = 0;
    if ((entry = ring_poll_pending_flush_alt(cdr_list_ring.raw)) == 0) {
        rec_b2d8_hdr.p = 0;
        error_report_alt(0x2030);
    } else {
        if (cdr_flags_9468 & 2) {
            if ((uint16_t)(cdr_call_record_buf.f.cdr_record_type_nibble_field[0] & 0xf0) != 0xe0) {
                nibble_insert_bounded(&cdr_call_record_buf.f.cdr_record_type_nibble_field[0], 0x10, cdr_field_ptr_946c, 4, 0, 0x0e);
                cdr_call_record_buf.f.cdr_flags_b401 |= 0x40;
            }
        }
        if ((uint16_t)(cdr_call_record_buf.f.cdr_record_type_nibble_field[0] & 0xf0) != 0xe0)
            _memcpy(cdr_call_record_buf.f.cdr_record_2byte_field, cdr_field_946e, 2);
        else
            _memset(cdr_call_record_buf.f.cdr_record_2byte_field, 0xee, 2);
        if (cdr_call_record_buf.f.cdr_record_header_byte[0] == 0x35) {
            cdr_call_record_buf.f.cdr_close_charge_acc_b = ((int32_t)call_charge_accum_b);
            cdr_call_record_buf.f.cdr_close_charge_acc_a = ((int32_t)call_charge_accum_a);
        }
        if (cdr_flags_98c8 & 0x10)
            *(int32_t *)(rec_b2d8_hdr.p + 0x37) = cardslot_time_rounded;
        if (ui_dial_flag0_test())
            cdr_call_record_buf.f.cdr_flags_b401 |= 0x80;
        timer_now.sl = *(int32_t *)(rec_b2d8_hdr.p + 0x37);
        timer_now.b.b3 = 0;
        if (ncc_dla_state_flags.b.lo & 2)
            timer_now.sl = timer_now_adjust.sl * 0x174c / 0x1770 + timer_now.sl;
        seconds_to_duration3(&timer_now.sl, cdr_call_record_buf.f.cdr_record_buf_b3f4);
        if (call_flags_9540 & 2)
            cdr_call_record_buf.f.cdr_record_flags_b3ce |= 0x20;
        if (call_phase == 0x10 && (call_flags_952c & 1))
            cdr_call_record_buf.f.cdr_flags_b400 |= 4;
        if (cdr_flag_filter(call_mode_9465) && (!cdr_call_record_buf.f.cdr_record_byte_b3d9 || cdr_call_record_buf.f.cdr_record_byte_b3d9 == 0xff)) {
            cdr_summary_accumulate_b(&cdr_call_record_buf.f.cdr_record_header_byte[0], 0);
            if (cdr_pending_flag_991f || (cdr_flags_98c8 && stats_flags_active_test()))
                ring_rec_commit_and_notify(entry, &cdr_call_record_buf.f.cdr_record_header_byte[0], 0);
            else
                entry = 0;
        } else {
            ring_rec_commit_and_notify(entry, &cdr_call_record_buf.f.cdr_record_header_byte[0], 0);
        }
        rec_b2d8_hdr.p = 0;
        cdr_post_commit();
    }
    cdr_pending_flag_991f = 0;
    ncc_dla_state_flags.b.lo &= 0xf7;
    cdr_pending_flags_983c &= 0xfe;
}
