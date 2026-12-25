/* RATADJ.C -- Rate adjust (card/class/midcall), rate scaling, coin accounting totals.
 * Window 54, logical 6380-7132; 18 C function(s).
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
#include "DT6.H"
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


#include <STRING.H>


#include "CPUZ180.H"
#include "CALDIAL.H"
#include "FARFETCH.H"
#include "RATADJ.H"
#include "RATTARIF.H"
/* prototypes from CALPHNRM.H, TMRSLOT.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void call_charge_load_record(void);
extern uint8_t call_tariff_prime_remaining(uint8_t flag);







/* ---- functions this module calls ---- */
extern void call_phase_update_by_event(uint8_t *a, const uint8_t *b, uint8_t n);
extern uint8_t  rtc_epoch_to_datetime();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint8_t timer_slot_start(uint8_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t e, uint32_t *f);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
void rate_adj_card_or_cls_apply(void);
void rate_adjust_recalc_midcall(void);
void coin_acct_update_if_enabled(void);
uint8_t rate_time_limit_gate(uint32_t t);
uint16_t rate_value_scale_adjust(uint16_t v, uint8_t s, uint8_t mode);
void coin_acct_reset_totals(void);
void rate_tables_upd(uint8_t a, uint8_t b);
void rate_tables_adjust_signed(int8_t a, int8_t b);
void rate_table_copy_9_bytes(uint8_t idx);
void rate_update_dispatch_by_mode(uint8_t a, uint8_t b, uint8_t mode, uint8_t flags);
uint8_t rate_adjust_from_issuer_entry(uint8_t *p1, uint8_t *p2);
uint8_t rate_modes_both_table_index(uint8_t m);
uint8_t rate_adjust_recalc_needed(m54_pr *p1, uint8_t *p2);
uint8_t rate_tod_period_lookup(uint16_t src, uint8_t cls, uint8_t *out);
uint8_t call_class_nibble(void);
uint8_t rate_index_by_class(uint8_t cls, uint8_t *out1, uint8_t *out2);
uint8_t rate_condition_flag_check(uint8_t flags);
uint8_t coin_acct_update_core(void);

void rate_adj_card_or_cls_apply(void)
{
    uint8_t ok;
    uint8_t mode;
    uint8_t pair[2];

    ok = rate_adjust_from_issuer_entry(pair, &mode);
    if (!(rate_adjust_flags & 0x10)) {
        if (coin_acct_update_core()) {
            if (!ok || rate_modes_both_table_index(mode)) {
                coin_acct_reset_totals();
                rate_adjust_flags |= 0x20;
            }
        }
    }
    if (ok && !rate_modes_both_table_index(mode)) {
        rate_update_dispatch_by_mode(pair[0], pair[1], mode, 3);
        rate_adjust_flags |= 0x20;
    }
}

