/* DIAVALID.C -- Dial-string char validate, nibble decode/copy, node init/clear.
 * Window 51, logical 64FD-79AB; 14 C function(s), 2 assembly routine(s).
 */
#include "TYPES.H"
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
#include "UI.H"
#include "CALL.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "PERIPH.H"
#include "CALACT.H"
#include "CALSLOT.H"
#include "DIAPARSE.H"
#include "DIGPACK.H"
#include "EVTMORE.H"
#include "KIPC.H"
#include "MSGQ.H"
#include "PERTXQ.H"
#include "RATMSG.H"
#include "VFDDRV.H"
/* prototypes from DIAVALID.H, FARFETCH.H, UIDISP.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern uint8_t dialstr_check_and_flag(uint16_t fl, const uint8_t *str);
extern uint8_t dialstr_input_event_decode(uint16_t fl, const uint8_t *str);
extern uint8_t dialstr_input_event_encode(uint16_t fl, const uint8_t *str);
extern uint8_t dialstr_stack_top_check(uint16_t flags, uint16_t arg);



struct sm_rec {                     /* *sm_cba5 */
    uint8_t  reply_task;    /* +0 */
    uint16_t reply_mask;    /* +1 */
    uint8_t  unk_03[3];
    uint8_t  mode;          /* +6 */
    uint8_t  unk_07;
    uint8_t  asci_cfg;      /* +8 */
    struct sm_cfg *prof;    /* +9 */
    uint16_t pause_ticks;   /* +0xb */
    uint8_t  seq_0d[3];     /* +0d  [1],[2] -> 926a/926b */
    uint8_t  tx_10[3];      /* +10  [1],[2] -> 9262/9263 */
};










/* ---- functions this module calls ---- */
extern void dial_class_match_route(const uint8_t *digits, match_result_t *res);
extern void display_text_line_ab08_tbl(uint8_t half);
extern void entry_fetch();
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void *memset_alt(void *dst, uint8_t val, uint16_t len);
extern int  strlen();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
void dialstr_validate_chars(uint16_t fl, const uint8_t *str);
uint8_t dialstr_copy_digits_nibbles(const uint8_t *packed, const uint8_t *ref, uint8_t n, uint8_t *out_len);
uint8_t nibble_find(uint8_t *ptr, uint8_t count, uint8_t limit);
uint8_t dialstr_node_bit6_clear(const uint8_t *rec);
void dialstr_node_init(match_result_t *r, uint8_t pass);
uint8_t dialstr_nibble_decode_pair(const uint8_t *p, uint8_t *out);
uint8_t dialstr_pattern_tbl_scan(const uint8_t *keys);
uint8_t dialstr_check_and_flag(uint16_t fl, const uint8_t *str);
uint8_t dialstr_reparse_matched_entry(void);
uint8_t dialstr_input_event_encode(uint16_t fl, const uint8_t *str);
uint8_t dialstr_ctx_reset(void);
uint8_t dialstr_parse_from_buf(void);
uint8_t dialstr_input_event_decode(uint16_t fl, const uint8_t *str);
uint8_t dialstr_stack_top_check(uint16_t flags, uint16_t arg);
void dialstr_build_terminated(const uint8_t *s, match_result_t *res, uint8_t *flags_out);

void dialstr_validate_chars(uint16_t fl, const uint8_t *str)
{
    uint8_t n, saved, i;

    if (fl & 0x150) {
        if (fl & 0x100) n = 1; else n = strlen(str);
        for (i = 0; i < n; str++, i++) {
            if (dial_parse_result != 1) {
                if (*str == dial_send_key_code &&
                    (((dial_match_flags & 4) && (call_dial_match_flags & 2)) ||
                     ((dial_match_flags & 2) && (call_dial_match_flags & 1)))) {
                    dial_match_flags |= 0x10;
                    *(uint8_t *)str = 0;
                    dial_parse_result = 3;
                    return;
                }
                dial_match_flags &= 0xFB;
                *dial_digit_cursor = *str;
                saved = dial_digit_cursor[1];
                dial_digit_cursor[1] = 0;
                dial_parse_result = dialstr_parse_prefix(dial_digit_cursor);
                *++dial_digit_cursor = saved;
                call_digits_fed_count++;
                if (dial_parse_result == 1) dialstr_parse_done_flag = 1;
            } else {
                *dial_digit_cursor++ = *str;
                call_digits_fed_count++;
            }
        }
    }
}

