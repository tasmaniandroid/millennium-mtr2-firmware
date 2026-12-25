/* SWPTRK2.C -- Track-2 parse, expiry YYMM, digit pack, Luhn check, swipe session begin/run.
 * Window 30, logical 68D2-78E7; 9 C function(s), 1 assembly routine(s).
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
#include "HW.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "EEPROM.H"
#include "GLOBALS.H"
#include "CALL.H"


#include "CPUZ180.H"
#include "CALMSG.H"
#include "CALPOST.H"
#include "DLAHAND.H"
#include "KIPC.H"
#include "SWPTRK2.H"

#undef Y

#undef M


#define M8(a) (*(uint8_t *)(a))





/* ---- functions this module calls ---- */
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void * memset();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void periph_txq_put_char(uint8_t ch);

/* ---- functions defined in this module ---- */
uint16_t luhn_check(uint8_t mode);
void pack_nibbles_to_bytes(uint8_t n, uint8_t *src, uint8_t *dst);
uint16_t track2_parse_expiry_yymm(uint8_t *p);
void track2_pack_digits(uint8_t *p, uint8_t idx, uint8_t mode);
void swipe_session_run(void);
void swipe_bufs_init(void);
void swipe_session_state_reset(void);
void call_hold_request_by_state(void);
void call_dial_followup_by_state(void);

uint16_t luhn_check(uint8_t mode)
{
    uint8_t par;
    uint8_t chk;
    uint8_t sum;
    uint8_t dbl;
    uint8_t i;
    uint8_t *p;
    uint16_t ret;
    ret = 0;
    sum = 0;
    if (mode == 1 || mode == 8)
        par = 1;
    else
        par = 0;
    p = swipe_char_buf + swipe_rx_fs_idx - 1 - 1;
    chk = *p--;
    chk &= 0x0f;
    for (i = 1; i <= (uint8_t)(swipe_rx_fs_idx - 3); i++) {
        if (((i & 1) ^ par) == 1) {
            dbl = (*p-- & 0x0f) * 2;
            if (dbl >= 10)
                sum += dbl % 10 + 1;
            else
                sum += dbl;
        } else
            sum += *p-- & 0x0f;
    }
    sum = 10 - sum % 10;
    if (sum == 10)
        sum = 0;
    if (sum != chk)
        ret = 1;
    else
        ret = 0;
    return ret;
}

void pack_nibbles_to_bytes(uint8_t n, uint8_t *src, uint8_t *dst)
{
    uint8_t half;
    uint8_t t;
    uint8_t i;
    half = n >> 1;
    for (i = 1; i <= half; i++) {
        t = *src++ & 0x0f;
        t <<= 4;
        t |= *src++ & 0x0f;
        *dst++ = t;
    }
    if (n & 1) {
        t = *src++ & 0x0f;
        t <<= 4;
        *dst &= 0x0f;
        *dst |= t;
    }
}

uint16_t track2_parse_expiry_yymm(uint8_t *p)
{
    uint8_t d;
    uint8_t t;
    uint16_t ym;
#define Y (((uint8_t *)&ym)[1])
#define M (((uint8_t *)&ym)[0])
    d = *p++ & 0x0f;
    if (d > 9)
        swipe_rx_err_bits |= 0x20;
    t = d * 10;
    d = *p++ & 0x0f;
    if (d > 9)
        swipe_rx_err_bits |= 0x20;
    t += d;
    Y = t;
    d = *p++ & 0x0f;
    if (d > 1)
        swipe_rx_err_bits |= 0x20;
    t = d * 10;
    d = *p++ & 0x0f;
    if (d > 9)
        swipe_rx_err_bits |= 0x20;
    t += d;
    M = t;
    if (Y <= 50)
        Y += 100;
    if (Y > 150)
        swipe_rx_err_bits |= 0x20;
    if (M > 12)
        swipe_rx_err_bits |= 0x20;
    return ym;
}

