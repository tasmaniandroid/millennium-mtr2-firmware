/* RATTARIF.C -- Tariff table load/normalise/scan and amount-to-time accumulation.
 * 23 C function(s).
 */
#include "TYPES.H"

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "CDRRECT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CRAFT.H"
#include "FARFETCH.H"
#include "NCCSESS.H"
#include "UTLCONV.H"
#include "CALTONE.H"
#include "TARSTEP.H"
#include "ERRCTR.H"
#include "KTIME.H"

#include <STRING.H>

#define OUT (*(uint32_t *)out)

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
uint8_t rate_elt_cur_is_free(void);
uint8_t tariff_table_fsm_step(uint8_t arg);
void rate_elt_install(struct tar9_wtail *p);
uint8_t tariff_load_by_mode(uint8_t mode, uint16_t arg);
void tariff_table_normalize(struct tar_ctx *p);
void tariff_amount_to_time_accum(uint32_t amt);
struct tar_rec *tariff_rec_find_type(uint8_t type);
void rate_elt_install_type0c(void);
uint8_t tariff_table_sum_zero_check(void);
uint8_t tariff_interval_compute_div(uint8_t a, uint16_t res, uint8_t mode, void *out);
void tariff_period_len_query(uint8_t a, uint8_t b, uint16_t c);
void tariff_period_charge_query(uint8_t a, uint16_t b);
uint8_t tariff_flag_bits_extract_by_idx(int idx);
uint8_t tariff_nibble_extract_by_index(int idx, uint8_t *buf);
uint8_t tariff_lookup_time_window_retry(struct twr *p);
uint8_t tariff_load_record_by_index(uint8_t **pp);
uint8_t tariff_load_table_from_cmd(uint8_t *cmd, uint16_t *outp);
uint8_t tariff_default_block_select(void);
uint8_t tariff_load_rec_time_window(uint8_t **pp);
void tariff_step_fetch_normalize(void *src, uint8_t mode);
void tariff_table_commit_locked(uint8_t op, void *dst);
void tariff_table_init(void);
void tariff_mode_apply_by_type(uint8_t mode);

uint8_t rate_elt_cur_is_free(void)
{
    uint8_t r;

    r = 0;
    switch (rate_elt_cur.w.kind) {
    case 1:
    case 2:
    case 5:
    case 6:
        if (rate_elt_cur.w.init_charge == 0
            && (rate_elt_cur.w.init_period == 0xffff || rate_elt_cur.w.addl_charge == 0))
            r = 1;
        break;
    }
    return r;
}

/* tariff_table_fsm_step: a tariff routine between rate routines -- the ROM places it here (link order kept) */

uint8_t tariff_table_fsm_step(uint8_t arg)
{
    switch (tariff_load_state) {
    case 1:
        tariff_table_init();
    case 2:
        tariff_blk1_bands_normalize();
        memset(&rate_midcall_word_9822, 0, 0x0d);
        msg_w_982b = (uint16_t)((uint16_t)((struct tar_ent *)&tariff_blk1.f.tariff_entries) + 0xfffau);
        if (tariff_blk1.f.tariff_sentinel_word != 0xffff) {
            error_report(0x3033);
            tariff_blk1.f.tariff_sentinel_word = 0xffff;
        }
        memcpy(&tariff_ctx, &tariff_mode, 14);
        memcpy(call_timing_block, &tariff_mode, 14);
        tariff_load_state = 3;
    case 3:
        if (arg == 5) {
            tariff_load_state = 2;
            return 0;
        }
        tariff_mode_apply_by_type(arg);
        break;
    default:
        tariff_load_state = 0;
        return 1;
    }
    return 0;
}

/* rate_elt_install: a rate routine between tariff routines -- the ROM places it here (link order kept) */

void rate_elt_install(struct tar9_wtail *p)
{
    rate_elt_cur.tar9_wtail = *p;
    tariff_blk2.tar9_wtail = rate_elt_cur.tar9_wtail;
    rate_last_adj_a = 0;
    rate_last_adj_b = 0;
    rate_last_adj_mode = 0;
}