void rate_adjust_recalc_midcall(void)
{
    m54_pr pair;
    uint8_t mode;
    uint16_t s1;
    uint16_t s2;
    uint16_t s3;
    uint16_t s4;
    uint32_t s5;

    if (call_state == 0x0d && !(ui_prompt_mode_flags & 0x10) && rate_adjust_recalc_needed(&pair, &mode)) {
        s1 = rate_midcall_word_982d;
        s2 = rate_midcall_work_word;
        s3 = rate_midcall_word_981f;
        s4 = call_msg_remaining_i16;
        s5 = call_charge_accum_b;
        if (ui_prompt_mode_flags & 2)
            tariff_blk1.m54_s19_v = tariff_blk2.m54_s19_v;
        else
            rate_elt_cur.m54_s9_v = tariff_blk2.m54_s9_v;
        rate_update_dispatch_by_mode(pair.a, pair.b, mode, 3);
        while (call_msg_remaining_i16 <= 0 && !(ui_prompt_mode_flags & 0x10))
            tariff_table_fsm_step(0x83);
        call_msg_remaining_i16 = s4;
        call_msg_pending_w = 0;
        call_charge_pending = 0;
        while (call_msg_pending_w == 0 && !(ui_prompt_mode_flags & 0x110))
            tariff_table_fsm_step(0x87);
        while (rate_midcall_work_word != s2 && rate_midcall_word_a != 0xffff && call_timing_word_a != 0xffff) {
            tariff_table_fsm_step(0x83);
            if (tariff_step_work_blk.tariff_time_block_index != 0xff)
                call_msg_remaining_i16 -= call_msg_offset_unaligned;
            call_msg_pending_w = 0;
            call_charge_pending = 0;
            tariff_table_fsm_step(0x87);
        }
        rate_midcall_word_982d = s1;
        rate_midcall_work_word = s2;
        rate_midcall_word_981f = s3;
        call_credit_remaining = call_charge_work;
        call_charge_accum_b = s5;
        call_charge_accum_b = call_charge_accum_a - (uint32_t)call_tariff_rate_amount;
        if (rate_midcall_word_9826 == 0xffff || rate_midcall_word_9822 == 0xffff) {
            msg_w_982b -= 6;
            rate_midcall_word_9826 = 0;
            rate_midcall_word_9822 = 0;
            if (ui_prompt_mode_flags & 0x10)
                call_charge_pending = call_charge_step_acc.l;
        }
        ui_prompt_mode_flags &= ~0x10;
    }
}

/* coin_acct_update_if_enabled: a coin routine between rate routines -- the ROM places it here (link order kept) */

void coin_acct_update_if_enabled(void)
{
    if (!(rate_adjust_flags & 0x10) && coin_acct_update_core())
        coin_acct_reset_totals();
}

uint8_t rate_time_limit_gate(uint32_t t)
{
    if ((call_class_a.type == 0x63 || dial_class_variant == 0) && (rate_adjust_flags & 0x30) != 0 && t > call_charge_step_acc.l && call_state != 0)
        return 0;
    return 1;
}

uint16_t rate_value_scale_adjust(uint16_t v, uint8_t s, uint8_t mode)
{
    uint32_t r;

    r = 0;
    if (v) {
        r = (uint32_t)s * v;
        if (mode & 2) {
            if (mode & 1)
                r = (r + 99) / 100;
            else
                r = (r + 50) / 100;
        } else {
            if (mode & 1)
                r = (r + 499) / 500 * 5;
            else
                r = (r + 250) / 500 * 5;
        }
    }
    return (uint16_t)r;
}

/* coin_acct_reset_totals: a coin routine between rate routines -- the ROM places it here (link order kept) */

void coin_acct_reset_totals(void)
{
    ui_prompt_mode_flags &= (uint16_t)~0x0130;
    call_acct_countdown_secs = 0;
    call_charge_pending = 0;
    call_credit_remaining = 0;
    if (call_phase == 0x10)
        call_charge_work = 0;
    call_tariff_prime_remaining(0);
    call_charge_load_record();
}

void rate_tables_upd(uint8_t a, uint8_t b)
{
    uint8_t f = 0;
    if (call_mode_flags_aabe & 0x10) f = 1;
    if (ui_prompt_mode_flags & 2) {
        tariff_blk1.f.rate_adjust_word_a = rate_value_scale_adjust(tariff_blk1.f.rate_adjust_word_a, a, f);
        tariff_blk1.f.rate_adjust_word_b = rate_value_scale_adjust(tariff_blk1.f.rate_adjust_word_b, b, f);
        tariff_blk1.f.rate_adjust_word_c = rate_value_scale_adjust(tariff_blk1.f.rate_adjust_word_c, b, f);
        tariff_load_state = 2;
    } else {
        rate_elt_cur.f.rate_init_charge = rate_value_scale_adjust(rate_elt_cur.f.rate_init_charge, a, f);
        rate_elt_cur.f.rate_addl_charge = rate_value_scale_adjust(rate_elt_cur.f.rate_addl_charge, b, f);
        tariff_load_state = 1;
    }
}