uint8_t dialstr_copy_digits_nibbles(const uint8_t *packed, const uint8_t *ref, uint8_t n, uint8_t *out_len)
{
    uint8_t i, nib, flag;      /* flag: 1 until a 0xF wildcard nibble is seen (ROM returns flag ? 6 : 1) */

    flag = 1;
    i = 0;
    while (i < n) {
        nib = (i & 1) ? (*packed++ & 0x0F) : (*packed >> 4);
        if (nib == 0x0F) flag = 0;
        if (nib == 0) {
            *out_len = i;
            if (*ref == 0) return flag ? 6 : 1;
            return 3;
        }
        if (*ref == 0) { *out_len = i; return 2; }
        if (nib != *ref++ && nib != 0x0F) return 0;
        i++;
    }
    *out_len = i;
    if (*ref == 0) return flag ? 6 : 1;
    return 3;
}

/* nibble_find: a nibble routine between dialstr routines -- the ROM places it here (link order kept) */

uint8_t nibble_find(uint8_t *ptr, uint8_t count, uint8_t limit)
{
    uint8_t i;
    uint8_t nibble;
    uint8_t result = 0xff;
    ptr += count >> 1;
    i = count;
    while (i < limit) {
        if (i & 1) {
            nibble = *ptr & 0xf;
            ptr++;
        } else {
            nibble = (uint8_t)((uint16_t)*ptr >> 4);
        }
        if (nibble == 0x0b) {
            result = i;
            break;
        }
        i++;
    }
    return result;
}

uint8_t dialstr_node_bit6_clear(const uint8_t *rec) { return (*(1 + (rec + 0x0C)) & 0x40) ? 0 : 1; }

void dialstr_node_init(match_result_t *r, uint8_t pass)
{
    r->status = 0; r->flags = 0; r->type = 0x2F; r->b3 = 0;
    r->mode = pass;
}

/* dial_class_match_route (51:67e9): _dial_class_match_route -- bank 51 logical 67e9-6a66 (638 B) -- hand assembly, ASM\DIAVALID.ASI */
#asm
	.cseg
	.include	"ASM\DIAVALID.ASI"
#endasm

uint8_t dialstr_nibble_decode_pair(const uint8_t *p, uint8_t *out)
{
    uint8_t n3, n2, n1, n0;
    n1 = *p++;
    n3 = *p;
    n0 = n1 >> 4; n1 &= 0x0F;
    n2 = n3 >> 4; n3 &= 0x0F;
    if (n3 == 0x0B) { *out = 4; return 1; }
    if (n2 == 0x0B) { *out = 3; return 1; }
    if (n1 == 0x0B) { *out = 2; return 1; }
    return 0;
}

uint8_t dialstr_pattern_tbl_scan(const uint8_t *keys)
{
    uint8_t e, j;                                           /* ix-1, ix-2 */
    const uint8_t *tbl, *p, *k;                             /* ix-3/-4, ix-5/-6, ix-7/-8 */
    uint8_t flags, pb, kb;                                  /* ix-9, ix-a, ix-b */

    flags = 0;
    tbl = rom_special_tbl_3208;
    for (e = 0; e < rom_special_cnt_3211; e++, tbl += 3) {
        k = keys; p = tbl;
        for (j = 0, p = tbl, k = keys; j < 3; ) {
            pb = *p; kb = *k;
            if (pb != 0 && kb == 0) { flags |= 0x10; break; }
            if (!((pb == 0x12 && kb >= 2 && kb <= 9) ||
                  (pb == 0x11 && ((kb >= 1 && kb <= 9) || kb == 10)) ||
                  (pb == 0x10 && (kb == 1 || kb == 10)) ||
                  (pb == 0x14 && kb >= 1 && kb <= 12) ||
                  (pb == kb))) break;
            j++;
            if (kb == 0) { flags |= 0x20; break; }
            p++; k++;
        }
        if (j == 3) flags |= 0x20;
    }
    return flags;
}

