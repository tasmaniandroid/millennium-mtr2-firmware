/* DIANUM.C -- Pending-call check, dial number validate/length/pack and display line writes.
 * Window 15, logical 5E88-650B; 11 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void  call_alt_dial();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint8_t  call_dial_reset_decode();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void call_dial_reset_decode_alt2();
extern uint16_t call_class_table_lookup();
extern uint8_t call_cond_line_flg_bit3_clr();
extern uint8_t call_rate_not2_or_flag_chk();
extern void call_phase_set1_clear_tasks();
extern void swipe_bufs_init();
extern void swipe_reset_restart_dma();
extern void swipe_rx_set_enable();
extern void lrec_clear();
extern void entry_fetch();
extern void aux_dev_number_snapshot();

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
#include "DT6.H"
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "NCC.H"
#include "UI.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "PERIPH.H"
#include "AUXDEV.H"
#include "CALCLTBL.H"
#include "CALDIAL.H"
#include "CALPHSET.H"
#include "FARFETCH.H"
#include "LRCSTATE.H"
#include "SWPCTL.H"
#include "SWPSTATE.H"
#include "SWPTRK2.H"
#include "UIDISP.H"
#include "VFDDRV.H"
/* prototypes from CALEVENT.H, DIAALT.H, DIANUM.H, KIPC.H, UISLOT.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */





#define B93CD (call_msg_digit_buf.dial_digit_count)




/* ---- functions this module calls ---- */

extern void *_memcpy();
extern void dial_class_resolve_flags_alt(uint8_t);
extern void periph_txq_put_char_alt2();
extern void periph_txq_put_char_alt(uint16_t a);
extern int  strlen();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void task_clear_flags();
extern void task_set_flags_alt2();
extern void task_set_flags_alt(uint16_t t, uint16_t i, uint16_t v);
extern void ui_slot_ctl(uint16_t a, uint16_t b, uint16_t c);

/* ---- functions defined in this module ---- */
uint8_t call_pending_check_mode8(void);
void call_pending_post(void);
void dial_number_validate(uint16_t arg);
uint8_t dial_number_length_check(uint8_t max, uint8_t min, uint16_t flg, uint8_t *p);
void display_write_fill_line(uint8_t fill, uint8_t n, uint8_t row);
void display_write_line_20_chars(uint8_t row, uint8_t *s);
void dial_number_pack_bcd(void);
void digit_pairs_pack_nibbles(uint8_t len, uint8_t *src, uint8_t *dst);
uint8_t dial_class_select(void);
void dial_class_resolve_flags(uint8_t t);
uint8_t dial_class_entry_lookup_by_type(uint8_t t);

uint8_t call_pending_check_mode8(void)
{
    uint8_t r;

    r = 0;
    if ((dial_option_flags_aab6 & 4) && !(call_flags_a & 8) && !call_cond_line_flg_bit3_clr()) {
        switch (call_route_hdr.call_state_9445 & 0x0f) {
        case 8:
            if (call_rate_not2_or_flag_chk())
                r = 2;
            break;
        }
    }
    return r;
}

void call_pending_post(void)
{
    call_msg_digit_buf.dial_digit_count[0] = 0;
    call_state = 5;
    call_flags_a |= 0x80;
    if (ui_dial_flag0_test())
        aux_dev_number_snapshot();
    if (!(ui_dial_flags & 0x2000)) {
        ui_state_set(0x13);
        ui_slot_ctl(0x0c, 1, 0xa1);
        periph_txq_put_char_alt(0x2e);
        task_set_flags_alt(9, 3, dial_length_limit_a598);
    } else {
        dial_number_validate(call_card_digits_out);
    }
}

void dial_number_validate(uint16_t arg)
{
    uint8_t r;
    r = dial_number_length_check(dial_number_len_param_a, dial_number_len_param_b, dial_length_limit_a598, arg);
    if (call_msg_digit_buf.dial_digit_count[0] == 10)
        r = 0;
    if (r == 0) {
        call_flags_a &= 0x7f;
        periph_txq_put_char_alt2(0x2d);
        if (dial_option_flags_aab6 & 0x10) {
            dial_class_resolve_flags_alt(2);
        } else {
            call_dial_reset_decode_alt2();
            dial_valid_flag_9476 = 1;
        }
    } else if (r != 0xff) {
        dial_number_pack_bcd();
    }
}

uint8_t dial_number_length_check(uint8_t max, uint8_t min, uint16_t flg, uint8_t *p)
{
    uint8_t n, flag = 0;
    n = strlen(B93CD);
    if ((event_grp23.w & 1) || (ui_dial_flags & 0x2000)) {
        if ((ui_dial_flags & 0x2000) == 0) {
            if (n >= max && *p == 0x0c) {
                flag = 1;
            } else {
                B93CD[n++] = *p;
                B93CD[n] = 0;
            }
        } else {
            if (n >= max)
                flag = 1;
            B93CD[n] = 0;
        }
        task_clear_flags(9, 3);
        if (n < min && flag == 0)
            n = 0xff;
    } else {
        if (event_grp0.b.ctl_events & 4) {
            if (n > 0) {
                if (n < max)
                    n = 0xff;
            }
        } else {
            n = 0xff;
        }
    }
    if (n == 0xff)
        task_set_flags_alt2(9, 3, flg);
    return n;
}