uint8_t tariff_load_by_mode(uint8_t mode, uint16_t arg)
{
    uint8_t r;
    struct tar9_wtail *p;

    p = 0;
    rate_adjust_flags = 0;
    tariff_code_word = 0;
    switch (mode) {
    case 6:
        r = tariff_load_record_by_index(&p);
        break;
    case 1:
        r = tariff_load_table_from_cmd(arg, &p);
        break;
    case 2:
        r = tariff_default_block_select();
        break;
    case 9:
        r = tariff_load_rec_time_window(&p);
        break;
    }
    if (p)
        rate_elt_install(p);
    return r;
}

void tariff_table_normalize(struct tar_ctx *p)
{
    while (p->c < 10 && p->c != -1 && p->a != -1) {
        if (p->ptr != (tariff_blk1.f.tariff_table_entry_end))
            p->ptr += 6;
        memcpy(&p->a, p->ptr, 6);
        if (p->a >= 10) break;
        if (p->ptr == (tariff_blk1.f.tariff_table_entry_end)) break;
        if (p->ptr == (tariff_blk1.f.tariff_table_entry_head) && p->a == 0 && p->b == 0 && p->c == 0)
            continue;
        if (p->a >= 10) continue;
        error_report(0x3033);
        p->a = p->c = 0;
        break;
    }
    if (p->ptr == (tariff_blk1.f.tariff_table_entry_end)) {
        if ((p->a < 10 || p->b == 0) && p->a != -1) {
            p->c = -1;
            p->a = -1;
            error_report(0x3033);
        }
    }
    if (p->a == -1) {
        p->d = 0xff;
        p->e = -1;
    } else {
        p->d = (uint8_t)(p->a / 60);
        p->e = p->a % 60;
    }
}

void tariff_amount_to_time_accum(uint32_t amt)
{
    int q;
    int r;
    if (call_charge_work < amt)
        return;
    call_charge_work -= amt;
    if (tariff_ctx.d == 0xff) {
        ui_prompt_mode_flags |= 0x20;
        return;
    }
    ui_prompt_elapsed.l += (int16_t)tariff_ctx.a;
    do {
        if (!(ui_prompt_mode_flags & 0x20)) {
            if (tariff_ctx.b != 0) {
                q = (int)(call_charge_work / (uint32_t)(uint16_t)tariff_ctx.b);
                if (tariff_ctx.a != 0) {
                    r = tariff_ctx.c / tariff_ctx.a;
                    if (tariff_ctx.c != -1 && q >= r) {
                        call_charge_work -= (uint16_t)r * (uint16_t)tariff_ctx.b;
                        ui_prompt_elapsed.l += (int32_t)tariff_ctx.a * (int32_t)r;
                        rate_midcall_word_981f += r;
                        tariff_ctx.c = 0;
                    } else {
                        call_charge_work -= (uint16_t)q * (uint16_t)tariff_ctx.b;
                        ui_prompt_elapsed.l += (int32_t)tariff_ctx.a * (int32_t)q;
                        rate_midcall_word_981f += q;
                        return;
                    }
                } else {
                    call_charge_work -= (uint32_t)(uint16_t)tariff_ctx.b;
                    if (tariff_ctx.c != -1)
                        tariff_ctx.c = 0;
                    rate_midcall_word_981f++;
                }
            } else {
                if (tariff_ctx.a >= 10 && tariff_ctx.c != -1) {
                    r = tariff_ctx.c / tariff_ctx.a;
                    ui_prompt_elapsed.l += (int32_t)tariff_ctx.a * (int32_t)r;
                    rate_midcall_word_981f += r;
                } else {
                    ui_prompt_mode_flags |= 0x20;
                    rate_midcall_word_981f++;
                    return;
                }
            }
            tariff_table_normalize(&tariff_ctx);
            if (tariff_ctx.d == 0xff)
                ui_prompt_mode_flags |= 0x20;
        }
    } while (call_charge_work >= (uint32_t)(uint16_t)tariff_ctx.b && !(ui_prompt_mode_flags & 0x20));
}

struct tar_rec *tariff_rec_find_type(uint8_t type)
{
    int i;

    for (i = 0; i < 0x80; i++) {
        far_rate_elt_fetch(&tariff_rec_read.tar_rec, i);
        if (tariff_rec_read.tar_rec.type == type)
            return &tariff_rec_read.tar_rec;
    }
    return 0;
}

/* rate_elt_install_type0c: a rate routine between tariff routines -- the ROM places it here (link order kept) */