void rate_tables_adjust_signed(int8_t a, int8_t b)
{
    int32_t r;

    if (ui_prompt_mode_flags & 2) {
        r = tariff_blk1.f.rate_adjust_word_a;
        r = r + a;
        if (r < 0)
            r = 0;
        tariff_blk1.f.rate_adjust_word_a = r;
        r = tariff_blk1.f.rate_adjust_word_b;
        r = r + b;
        if (r < 0)
            r = 0;
        tariff_blk1.f.rate_adjust_word_b = r;
        r = tariff_blk1.f.rate_adjust_word_c;
        r = r + b;
        if (r < 0)
            r = 0;
        tariff_blk1.f.rate_adjust_word_c = r;
        tariff_load_state = 2;
    } else {
        r = rate_elt_cur.f.rate_init_charge;
        r = r + a;
        if (r < 0)
            r = 0;
        rate_elt_cur.f.rate_init_charge = r;
        r = rate_elt_cur.f.rate_addl_charge;
        r = r + b;
        if (r < 0)
            r = 0;
        rate_elt_cur.f.rate_addl_charge = r;
        tariff_load_state = 1;
    }
}

void rate_table_copy_9_bytes(uint8_t idx)
{
    struct x54_t9 buf;
    far_rate_elt_fetch(buf.b, idx);
    rate_elt_cur.x54_t9 = buf;
    tariff_load_state = 1;
}

void rate_update_dispatch_by_mode(uint8_t a, uint8_t b, uint8_t mode, uint8_t flags)
{
    if (mode == 0)
        rate_tables_adjust_signed((int8_t)a, (int8_t)b);
    else if (mode == 1)
        rate_tables_upd(a, b);
    else
        rate_table_copy_9_bytes(a);
    if (flags & 1) {
        rate_last_adj_a = a;
        rate_last_adj_b = b;
        rate_last_adj_mode = mode;
    }
    if (flags & 2)
        coin_acct_reset_totals();
}

uint8_t rate_adjust_from_issuer_entry(uint8_t *p1, uint8_t *p2)
{
    uint8_t y;
    uint8_t x;

    x = 0xff;
    if (call_phase == 0x10)
        x = card_slot_idx;
    else if (call_cond_line_flg_bit3_set())
        x = card_type_idx;
    if (x != 0xff) {
        y = card_type_tbl.m54_rec[x].in.g;
        return rate_index_by_class(y, p1, p2);
    }
    return 0;
}

uint8_t rate_modes_both_table_index(uint8_t m)
{
    if ((rate_adjust_flags & 3) == 2 && (m & 3) == 2)
        return 1;
    return 0;
}

uint8_t rate_adjust_recalc_needed(m54_pr *p1, uint8_t *p2)
{
    uint8_t ret;

    ret = 0;
    if (rate_adjust_from_issuer_entry((uint8_t *)p1, p2)) {
        if (rate_last_adj_a != p1->a || rate_last_adj_b != p1->b || rate_last_adj_mode != *p2)
            ret = 1;
    } else if (rate_last_adj_a || rate_last_adj_b || rate_last_adj_mode) {
        p1->a = 0;
        p1->b = 0;
        *p2 = 0;
        ret = 1;
    }
    return ret;
}