void track2_pack_digits(uint8_t *p, uint8_t idx, uint8_t mode)
{
    uint16_t T;
    uint16_t W;
    uint8_t found;
    uint8_t j;
#define TH (((uint8_t *)&T)[1])
#define TL (((uint8_t *)&T)[0])
#define WH (((uint8_t *)&W)[1])
#define WL (((uint8_t *)&W)[0])
    WH = card_type_tbl.card36[idx].ent[0].a;
    WL = card_type_tbl.card36[idx].ent[0].b;
    if (W) {
        if ((*p & 0x0f) != 0x0d) {
            if (*p) {
                TH = *p++ & 0x0f;
                TH = TH << 4;
                TH = *p++ & 0x0f | TH;
                TL = *p++ & 0x0f;
                TL = TL << 4;
                TL = TL | 0x0e;
                track2_pack_lo_nibble = TL;
                track2_pack_hi_nibble[0] = TH;
                swipe_track2_pack_word = T;
                found = 0;
                j = 0;
                while (found != 1) {
                    WH = card_type_tbl.card36[idx].ent[j].a;
                    WL = card_type_tbl.card36[idx].ent[j].b;
                    if (mode) {
                        if (W == T)
                            found = 1;
                        else if (!W || j >= 5) {
                            found = 1;
                            swipe_rx_validate_flags |= 0x10;
                            swipe_rx_err_bits = 0;
                        }
                    } else {
                        if (W == T) {
                            found = 1;
                            swipe_rx_validate_flags |= 0x10;
                            swipe_rx_err_bits = 0;
                        } else if (!W || j >= 5)
                            found = 1;
                    }
                    j++;
                }
            } else
                swipe_rx_err_bits |= 0x20;
        }
    } else {
        track2_pack_hi_nibble[0] = 0xee;
        track2_pack_lo_nibble = 0xee;
    }
#undef TH
#undef TL
#undef WH
#undef WL
}

void swipe_session_run(void)
{
    uint8_t *src;
    uint8_t *dst;
    uint8_t n;
    uint8_t i;
    dial_pack_flag_953f = 0;
    swipe_bufs_init();
    if (dial_pack_flags_9586 & 0x01) {
        dial_pack_flag_953f = 1;
        src = swipe_char_buf;
        dst = card_swipe_field_buf;
        n = swipe_rx_es_idx + 1;
        pack_nibbles_to_bytes(n, src, dst);
    }
    if (line_sub == 9) {
        if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) {
            call_flags_9540 |= 0x04;
            task_signal(9, 0x2000);
        }
    }
    if (!(dial_pack_flags_9586 & 0x08)) {
        if (!(rec33_table.t[coin_class_idx].flags & 1)) {
            if (call_coin_route_pending)
                task_signal(9, 0x2000);
        }
    }
    src = swipe_char_buf;
    src++;
    dst = card_digits;
    n = swipe_rx_fs_idx - 2;
    pack_nibbles_to_bytes(n, src, dst);
    if (dial_pack_flag_953f == 0) {
        memcpy(cdr_card_const_rec, track2_pack_hi_nibble, 2);
        cdr_card_bin_rec.raw[0] = card_bin_9590.b.swipe_session_rec_byte_b;
        cdr_card_bin_rec.f.cdr_card_bin_lo = card_bin_9590.b.lo;
        cdr_card_bin_rec.f.cdr_swipe_byte_rec[0] = swipe_expiry_word.b.swipe_session_rec_byte_a;
        cdr_card_bin_rec.f.cdr_swipe_x958e_lo = swipe_expiry_word.b.lo;
        cdr_accum_state_flags = 0;
        if (card_trailing_digits_4[0])
            pack_nibbles_to_bytes(4, &card_trailing_digits_4[0], (cdr_card_digits2_rec.raw + 0));
        else {
            cdr_card_digits2_rec.raw[0] = 0xee;
            cdr_card_digits2_rec.f.cdr_swipe_flag_empty = 0xee;
        }
    } else {
        cdr_accum_state_flags = 1;
        pack_nibbles_to_bytes(2, swipe_char_buf, cdr_card_digits_rec);
    }
    if (card_trailing_digits_4[0])
        pack_nibbles_to_bytes(4, &card_trailing_digits_4[0], (cdr_pin_digits_rec.raw + 0));
    else {
        cdr_pin_digits_rec.raw[0] = 0xee;
        cdr_pin_digits_rec.f.cdr_swipe_flag2_empty = 0xee;
    }
    if (!(dial_pack_flags_9586 & 0x08)) {
        src = swipe_char_buf;
        src++;
        dst = call_card_digits_out;
        n = swipe_rx_fs_idx - 2;
        if (line_sub == 1 || line_sub == 8) {
            n -= 5;
            src += 4;
        }
        if (line_sub == 5 || line_sub == 9) {
            n -= 7;
            src += 6;
        }
        for (i = 0; i < n; i++) {
            call_card_digits_out[i] = *src++ & 0x0f;
            if (call_card_digits_out[i] == 0)
                call_card_digits_out[i] = 10;
        }
    }
}