void rate_elt_install_type0c(void)
{
    struct tar_rec *p;

    p = tariff_rec_find_type(0x0c);
    if (p) {
        p->type = 2;
        rate_elt_install(p);
    }
}

uint8_t tariff_table_sum_zero_check(void)
{
    uint8_t n;
    uint16_t sum;
    struct tar_ent *p;
    p = ((struct tar_ent *)&tariff_blk1.f.tariff_entries);
    n = (uint8_t)(sum = 0);
    do {
        sum += p->b;
        n++;
        if (p->a == 0xffff) break;
        if (p->c == 0xffff) break;
        p++;
    } while (n <= 3);
    return sum == 0;
}

uint8_t tariff_interval_compute_div(uint8_t a, uint16_t res, uint8_t mode, void *out)
{
    uint8_t i, t, k, flag;
    uint32_t acc;
    struct tar6 *p;

    k = 1;
    OUT = 0;
    acc = 0;
    flag = 0;
    p = tariff_blk1.tar6.tbl;
    for (i = 1; i <= 3 && flag == 0; i++) {
        t = k;
        if (p->a == -1) {
            if (t >= a) {
                if (a != k)
                    acc = 0;
                OUT = acc + p->b;
            } else {
                flag = 1;
            }
            break;
        } else if (p->c == -1 || i == 3) {
            if (p->a == 0) {
                flag = 1;
                OUT = 0;
                break;
            }
            if (a != t)
                acc = 0;
            OUT = acc + p->b;
            break;
        } else {
            if (p->a == 0 || p->c == 0 || p->c < p->a) {
                acc += p->b;
                p += 1;
                continue;
            }
            if (a != t)
                acc = 0;
            k = t + p->c / p->a;
            if (a >= t && a < k) {
                OUT = acc + p->b;
                break;
            }
            p += 1;
        }
    }
    *(uint16_t *)res = (mode == 1) ? ((p->a == -1) ? p->a : p->a / 60) : p->a;
    if (flag == 0)
        return 1;
    OUT = 0;
    return 0;
}

void tariff_period_len_query(uint8_t a, uint8_t b, uint16_t c)
{
    uint32_t loc;
    tariff_interval_compute_div(a, c, b, &loc);
}

void tariff_period_charge_query(uint8_t a, uint16_t b)
{
    uint16_t loc;
    tariff_interval_compute_div(a, &loc, 0, b);
}

uint8_t tariff_flag_bits_extract_by_idx(int idx)
{
    uint8_t r;
    if (idx % 2 == 0) {
        if (idx % 4 == 0)
            r = (tariff_flag_bits_97e4[0] & 0xc0) >> 6;
        else
            r = (tariff_flag_bits_97e4[0] & 0x0c) >> 2;
    } else if ((idx - 1) % 4 == 0) {
        r = (tariff_flag_bits_97e4[0] & 0x30) >> 4;
    } else {
        r = tariff_flag_bits_97e4[0] & 0x03;
    }
    return r;
}

uint8_t tariff_nibble_extract_by_index(int idx, uint8_t *buf)
{
    uint8_t r;
    if (buf == 0) {
        error_report(0x3032);
        return 0x81;
    }
    if (idx % 2 == 0)
        r = (*((idx >> 1) + (buf + 2 + 2)) & 0xf0) >> 4;
    else
        r = *((idx >> 1) + (buf + 2 + 2)) & 0x0f;
    return r;
}

uint8_t tariff_lookup_time_window_retry(struct twr *p)
{
    uint8_t done = 0, res, i, retry;
    uint32_t t;
    uint8_t idx, pos;

    idx = 0;
    pos = 0;
    if (p == 0) {
        error_report(0x3032);
        return 0x81;
    }
    route_list_find_type(dial_digit_buf, 0x30, 0, &pos, &idx);
    retry = 5;
    while (done == 0) {
        t = str_translate_strtoul(dial_digit_buf + pos, retry);
        i = 0;
        if (t == 0)
            i = 200;
        while (done == 0 && i < 200) {
            if (t == (uint32_t)*(uint16_t *)((uint8_t *)p + 1 + 1 + 1 + 4 + (uint16_t)i * (uint16_t)3)) {
                res = *((uint8_t *)p + 1 + 1 + 1 + 4 + (uint16_t)i * (uint16_t)3 + 1 + 1);
                done = 1;
            } else
                i++;
        }
        if (done == 0)
            retry--;
        if (retry == 0) {
            switch (*((uint8_t *)p + 1 + 1 + 1 + 1) & 3) {
            case 0:
            default:
                res = 0;
                break;
            case 1:
                res = *((uint8_t *)p + 1 + 1 + 1 + 1 + 1);
                break;
            case 2:
            case 3:
                res = 1;
                break;
            }
            done = 1;
        }
    }
    return res;
}