uint8_t rate_tod_period_lookup(uint16_t src, uint8_t cls, uint8_t *out)
{
    uint8_t r;
    uint8_t buf[6];
    m54_pr *ptr1;
    uint8_t found;
    uint8_t j;
    uint16_t lo;
    uint16_t hi;
    uint16_t key;
    uint8_t *tbl;
    uint8_t *p;

    r = rtc_epoch_to_datetime(src, buf);
    j = 0;
    ptr1 = (m54_pr *)(ring_big_buf + 268) /* ring_big_buf+268 */;
    found = 0;
    while (j < 10 && !found) {
        if (ptr1->a == buf[1] && ptr1->b == buf[2])
            found = 1;
        j++;
        ptr1++;
    }
    if (found) {
        tbl = &ring_big_buf[336];
    } else {
        switch (r) {
        case 0: tbl = &ring_big_buf[320]; break;
        case 6: tbl = &ring_big_buf[304]; break;
        default: tbl = &ring_big_buf[288]; break;
        }
    }
    key = (uint16_t)buf[3] * 0x3c + buf[4];
    found = 0;
    p = tbl;
    j = 0;
    while (j < 2 && !found) {
        lo = (uint16_t)p[0] * 0x3c + p[1];
        hi = (uint16_t)p[2] * 0x3c + p[3];
        if (hi < lo && (key >= lo || key < hi))
            found = 1;
        else if (lo < hi && key >= lo && key < hi)
            found = 1;
        else
            p += 8;
        j++;
    }
    if (found) {
        switch (cls & 0x0f) {
        case 3: *out = p[4]; break;
        case 4: *out = p[5]; break;
        case 5: *out = p[6]; break;
        case 6: *out = p[7]; break;
        default: found = 0; break;
        }
    }
    return found;
}

/* call_class_nibble: a call routine between rate routines -- the ROM places it here (link order kept) */

uint8_t call_class_nibble(void)
{
    uint8_t r;
    if (ui_prompt_mode_flags & 2) {
        call_phase_update_by_event(call_mode_param_b49d, (uint8_t *)&call_class_a, 3);
        r = call_mode_param_b49d[0] & 0x0f;
    } else {
        r = call_class_a.type & 0x0f;
    }
    return r;
}

uint8_t rate_index_by_class(uint8_t cls, uint8_t *out1, uint8_t *out2)
{
    m54_s8 row;
    uint8_t k;

    if (cls == 0 || cls > 10)
        return 0;
    switch (call_class_nibble()) {
    case 3: k = 0; break;
    case 4: k = 1; break;
    case 5: k = 2; break;
    case 6: k = 3; break;
    default: return 0;
    }
    cls = cls - 1;
    row = rate_tbl_ad8b[cls];
    *(m54_s2 *)out1 = ((m54_s2 *)&row)[k];
    *out2 = (rate_class_bitfield_tbl[cls] >> ((3 - k) * 2)) & 3;
    if (*out2 == 3)
        return 0;
    return 1;
}

uint8_t rate_condition_flag_check(uint8_t flags)
{
    uint8_t r = 0;
    if ((flags & 0x20) && (call_phase == 0x10 || call_cond_line_flg_bit3_set()))
        r = 1;
    else if ((flags & 0x10) && call_phase == 3)
        r = 1;
    return r;
}

uint8_t coin_acct_update_core(void)
{
    uint8_t pair[2];
    uint8_t mode;
    uint8_t v;
    uint8_t ok;
    uint8_t ret;

    ret = 0;
    ok = rate_tod_period_lookup(0xc001, call_class_nibble(), &v);
    if (ok) {
        if (rate_condition_flag_check(v)) {
            v = v & 0x0f;
            v = v + 1;
            if (!(rate_adjust_flags & 0x10)) {
                if (rate_index_by_class(v, pair, &mode)) {
                    rate_update_dispatch_by_mode(pair[0], pair[1], mode, 0);
                    rate_adjust_flags |= 0x10;
                    rate_adjust_flags |= mode & 3;
                    if (ui_prompt_mode_flags & 2) {
                        if ((rate_adjust_flags & 3) == 2) {
                            ui_prompt_mode_flags &= ~2;
                            tariff_blk2.m54_s9_v = rate_elt_cur.m54_s9_v;
                        } else {
                            tariff_blk2.m54_s19_v = tariff_blk1.m54_s19_v;
                        }
                    } else {
                        tariff_blk2.m54_s9_v = rate_elt_cur.m54_s9_v;
                    }
                    ret = 1;
                }
            }
        }
    }
    return ret;
}
