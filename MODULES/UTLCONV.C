/* UTLCONV.C -- Config flush-if-stale, fixed-width ultoa, strtoul translate, nibble-code converters.
 * 10 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void call_answer_open_by_mode(void);
extern void call_route_auto_entry_load(uint8_t code);
extern void call_auto_dial_digits_load(void);

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

/* ---- functions this module calls ---- */

extern void context_push(uint16_t a, uint16_t b, uint16_t c);
extern uint32_t strtoul(uint8_t *s, uint16_t b, uint16_t c);

/* ---- functions defined in this module ---- */
void config_blk_flush_if_stale(void);
void call_state_0d_handler(void);
void call_state_0d_enter(void);
uint8_t call_0d_enable_check(void);
void call_0d_periph_code(uint8_t code);
void call_0d_teardown(void);
int str_ultoa_fixed_width(uint8_t *buf, uint32_t v, int pos, uint8_t radix);
uint32_t str_translate_strtoul(uint8_t *s, uint8_t n);
void nibble_codes_to_digit_codes(uint8_t *d, uint8_t *s, uint8_t n);
uint8_t nibble_codes_to_chars(uint8_t *dst, const uint8_t *src);

#include "CPUZ180.H"
#include "CALCDRPF.H"
#include "CALEV44.H"
#include "CFGPOLL.H"
#include "CFGW2DC.H"
#include "DIAALT.H"
#include "KIPC.H"
#include "LINCTL.H"
#include "PERTXQ.H"
#include "RNGREC.H"
#include "STACLOSE.H"
#include "TMRSLOT.H"
#include "UIDISP.H"
#include "UISTATE.H"
#include "UTLCONV.H"

#include <STRING.H>

void config_blk_flush_if_stale(void)
{
    uint32_t t;
    struct r57_rec *p;
    stats_close_time_fixed_args((uint8_t *)&t, 1);
    if (!rec_b2d2_hdr.w) {
        timer_cancel(TASK_UPTIME, 0x20, 0xc000);
        if (route_entry_pool.f.config_blk_stale_flag) {
            config_blk_b2dc_init_cksum();
            timer_slot_start(TASK_UPTIME, 0x20, 0x10, (uint8_t *)&t, 0, 0);
        }
    } else if (!route_entry_pool.f.config_blk_stale_flag) {
        ring_post_pending_class25(1);
        timer_cancel(TASK_UPTIME, 0x20, 0xc000);
    } else {
        p = timer_cancel_by_key(TASK_UPTIME, 0x20, 0xc000);
        if (!(p && p->x == t)) {
            if (!p || p->x > dl_schedule_timer_arg.sl)
                timer_slot_start(TASK_UPTIME, 0x20, 0x10, (uint8_t *)&t, 0, 0);
            else
                config_blk_b2dc_wr_flagged(1);
        }
    }
}