uint8_t tariff_load_record_by_index(uint8_t **pp)
{
    uint8_t idx, res;
    uint8_t *q;

    q = 0;
    tariff_load_state = 0;
    tariff_mode = 0xff;
    if (call_flags_9466 & 4)
        idx = *((uint8_t *)&line_records.aafd_ent[ui_call_screen_tab_index] + 1 + 1);
    else
        idx = call_class_a.b3;
    if (idx < 0x80) {
        far_rate_elt_fetch(&tariff_rec_read.tar_rec, idx);
        q = (uint8_t *)&tariff_rec_read.tar_rec;
        tariff_mode = *q;
    } else {
        error_report(0x3032);
        return 5;
    }
    switch (tariff_mode) {
    case 4:
        res = 2;
        break;
    case 0:
    case 7:
    case 8:
        res = 6;
        break;
    case 1:
    case 2:
    case 5:
    case 6:
    case 9:
        tariff_load_state = 1;
        res = 0;
        break;
    case 3:
    default:
        res = 1;
        break;
    }
    *pp = q;
    return res;
}

uint8_t tariff_load_table_from_cmd(uint8_t *cmd, uint16_t *outp)
{
    uint8_t st, first, rc, mode;
    uint8_t *ptr6, *ent;
    int own_npa;
    int npa;
    uint8_t own[3];
    int idx;
    union { uint16_t w; uint8_t b[2]; } key;
    uint8_t cur[2];
    int j;
    uint8_t *p;

    st = 0;
    first = 1;
    ent = 0;
    tariff_load_state = 0;
    tariff_mode = 0xff;
    mode = 0xff;
    if (cmd[0] == 0) {
        read_b2a3_b2a4_pair_delay(cmd);
        call_dial_buf_saved_flag = 1;
        first = 0;
    }
    key.b[0] = (cmd[0] << 4) | cmd[1];
    key.b[1] = (cmd[2] << 4) | 0x0e;
    read_b2a3_b2a4_pair_delay(own);
    own_npa = (uint16_t)own[0] * 100 + (uint16_t)own[1] * 10 + own[2];
    idx = (((uint16_t)cmd[3] * (uint16_t)10 + cmd[4]) * (uint16_t)10 + cmd[5]) - 200;
    if (idx < 0)
        return 4;
    if (first == 0)
        memset(route_triple_a, 0, 3);
    j = 0;
    far_npa_key_fetch(&tariff_cmd_code_cur.b.lo, j);
    far_npa_nxx_rate_fetch(tariff_flag_bits_97e4, j, idx);
body:
    if (tariff_cmd_code_cur.b.lo == 0 && (tariff_cmd_code_cur.b.tariff_cmd_flags_byte & 0xf0) == 0)
        goto next;
    if ((key.w != tariff_cmd_code_cur.w) != st)
        goto next;
    rc = tariff_flag_bits_extract_by_idx(idx);
    if (rc < 0x80) {
        far_rate_elt_fetch(&tariff_rec_read.f, rc);
        ent = tariff_rec_read.f.b;
        tariff_mode = *ent;
    } else {
        error_report(0x3032);
        return 5;
    }
    if (st == 0) {
        tariff_rec_cur = tariff_rec_read.f;
        ptr6 = tariff_rec_cur.b;
        mode = tariff_mode;
        memcpy(cur, &tariff_cmd_code_cur.b.lo, 2);
        if (first) {
            if (tariff_mode == 3 || tariff_mode == 4)
                goto phase2;
            if (tariff_mode == 7 || tariff_mode == 0 || tariff_mode == 8)
                return 6;
            call_rec_dial_digits.raw[0] = tariff_cmd_code_cur.b.lo;
            call_rec_dial_digits.f.tariff_load_byte = call_rec_dial_digits.f.tariff_load_byte & 0x0f;
            call_rec_dial_digits.f.tariff_load_byte = call_rec_dial_digits.f.tariff_load_byte | (tariff_cmd_code_cur.b.tariff_cmd_flags_byte & 0xf0);
            memcpy(dial_digits.raw, call_rec_dial_digits.raw, 2);
            tariff_load_state = 1;
            *outp = (uint16_t)ent;
            npa = (uint16_t)cmd[0] * 100 + (uint16_t)cmd[1] * 10 + cmd[2];
            if ((tariff_mode == 1 || tariff_mode == 2) && own_npa != npa)
                tariff_code_word = npa;
            return 0;
        }
    }
    if (tariff_mode == 1 || tariff_mode == 2) {
        call_rec_dial_digits.raw[0] = tariff_cmd_code_cur.b.lo;
        call_rec_dial_digits.f.tariff_load_byte = call_rec_dial_digits.f.tariff_load_byte & 0x0f;
        call_rec_dial_digits.f.tariff_load_byte = call_rec_dial_digits.f.tariff_load_byte | (tariff_cmd_code_cur.b.tariff_cmd_flags_byte & 0xf0);
        memcpy(dial_digits.raw, call_rec_dial_digits.raw, 2);
        tariff_load_state = 1;
        *outp = (uint16_t)ent;
        if (st)
            tariff_code_word = tariff_cmd_code_cur.w;
        return 0;
    }
next:
    j++;
    far_npa_key_fetch(&tariff_cmd_code_cur.b.lo, j);
    far_npa_nxx_rate_fetch(tariff_flag_bits_97e4, j, idx);
    if (j < 0x10)
        goto body;
    if (st++ == 0 && first == 0 && (tariff_load_flags & 1) == 0) {
        j = 0;
        far_npa_key_fetch(&tariff_cmd_code_cur.b.lo, j);
        far_npa_nxx_rate_fetch(tariff_flag_bits_97e4, j, idx);
        goto body;
    }
phase2:
    if (tariff_mode == 0xff) {
        if (call_mode_flags_aabe & 1) {
            memcpy(cur, &key, 2);
            j = (((uint16_t)cmd[0] * (uint16_t)10 + cmd[1]) * (uint16_t)10 + cmd[2]) - 200;
            if (j < 0)
                return 4;
            p = tariff_cmd_table_buf;
            rc = tariff_nibble_extract_by_index(j, p);
            if (rc > 1) {
                far_rate_elt_fetch(&tariff_rec_read.f, rc + 14);
                ent = tariff_rec_read.f.b;
                tariff_mode = *ent;
                if (tariff_mode == 7 || tariff_mode == 0 || tariff_mode == 8) {
                    mode = tariff_mode;
                    st = 6;
                } else if (tariff_mode == 3) {
                    st = 1;
                } else if (tariff_mode == 4) {
                    st = 2;
                } else {
                    if ((tariff_mode == 1 || tariff_mode == 2) && j + 200 != own_npa)
                        tariff_code_word = j + 200;
                    mode = tariff_mode;
                    tariff_load_state = 1;
                    st = 0;
                }
            } else if (rc == 1) {
                st = 2;
            } else {
                st = 3;
            }
        } else {
            st = 3;
        }
    } else {
        if (mode == 4) {
            st = 2;
        } else if (mode == 5 || mode == 6) {
            st = 0;
            ent = ptr6;
            tariff_load_state = 1;
        } else {
            st = 1;
        }
    }
    if (tariff_load_state == 1) {
        call_rec_dial_digits.raw[0] = cur[0];
        call_rec_dial_digits.f.tariff_load_byte = call_rec_dial_digits.f.tariff_load_byte & 0x0f;
        call_rec_dial_digits.f.tariff_load_byte = call_rec_dial_digits.f.tariff_load_byte | (cur[1] & 0xf0);
        memcpy(dial_digits.raw, call_rec_dial_digits.raw, 2);
    }
    tariff_mode = mode;
    *outp = (uint16_t)ent;
    return st;
}