/* dialstr_build_terminated (51:6c51): hand-written routine in ASM\DIAVAL_2.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
void dialstr_build_terminated()
{
#asm
	.include	"ASM\DIAVAL_2.ASI"
#endasm
}

uint8_t dialstr_check_and_flag(uint16_t fl, const uint8_t *str)
{
    uint8_t res;
    dialstr_validate_chars(fl, str);
    if (periph_txq_option_flags & 1) {
        if (*str == 12) {
            if (call_digits_fed_count == 1) {
                res = 2;
            } else {
                msgq_init_buf_set_cursor(0);        /* msgq_init_buf_set_cursor(0) = resident 414a */
                res = 3;
            }
        } else {
            res = 1;
        }
    } else {
        res = 1;
    }
    return res;
}

uint8_t dialstr_reparse_matched_entry(void)
{
    uint8_t result, len, hi, res;       /* ix-1, ix-2, ix-3, ix-4 */
    uint8_t rec[0x11];                  /* ix-5 .. ix-0x15        */

    dial_digit_cursor = dial_digit_buf;
    memset_alt(dial_digit_buf, 0, 0x34);
    entry_fetch(rec, dial_matched_entry_idx);
    len = nibble_find(rec + 4, 1, 0xF) + 1;
    hi = 0x10 - len;
    call_digits_fed_count = nibbles_unpack_count(rec + 4, dial_digit_buf, hi, len);
    memset_alt(&dial_match_flags, 0, 0x17);
    line_rec_cur_ptr.route_ent = (route_ent_t *)route_entry_pool.raw;
    dialstr_parse_done_flag = 0;
    res = dialstr_parse_prefix(dial_digit_buf);
    if (!(call_class_a.flags & 1) && res != 3 && res != 4) { result = 0xFF; goto done; }
    ui_call_screen_tab_index = (uint8_t)(dial_matched_entry_idx + 0x4c + 0x0a);
    if (cdr_flags_9468 & 4) goto r3;
    if ((uint16_t)dial_matched_entry_idx < 0xAA) goto r3;
    if (call_line_rec_plain_test(ui_call_screen_tab_index)) goto r4;
r3:
    result = 3;
    goto done;
r4:
    vfd_clear_screen();
    display_text_line_ab08_tbl(0);
    display_text_line_ab08_tbl(1);
    task_set_flags(9, 1, ui_call_screen_word_src_b);
    cdr_flags_9468 |= 4;
    result = 4;
done:
    return result;
}

uint8_t dialstr_input_event_encode(uint16_t fl, const uint8_t *str)
{
    uint8_t result;

    result = 1;
    if (fl & 0x20) {
        if (fl & 0x10) route_dig_merge_flags(str, 3);
        else           route_dig_merge_flags(str, 1);
    }
    if (call_digits_fed_count == 0 || (fl & 0x80))
        dialstr_node_init(&call_class_a, 0);
    dialstr_validate_chars(fl, str);
    if ((fl & 0x81) == 0x81) { result = 1; goto end; }
    if ((fl & 0x190) == 0) goto no_feed;
    task_clear_flags(9, 1);
    dialstr_build_terminated(dial_digit_buf, &call_class_a, &cdr_flags_9468);
    if (call_class_a.status == 1) {
        call_class_a.status = 1;
        result = dialstr_reparse_matched_entry();
        goto end;
    }
    if (call_class_a.status == 2) {
        if ((cdr_flags_9468 & 0x30) == 0x30) {
            task_set_flags(9, 1, dial_length_limit_a598);          /* func 0x0609 */
            cdr_flags_9468 |= 8;
            result = 4;
        } else result = 2;
        cdr_flags_9468 |= 2;
        goto end;
    }
    cdr_flags_9468 &= 0xFD;
    result = 1;
    goto end;
no_feed:
    if (fl & 1) {
        if (!(cdr_flags_9468 & 4)) { call_class_a.status = 1; result = dialstr_reparse_matched_entry(); }
        else                          result = 3;
    }
end:
    return result;
}

uint8_t dialstr_ctx_reset(void)
{
    uint8_t res;
    volatile uint8_t r;   /* volatile: forces the (ix-2) result slot the ROM uses */
    memset_alt(&dial_match_flags, 0, 0x17);
    line_rec_cur_ptr.route_ent = (route_ent_t *)route_entry_pool.raw;
    dialstr_parse_done_flag = 0;
    res = dialstr_parse_prefix(dial_digit_buf);
    if (!(call_class_a.flags & 1) && res != 3 && res != 4) {
        r = 0xFF;
    } else {
        r = 3;
    }
    return r;
}