/* swipe_begin (30:6fd3) -- hand assembly, ASM\SWPTRK2.ASI */
#asm
	.cseg
	.include	"ASM\SWPTRK2.ASI"
#endasm

void swipe_bufs_init(void)
{
    uint8_t i;
    for (i = 0; i < 0x14; i++)
        M8(0x955a + i) = 0xee;
    for (i = 0; i < 0x0a; i++)
        M8(0x9578 + i) = 0xee;
    for (i = 0; i < 0x18; i++)
        M8(0x9542 + i) = 0;
    cdr_pin_digits_rec.raw[0] = 0xee;
    cdr_pin_digits_rec.f.cdr_swipe_flag2_empty = 0xee;
}

void swipe_session_state_reset(void)
{
    memset(call_alt_digit_src, 0, 5);
    memset(pin_buf, 0, 4);
    memset(swipe_sample_buf, 0, 0xff);
    line_sub = 0;
    call_state_m_9431_clear = 0;
    call_msg_digit_buf.call_hook_return_flag = 0;
    call_hold_pending_flag = 0;
    dial_pack_flags_9586 = 0;
    call_flags_9540 = 0;
    if (!(ui_cardslot_flags.b.lo & 0x08))
        swipe_rx_enable_alt = 0;
    call_coin_route_pending = 0;
    call_mode_sel_src = 0xff;
    memset(call_card_digits_out, 0, 0x18);
    card_slot_aux_byte = 0;
    dial_class_enable_flag = 0;
}

void call_hold_request_by_state(void)
{
    if ((dial_pack_flags_9586 & 0x20) && call_msg_digit_buf.call_hook_return_flag == 0) {
        switch (call_state) {
        case 0: case 1: case 2: case 3:
            call_state_next_code = call_state;
            call_hold_pending_flag = 1;
            break;
        case 4: case 5: case 6:
            if (!(call_dial_flags_aab9 & 0x40) || !(dial_pack_flags_9586 & 0x08)) {
                dla_handoff_try_idle_check(1);
                task_clear_flags(0x1c, 1);
            }
            call_state_next_code = call_state;
            call_hold_pending_flag = 1;
            break;
        case 7: case 8: case 9: case 10: case 11: case 12: case 22:
            if (!(call_flags_a & 1)) {
                call_state_post_disp();
                call_state_next_code = call_state;
                ui_screen_id = 4;
                call_hold_pending_flag = 1;
            } else {
                swipe_rx_err_bits |= 0x20;
            }
            break;
        default:
            call_hold_pending_flag = 0;
            break;
        }
    }
}

void call_dial_followup_by_state(void)
{
    if (!(call_flags_9540 & 2)) {
        if ((!(dial_pack_flags_9586 & 0x08) && (call_mode_flags_9464 & 0x20)) || call_coin_route_pending) {
            if ((call_class_a.type & 0x0f) != 7) {
                switch (call_state) {
                case 0: case 1: case 2: case 3: case 4: case 5: case 6:
                    break;
                case 7:
                    if (!call_hold_pending_flag)
                        swipe_rx_err_bits |= 0x20;
                    break;
                case 8: case 9: case 10: case 11: case 12: case 22:
                    if (!(call_flags_a & 1)) {
                        if (((call_flags_a & 4) && dial_valid_flag_9476 != 3) || !(call_flags_a & 4)) {
                            call_msg_display_state = 0;
                            call_msg_entry_idx = 0;
                            periph_txq_put_char(0x2d);
                            call_msg_display_fsm();
                        } else {
                            if (!call_hold_pending_flag)
                                swipe_rx_err_bits |= 0x20;
                        }
                    } else {
                        if (!call_hold_pending_flag)
                            swipe_rx_err_bits |= 0x20;
                    }
                    break;
                default:
                    break;
                }
            }
        }
    }
}