uint8_t tariff_default_block_select(void)
{
    uint8_t r;
    tariff_load_state = 0;
    tariff_mode = tariff_blk1.tar_blk.mode;
    if (tariff_mode == 3) {
        r = 1;
    } else if (tariff_mode == 4) {
        r = 2;
    } else {
        rate_last_adj_a = 0;
        rate_last_adj_b = 0;
        rate_last_adj_mode = 0;
        tariff_blk2.tar_blk = tariff_blk1.tar_blk;
        r = 0;
        tariff_load_state = 2;
    }
    return r;
}

uint8_t tariff_load_rec_time_window(uint8_t **pp)
{
    uint8_t r1, res;
    struct twr *p;
    uint8_t *q;

    q = 0;
    tariff_load_state = 0;
    p = (struct twr *)tariff_time_window_tbl;   /* 2.11: ring_big_buf+362 */
    r1 = tariff_lookup_time_window_retry(p);
    switch (r1) {
    case 0:
        res = 6;
        break;
    case 1:
        res = 2;
        break;
    default:
        if (r1 < 100) {
            far_rate_elt_fetch(&tariff_rec_read.tar_rec, r1 + 0x1c);
            q = (uint8_t *)&tariff_rec_read.tar_rec;
            tariff_mode = *q;
            if (tariff_mode == 7 || tariff_mode == 0 || tariff_mode == 8)
                res = 6;
            else if (tariff_mode == 3)
                res = 1;
            else if (tariff_mode == 4)
                res = 2;
            else {
                tariff_load_state = 1;
                res = 0;
            }
        } else {
            switch (*((uint8_t *)p + 1 + 1 + 1 + 1) & 3) {
            case 0:
            default:
                res = 6;
                break;
            case 1:
                r1 = *((uint8_t *)p + 1 + 1 + 1 + 1 + 1);
                far_rate_elt_fetch(&tariff_rec_read.tar_rec, r1 + 0x1c);
                q = (uint8_t *)&tariff_rec_read.tar_rec;
                tariff_mode = *q;
                if (tariff_mode == 7 || tariff_mode == 0 || tariff_mode == 8)
                    res = 6;
                else if (tariff_mode == 3)
                    res = 1;
                else if (tariff_mode == 4)
                    res = 2;
                else {
                    tariff_load_state = 1;
                    res = 0;
                }
                break;
            case 2:
            case 3:
                res = 2;
                break;
            }
        }
        break;
    }
    *pp = q;
    return res;
}