uint8_t dialstr_parse_from_buf(void)
{
    uint8_t result, idx, cnt, ch;
    uint8_t *ptr;
    uint8_t flag_a, flag_b;
    uint32_t v;
    uint8_t rec[0x11];

    result = 0xFF;
    entry_fetch(rec, dial_matched_entry_idx);
    if ((idx = nibble_find(rec + 4, 1, 0x10)) != 0xFF && idx < 0x0F) {
        memcpy(dial_digit_save_buf, dial_digit_buf, 0x34);
        memset_alt(dial_digit_buf, 0, 0x34);
        nibbles_unpack_count(rec + 4, dial_digit_buf, 0x10 - (idx + 1), idx + 1);
        v = 0;
        ch = dial_digit_buf[0];
        flag_b = 1;
        flag_a = 1;
        cnt = 0;
        ptr = dial_digit_buf;
        while (cnt < 10 && ch) {
            ch = *ptr;
            if (ch) {
                v = v * 10;
                switch (ch) {
                case 11: case 12:
                    flag_b = 0;
                    break;
                case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9:
                    v = v + ch;
                    break;
                case 10:
                    break;
                default:
                    flag_a = 0;
                }
                cnt++;
            }
            ptr++;
        }
        if (v <= 180 && v > 0 && cnt <= 3 && flag_a && flag_b) {
            v--;
            entry_fetch(rec, (uint8_t)v);
            call_class_a.status = 1;
            call_class_a.flags = rec[0];
            call_class_a.type = rec[1];
            call_class_a.b3 = rec[2];
            call_class_a.w4 = (uint16_t)(rec[0x0C] << 8) | rec[0x0D];
            dial_matched_entry_idx = (uint8_t)v;
            memset_alt(dial_digit_buf, 0, 0x34);
            nibbles_unpack_count(rec + 4, dial_digit_buf, 0x10, 0);
            result = 3;
        } else {
            if (flag_a) result = 3;
            else result = 0xFF;
        }
    } else {
        result = 0xFF;
    }
    if (result == 3) result = dialstr_ctx_reset();
    return result;
}

uint8_t dialstr_input_event_decode(uint16_t fl, const uint8_t *str)
{
    uint8_t result;

    result = 0xFF;
    if (fl & 0x20) {
        if (fl & 0x10) route_dig_merge_flags(str, 3);
        else           route_dig_merge_flags(str, 1);
    }
    task_clear_flags(9, 1);
    if (fl & 0x1D0) {
        if ((fl & 0x80) || call_digits_fed_count == 0)
            dialstr_node_init(&call_class_a, 1);
        dialstr_validate_chars(fl, str);
        if (dial_parse_result == 3 || dial_parse_result == 4) {
            if (dial_parse_result == 4) {
                if (fl & 0x200) dial_parse_result = 3;
            }
            dial_class_match_route(dial_digit_buf, &call_class_a);
            switch (call_class_a.status) {
            case 1:
                if (!(call_class_a.flags & 0x20) || dial_parse_result == 3 || (dial_match_flags & 0x10)) {
                    result = dialstr_parse_from_buf();
                } else if (call_class_a.flags & 0x20) {
                    task_set_flags(9, 1, dialstr_task_timeout);
                    result = 4;
                    dial_match_flags |= 4;
                } else {
                    task_set_flags(9, 1, dial_length_limit_a598);
                    result = 4;
                    dial_match_flags |= 4;
                }
                break;
            case 2:
                if (dial_parse_result == 4) {
                    task_set_flags(9, 1, dial_length_limit_a598);
                    dial_match_flags |= 4;
                    result = 4;
                } else if (dial_parse_result == 3) result = 1;
                else result = 2;
                break;
            case 0:
                result = 1;
                break;
            }
        } else {
            result = dial_parse_result;
        }
    } else {
        if (fl & 1) {
            if (call_class_a.status == 1) result = dialstr_parse_from_buf();
            else {
                dial_parse_result = 3;
                result = 1;
            }
        }
    }
    return result;
}