/* call_0d_param_tbl @ 54:78e1-78f1: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t call_0d_param_tbl[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void call_state_0d_handler(void)
{
    uint8_t n;
    uint8_t codes[5];

    switch (call_0d_substate) {
    case 1:
        if (event_grp23.w & 0x100) {
            task_set_flags_cur(1, call_0d_tmr1_ticks);
        } else if (event_grp0.b.ctl_events & 1) {
            memcpy(codes, call_0d_number_bcd, 4);
            codes[4] = 0xee;
            n = nibble_codes_to_chars(call_msg_digit_buf.digits, codes);
            if (call_0d_text_suffix) {
                call_msg_digit_buf.digits[n] = call_0d_text_suffix;
                call_msg_digit_buf.digits[n + 1] = 0;
            }
            call_digits_display_loop(call_msg_digit_buf.digits);
            call_0d_substate = 2;
        } else if (event_grp0.b.ctl_events & 2) {
            call_phase_epilogue();
            ui_event_handler(4, 0);
        }
        break;
    case 2:
        if (event_grp0.b.ctl_events & 4)
            task_set_flags_cur(1, call_0d_tmr1_ticks);
        if (event_grp0.b.ctl_events & 1) {
            memcpy(call_msg_digit_buf.digits, dial_class_entry_copy, 0x19);
            call_auto_dial_digits_load();
            n = strlen(call_msg_digit_buf.digits);
            if (call_0d_text_suffix) {
                call_msg_digit_buf.digits[n] = call_0d_text_suffix;
                call_msg_digit_buf.digits[n + 1] = 0;
            }
            call_digits_display_loop(call_msg_digit_buf.digits);
            call_0d_substate = 3;
        }
        break;
    case 3:
        if (event_grp0.b.ctl_events & 4) {
            periph_txq_put_char(0x2b);
            periph_txq_put_char(0x28);
            ram_u8_cab4 = 2;
            ram_u8_cab3 = 0;
            ram_u8_cab2 = 0;
            ram_u8_cab5 = call_0d_param_tbl[call_0d_param_cfg & 0x0f];
            call_0d_substate = 4;
            ram_u8_cab6 = 1;
            ui_state_set(0x0b);
        }
        break;
    case 4:
        if (event_grp23.w & 0x100) {
            outp(0x40, port40_out_shadow &= 0xfc);
            call_answer_open_by_mode();
            periph_txq_put_char(0x2b);
            periph_txq_put_char(0x26);
            periph_txq_put_char(0x2d);
        }
        break;
    }
}

void call_state_0d_enter(void)
{
    context_push(TASK_UI_CALL_SCREEN, 0x400, 0);
    call_tone(4);
    p40_set_bit0_clear_bit2();
    periph_txq_put_char(0x27);
    call_state = 0x0d;
    ram_u8_cab4 = 2;
    ram_u8_cab3 = 0;
    ram_u8_cab2 = 0;
    ram_u8_cab5 = call_0d_param_tbl[call_0d_param_cfg >> 4];
    call_0d_substate = 1;
    ram_u8_cab6 = 1;
    if (call_0d_tmr2_secs)
        task_set_flags_cur(2, (uint16_t)call_0d_tmr2_secs * 100);
}

uint8_t call_0d_enable_check(void)
{
    uint8_t r = 0;

    if ((call_flags_a & 9) || (dial_class_enable_flag && !(dial_class_flags_942c & 0x20)) || (call_route_hdr.call_state_9445 & 0x0f) == 8)
        return 0;
    if (call_phase == 3 || call_phase == 0x10) {
        if ((call_route_hdr.call_state_9445 & 0x0f) == 6)
            r = call_0d_enable_cfg;
        else if (tariff_mode == 9)
            r = call_0d_enable_cfg;
    }
    return r;
}

void call_0d_periph_code(uint8_t code)
{
    periph_txq_put_char(0x29);
    call_route_auto_entry_load(code);
}

void call_0d_teardown(void)
{
    ram_u8_cab6 = 0;
    ram_u8_cab4 = 0;
    p40_clear_bit0_clear_bit2();
}

int str_ultoa_fixed_width(uint8_t *buf, uint32_t v, int pos, uint8_t radix)
{
    uint32_t div, q;
    int count;
    count = 0;
    div = 1;
    do {
        count++;
        q = v % (div * radix);
        buf[--pos] = digit_tab_00e6[(uint8_t)(q / div)];
        v -= q;
        div *= radix;
    } while (v);
    if (radix == 16) {
        buf[--pos] = 'x';
        buf[pos] = '0';
        count += 2;
    }
    return count;
}

uint32_t str_translate_strtoul(uint8_t *s, uint8_t n)
{
    uint8_t buf[32];
    uint8_t i;
    i = 0;
    while (i < n) {
        if (!*s)
            break;
        buf[i] = vfd_glyph_tab[*s++];
        i++;
    }
    buf[i] = 0;
    return strtoul(buf, 0, 10);
}

void nibble_codes_to_digit_codes(uint8_t *d, uint8_t *s, uint8_t n)
{
    while (n-- > 0) {
        if (((*s >> 4) & 0xf) == 0xe) {
            *d = 0;
            break;
        }
        if (*s & 0xf0)
            *d++ = (*s >> 4) & 0xf;
        else
            *d++ = 10;
        if ((*s & 0xf) == 0xe) {
            *d = 0;
            break;
        }
        if (*s & 0xf)
            *d++ = *s & 0xf;
        else
            *d++ = 10;
        s++;
    }
}

uint8_t nibble_codes_to_chars(uint8_t *dst, const uint8_t *src)
{
    uint8_t hi, lo;
    uint8_t n = 0;
    for (;;) {
        hi = (uint16_t)*src >> 4;
        lo = *src & 0xf;
        if (hi <= 9) {
            *dst++ = nibble_key_code_tbl[hi];
            n++;
            if (lo <= 9) {
                *dst++ = nibble_key_code_tbl[lo];
                n++;
                src++;
                continue;
            }
        }
        break;
    }
    *dst = 0;
    return n;
}

/* ---- CONST-pool tables owned by this module (resident CONST segment; pool order = link order of the owners) */
#pragma SEG(DATA,CONST)
#pragma SEG(CONST,CONST)
/* ==================================================================================================================
 * @section TAIL 54  2ecf-2ed8  tail table(s) of the module holding nibble_codes_to_chars (window 54); 2.11 owner UTLCONV
 * ================================================================================================================== */
/* 2ecf-2ed8 (10 B) digit nibble -> key code (0 -> 0x0a, 1..9 -> 1..9) (54 nibble_codes_to_chars); 2.11 3212 */
const uint8_t nibble_key_code_tbl[10] = {
    0x0a, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09    /* 2ecf .......... */
};
#pragma SEG(DATA,DATA)