void tariff_step_fetch_normalize(void *src, uint8_t mode)   /* ROM caller pushes (p, mode); callee ignores mode */
{
    memcpy((uint8_t *)&tariff_step_work_blk, src, 14);
    while (tariff_step_work_blk.tcur_97f8.m.tariff_window_interval <= 0 && tariff_step_work_blk.tcur_97f8.m.tariff_window_interval != -1 && tariff_step_work_blk.tcur_97f8.sw != -1) {
        if ((uint16_t)(tariff_blk1.f.tariff_table_entry_end) != tariff_step_work_blk.tariff_record_ptr)
            tariff_step_work_blk.tariff_record_ptr += 6;
        memcpy(tariff_step_work_blk.tcur_97f8.raw, (void *)tariff_step_work_blk.tariff_record_ptr, 6);
        if (tariff_step_work_blk.tcur_97f8.sw >= 10) break;
        if (tariff_step_work_blk.tcur_97f8.sw == -1) break;
        if ((uint16_t)(tariff_blk1.f.tariff_table_entry_end) == tariff_step_work_blk.tariff_record_ptr) break;
        if ((uint16_t)(tariff_blk1.f.tariff_table_entry_head) == tariff_step_work_blk.tariff_record_ptr && tariff_step_work_blk.tcur_97f8.sw == 0 && tariff_step_work_blk.tcur_97f8.m.tariff_rate_amount == 0 && tariff_step_work_blk.tcur_97f8.m.tariff_window_interval == 0)
            continue;
        if (tariff_step_work_blk.tcur_97f8.sw >= 10) continue;
        error_report(0x3033);
        tariff_step_work_blk.tcur_97f8.sw = tariff_step_work_blk.tcur_97f8.m.tariff_window_interval = 0;
        break;
    }
    if ((uint16_t)(tariff_blk1.f.tariff_table_entry_end) == tariff_step_work_blk.tariff_record_ptr) {
        if ((tariff_step_work_blk.tcur_97f8.sw < 10 || tariff_step_work_blk.tcur_97f8.m.tariff_rate_amount == 0) && tariff_step_work_blk.tcur_97f8.sw != -1) {
            tariff_step_work_blk.tcur_97f8.sw = -1;
            error_report(0x3033);
        }
    }
    if (tariff_step_work_blk.tcur_97f8.sw == -1) {
        tariff_step_work_blk.tariff_time_block_index = 0xff;
        tariff_step_work_blk.tariff_time_block_offset = -1;
    } else {
        tariff_step_work_blk.tariff_time_block_index = tariff_step_work_blk.tcur_97f8.sw / 60;
        tariff_step_work_blk.tariff_time_block_offset = tariff_step_work_blk.tcur_97f8.sw % 60;
        if (tariff_step_work_blk.tcur_97f8.m.tariff_window_interval != -1)
            tariff_step_work_blk.tcur_97f8.m.tariff_window_interval -= tariff_step_work_blk.tcur_97f8.sw;
    }
    tariff_step_work_blk.tariff_record_advance_count++;
}