void display_write_fill_line(uint8_t fill, uint8_t n, uint8_t row)
{
    uint8_t buf[20];
    uint8_t i;
    for (i = 0; i < 0x14; i++)
        buf[i] = 0x20;
    if (n > 0x14)
        n = 0x14;
    for (i = 0; i < n; i++)
        buf[i] = fill;
    display_write_line_20_chars(row, buf);
}

void display_write_line_20_chars(uint8_t row, uint8_t *s)
{
    vfd_ctrl_cmd(0x11, 0);
    if (row == 0)
        vfd_set_cursor(0);
    else
        vfd_set_cursor(0x14);
    for (row = 0; row < 0x14; row++)
        vfd_put_char(*s++);
}

void dial_number_pack_bcd(void)
{
    uint8_t i;
    periph_txq_put_char_alt2(0x2d);
    swipe_bufs_init();
    swipe_rx_set_enable();
    swipe_reset_restart_dma();
    for (i = 0; i < strlen(B93CD); i++)
        (call_card_digits_out)[i] = B93CD[i] & 0x0f;
    digit_pairs_pack_nibbles(strlen(B93CD), B93CD, card_digits);
    dial_pack_state_9582 = 2;
    dial_pack_flag_953f = 0;
    ui_call_screen_state = 0;
    dial_pack_flags_9586 = 1;
    if (dial_option_flags_aab6 & 8)
        dial_pack_flags_9586 |= 4;
    if (dial_pack_flags_aab5 & 0x80)
        dial_pack_flags_9586 |= 0x10;
    if (dial_option_flags_aab6 & 2)
        dial_pack_flags_9586 |= 0x80;
    call_flags_9540 |= 2;
    call_phase_set1_clear_tasks();
    task_signal(9, 0x4000);
    swipe_disable();
    lrec_clear();
}

/* digit_pairs_pack_nibbles: a digit routine between dial routines -- the ROM places it here (link order kept) */

void digit_pairs_pack_nibbles(uint8_t len, uint8_t *src, uint8_t *dst)
{
    uint8_t half, i, hi, lo, t;
    half = len >> 1;
    for (i = 1; i <= half; i++) {
        hi = *src++ & 0x0f;
        if (hi == 10)
            hi = 0;
        lo = *src++ & 0x0f;
        if (lo == 10)
            lo = 0;
        *dst++ = (hi << 4) | lo;
    }
    if (len & 1) {
        t = *src++ & 0x0f;
        if (t == 10)
            t = 0;
        t = t << 4;
        *dst &= 0x0f;
        *dst |= t;
    }
}

uint8_t dial_class_select(void)
{
    uint8_t r = 0;
    if (dial_option_flags_aab6 & 0x10) {
        if (!(call_flags_a & 9)) {
            if (!dial_class_enable_flag || (dial_class_flags_942c & 0x20)) {
                switch (call_route_hdr.call_state_9445 & 0x0f) {
                case 7:
                    if ((call_mode_flags_9464 & 0x20) && !dial_class_enable_flag)
                        r = 1;
                    break;
                case 8:
                    if (call_mode_flags_9464 & 2) {
                        if (dial_class_entry_type4)
                            r = 4;
                    } else if (dial_class_variant == 2) {
                        if (dial_class_entry_type3)
                            r = 3;
                    } else {
                        r = 2;
                    }
                    break;
                }
            }
        }
    }
    return r;
}

void dial_class_resolve_flags(uint8_t t)
{
    uint8_t r;
    uint8_t buf[17];

    if (call_dial_reset_decode()) {
        r = dial_class_entry_lookup_by_type(t);
        if (t == 2 || t == 3 || t == 4) {
            call_flags_a |= 4;
            dial_class_resolved_flag = 1;
            dial_valid_flag_9476 = 1;
            call_alt_dial(0);
        }
        entry_fetch(buf, r);
        if (buf[0] & 4)
            periph_txq_put_char_alt2(0x2e);
    }
}

uint8_t dial_class_entry_lookup_by_type(uint8_t t)
{
    uint8_t *p;
    uint8_t i, v, r;
    uint8_t buf[17];

    if (t == 4) r = dial_class_entry_type4;
    else if (t == 3) r = dial_class_entry_type3;
    else if (t == 2) r = dial_class_entry_type2;
    else r = dial_class_entry_default;
    r--;
    _memcpy(dial_class_entry_copy, dial_class_entry_buf, 0x34);
    entry_fetch(buf, r);
    if (buf[2] != 0xff) call_mode_sel_code = buf[2];
    else call_mode_sel_code = 0;
    call_class_table_lookup(call_mode_sel_code);
    p = buf + 4;
    i = 0;
    while (i < 16) {
        v = (i & 1) ? (*p++ & 0x0f) : (*p >> 4);
        dial_class_entry_buf[i] = v;
        if (v == 0) break;
        i++;
    }
    return r;
}