uint8_t dialstr_stack_top_check(uint16_t flags, uint16_t arg)
{
    uint8_t ret = 0xff;

    if ((flags & 0x20) != 0) {
        if ((flags & 0x10) != 0)
            route_dig_merge_flags(arg, 3);
        else
            route_dig_merge_flags(arg, 1);
    }
    if ((flags & 0x1d0) != 0) {
        task_clear_flags(9, 1);
        flags &= 0xfffe;
        if ((flags & 0x80) != 0 || call_digits_fed_count == 0)
            dialstr_node_init((uint8_t *)&call_class_a, 0);
        dialstr_validate_chars(flags, arg);
        if (dial_parse_result == 4 && (flags & 0x200) != 0) {
            dial_parse_result = 3;
        } else if (dial_parse_result == 1 && dialstr_pattern_tbl_scan(dial_digit_buf) != 0) {
            event_need_more();
            return 1;
        }
        if ((dial_match_flags & 0x10) != 0) {
            if ((flags & 0x80) != 0)
                dial_class_match_route(dial_digit_buf, (uint8_t *)&call_class_a);
            call_mode_flags_9464 |= 1;
            call_release();
            return 3;
        }
        dial_match_flags &= 0xfb;
        if (call_line_rec_in_use != 0) {
            if ((line_records.raw[(uint16_t)ui_call_screen_tab_index * 0x39] & 1) == 0)
                dial_class_match_route(dial_digit_buf, (uint8_t *)&call_class_a);
        } else {
            dial_class_match_route(dial_digit_buf, (uint8_t *)&call_class_a);
        }
        switch (dial_parse_result) {
        case 1:
            if (!((call_line_rec_in_use == 0 || (line_records.raw[(uint16_t)ui_call_screen_tab_index * 0x39] & 1) != 0) && call_line_rec_in_use != 0)) {
                if (call_class_a.status == 0) {
                    event_need_more();
                    ret = 1;
                } else if (call_class_a.status == 1) {
                    dial_matched_entry_idx = call_class_a.idx;
                    call_release();
                    ret = 3;
                }
            } else {
                call_release();
                ret = 3;
            }
            break;
        case 2:
            if (call_class_a.status == 1) {
                if ((call_class_a.flags & 0x20) != 0 && (call_flags_9466 & 4) == 0) {
                    task_set_flags(9, 1, dialstr_task_timeout);
                    ret = 4;
                } else {
                    call_release();
                    ret = 3;
                }
            } else if ((flags & 0x200) != 0) {
                event_need_more();
            } else if (call_line_rec_in_use != 0) {
                if ((line_records.raw[(uint16_t)ui_call_screen_tab_index * 0x39] & 1) != 0) {
                    call_release();
                    ret = 3;
                }
            }
            break;
        case 3:
            if (dialstr_parse_done_flag == 0) {
                call_release();
                ret = 3;
            }
            break;
        case 4:
            if (call_class_a.status == 1) {
                if ((call_class_a.flags & 0x20) != 0 && (call_flags_9466 & 4) == 0) {
                    task_set_flags(9, 1, dialstr_task_timeout);
                    ret = 4;
                } else {
                    call_release();
                    ret = 3;
                    break;
                }
            } else {
                task_set_flags(9, 1, dial_length_limit_a598);
            }
            dial_match_flags |= 4;
            break;
        default:
            error_report(0x53);
            error_report(0x2030);
            event_need_more();
            ret = 1;
            break;
        }
    } else if ((flags & 1) != 0) {
        if (dial_parse_result != 1) {
            call_release();
            ret = 3;
        } else {
            event_need_more();
            ret = 1;
        }
    }
    return ret;
}

/* ---- CONST-pool tables owned by this module (CONSTPL plan B, step4_link.md): segment CONST, pool order =
 * link order of the owners' CONST contributions */
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)
#ifndef W16
#define W16(v) ((v) & 0xff), (((v) >> 8) & 0xff)
#endif
#ifndef W32
#define W32(v) ((v) & 0xff), (((v) >> 8) & 0xff), (((v) >> 16) & 0xff), (((v) >> 24) & 0xff)
#endif
/* 3208-3210 (9 B) 9 B, 3 B/entry */
#pragma SEG(DATA,CONST)
const uint8_t rom_special_tbl_3208[9] = {
    0x0b, 0x11, 0x00, 0x0b, 0x11, 0x11, 0x00, 0x00, 0x00   /* 3208 ......... */
};
#pragma SEG(DATA,DATA)

/* 3211-3211 (1 B) 1 B = 3 */
/* rom_special_cnt_3211: retyped to its users' type (bytes unchanged) */
#pragma SEG(DATA,CONST)
const uint8_t rom_special_cnt_3211 = 0x03;
#pragma SEG(DATA,DATA)