void tariff_table_commit_locked(uint8_t op, void *dst)
{
    sched_lock();
    if (op & 0x80) {
        if ((op & 0x0f) == 3) {
            call_credit_remaining -= (uint32_t)call_tariff_rate_amount;
            call_charge_accum_b += (uint32_t)call_tariff_rate_amount;
            if (tariff_step_work_blk.tariff_time_block_index != 0xff)
                call_msg_remaining_i16 += tariff_step_work_blk.tcur_97f8.sw;
            else
                ui_prompt_mode_flags |= 0x10;
        } else if ((op & 0x0f) == 4) {
            call_charge_work -= (uint32_t)(uint16_t)tariff_ctx.b;
            if (tariff_ctx.d == 0xff)
                ui_prompt_mode_flags |= 0x20;
            else
                ui_prompt_elapsed.l += (int16_t)(uint16_t)tariff_ctx.a;
            call_charge_step_acc.l += (uint32_t)tariff_step_work_blk.tcur_97f8.m.tariff_rate_amount;
        } else if ((op & 0x0f) == 7) {
            call_charge_pending += (uint32_t)tariff_step_work_blk.tcur_97f8.m.tariff_rate_amount;
            if (tariff_step_work_blk.tariff_time_block_index == 0xff)
                ui_prompt_mode_flags |= 0x100;
            else
                call_msg_pending_w += tariff_step_work_blk.tcur_97f8.sw;
            ui_prompt_mode_flags |= 0x200;
        }
    }
    memcpy(dst, (uint8_t *)&tariff_step_work_blk, 14);
    tariff_load_state = 3;
    sched_unlock();
}

void tariff_table_init(void)
{
    memset((void *)(RA_tariff_blk1 + 1), 0, 0x13);
    *(volatile uint16_t *)(RA_tariff_blk1 + 1) = *(volatile uint16_t *)(RA_rate_elt_cur + 1);
    tariff_blk1.f.rate_adjust_word_a = rate_elt_cur.f.rate_init_charge;
    if (tariff_blk1.f.tariff_entry0_c != 0xffff)
        *(volatile uint16_t *)(RA_tariff_blk1 + 5) = *(volatile uint16_t *)(RA_rate_elt_cur + 1);
    *(volatile uint16_t *)(RA_tariff_blk1 + 13) = *(volatile uint16_t *)(RA_rate_elt_cur + 5);
    tariff_blk1.f.rate_adjust_word_c = rate_elt_cur.f.rate_addl_charge;
    tariff_blk1.f.tariff_sentinel_word = 0xffff;
}

void tariff_mode_apply_by_type(uint8_t mode)
{
    uint8_t *p;
    if ((mode & 0x0f) == 3)
        p = &tariff_mode;
    else if ((mode & 0x0f) == 4) {
        p = (uint8_t *)&tariff_ctx;
        if ((int16_t)rate_midcall_word_981f < (int16_t)rate_midcall_word_982d)
            memcpy(&tariff_ctx, &tariff_mode, 14);
    } else if ((mode & 0x0f) == 7)
        p = call_timing_block;
    tariff_step_fetch_normalize(p, mode);
    tariff_table_commit_locked(mode, p);
}
