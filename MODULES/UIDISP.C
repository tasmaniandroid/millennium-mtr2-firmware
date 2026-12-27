/* UIDISP.C -- Display helpers and UI slot init/reset (packed nibbles, time digits, text lines).
 * 22 C function(s).
 */
#include "TYPES.H"

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "CFGTYPE.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "RATTARIF.H"
#include "CALACCT.H"
#include "PRMFR.H"
#include "PRMB6C.H"
#include "PRMB6F.H"
#include "CRFMSGLN.H"
#include "FARFETCH.H"
#include "AUXSTAGE.H"
#include "CFGSEL.H"
#include "ERRCTR.H"
#include "EVTFLAG.H"
#include "LRCSTATE.H"
#include "MSGQ.H"
#include "TMRSLOT.H"
#include "UIDISP.H"
#include "VFDDRV.H"
#include "VFDPORT.H"
/* prototypes from KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */

struct tpl;

struct ui_slot;

struct ui_slot { uint8_t flags; uint16_t state; uint8_t cmd; };

struct tpl_ent { uint8_t a; uint8_t b; uint8_t *p; };

struct tpl { uint8_t flags; uint16_t state; uint8_t cmd; struct tpl_ent s[4]; };

struct ui_element { uint8_t type; uint8_t col; void *payload; };

/* ---- functions this module calls ---- */

extern void task_clear_byte6(uint16_t a, uint16_t b);
extern void task_clear_flags(uint16_t a, uint16_t b);
extern void task_set_flags_cur();
extern void task_signal();
extern void vfd_put_table_char(uint8_t v);

/* ---- functions defined in this module ---- */
void lang_msg_lines_fetch(uint8_t lang, uint8_t msg, uint8_t *dst);
void display_put_packed_nibbles(const uint8_t *s);
void amount_print_dollars(uint32_t v);
void display_class_text_line20(void);
void display_format_time_digits(uint32_t *p, uint8_t mode);
void ui_slots_reset_task13(void);
void ui_slot_b_reset(void);
void ui_slot_init(struct ui_slot *s, uint16_t st);
void ui_slot_fill_template(struct tpl *t, uint8_t op);
void ui_primary_slot_set(uint16_t st, uint8_t b);
void ui_state_post_notify(uint16_t st, uint8_t b, uint16_t ticks);
void ui_render_slots(uint8_t mask);
void ui_state_set_ex(uint16_t st, uint8_t b);
void ui_state_set(uint16_t st);
void display_text_line_from_tbl(uint8_t row, uint16_t v);
void display_text_line_ab08_tbl();
void ui_state_set_notify(uint16_t st, uint8_t b, uint16_t ticks);
void ui_task_start_reset(void);
void ui_secondary_slot_set(uint16_t st, uint8_t bits, uint8_t b);
void ui_secondary_state_set(uint16_t st, uint8_t bits, uint8_t b);
void ui_state_set_clear_aux(uint8_t arg);
int ui_task_handler(int unused);

void lang_msg_lines_fetch(uint8_t lang, uint8_t msg, uint8_t *dst)
{
    uint16_t i;

    i = (uint16_t)msg * 2;
    switch (lang) {
    case 0:
        prompt_en_record_copy(dst, i++);
        prompt_en_record_copy(dst + 0x14, i);
        break;
    case 1:
        prompt_fr_record_copy(dst, i++);
        prompt_fr_record_copy(dst + 0x14, i);
        break;
    case 2:
        prompt_es_record_copy(dst, i++);
        prompt_es_record_copy(dst + 0x14, i);
        break;
    case 3:
        table_entry_copy_20x20(dst, i++);
        table_entry_copy_20x20(dst + 0x14, i);
        break;
    }
}

void display_put_packed_nibbles(const uint8_t *s)
{
    while (*s != 0) {
        if (*s & 0x40) vfd_put_table_char(0x10);
        vfd_put_table_char(*s & 0x0f);
        if (*s++ & 0x80) vfd_put_table_char(0x10);
    }
}

/* amount_print_dollars: a amount routine between display routines -- the ROM places it here (link order kept) */

void amount_print_dollars(uint32_t v)
{
    if (v == 0) {
        error_report(0x51);
        error_report(0x3031);
        v = 0;
    }
    if (v >= 100000UL) {
        error_report(0x51);
        error_report(0x3031);
        v = 0;
    }
    if (v / 10000UL > 0) {
        vfd_put_char(0x24);
        vfd_put_char((uint8_t)(v / 10000UL) + 0x30);
        vfd_put_char((uint8_t)((v % 10000UL) / 1000UL) + 0x30);
    } else if (v / 1000UL > 0) {
        vfd_put_char(0x20);
        vfd_put_char(0x24);
        vfd_put_char((uint8_t)(v / 1000UL) + 0x30);
    } else {
        vfd_put_char(0x20);
        vfd_put_char(0x20);
        vfd_put_char(0x24);
    }
    vfd_put_char((uint8_t)((v / 100UL) % 10UL) + 0x30);
    vfd_put_char(0x2e);
    vfd_put_char((uint8_t)((v % 100UL) / 10UL) + 0x30);
    vfd_put_char((uint8_t)((v % 100UL) % 10UL) + 0x30);
}

void display_class_text_line20(void)
{
    uint8_t i;
    vfd_set_cursor(0x14);
    for (i = 0; i < 0x14; i++)
        vfd_put_char((rec33_table.rows[call_mode_arg_942b] + 7)[i]);
}

void display_format_time_digits(uint32_t *p, uint8_t mode)
{
    uint16_t v;
    if (*p >= 60000UL)
        v = 60000;
    else
        v = *p;
    if (v >= 60000) {
        if (mode == 0x15) {
            error_report(0x51);
            error_report(0x3031);
            v = 59999;
        }
    }
    if (v >= 6000) {
        if (mode == 10) {
            error_report(0x51);
            error_report(0x3031);
            v = 5999;
        }
    }
    if (v >= 60) {
        if (mode == 11) {
            error_report(0x51);
            error_report(0x3031);
            v = 59;
        }
    }
    if (mode == 0x15) {
        if (v / 60 >= 100) {
            vfd_put_char(v / 6000 + '0');
            v = v % 6000;
        } else {
            vfd_put_char(0x20);
            mode = 10;
        }
    }
    if (mode == 10 || mode == 0x15) {
        if (mode == 0x15 || v / 60 >= 10) {
            vfd_put_char(v / 600 + '0');
            mode = 10;
        } else {
            vfd_put_char(0x20);
        }
        vfd_put_char(v / 60 % 10 + '0');
        vfd_put_char(':');
    }
    if (mode == 10) {
        vfd_put_char((v = v % 60) / 10 + '0');
    } else {
        if (v >= 10)
            vfd_put_char(v / 10 + '0');
        else
            vfd_put_char(0x20);
    }
    vfd_put_char(v % 10 + '0');
}

void ui_slots_reset_task13(void)
{
    ui_slot_status_flags = 0;
    ui_slot_ctl_state_a.raw[0] = 0;
    ram_u8_90a2 = 0;
    ram_u8_90a6 = 0;
    ram_u8_90aa = 0;
    ram_u8_90ae = 0;
    ram_u8_90a1 = 0x11;
    slot_b_p24_b.f.b = 0;
    ui_slot_b_field_clear = 0;
    ui_slot_b_flag_clear = 0;
    ui_slot_b_default_id = 0x11;
    task_clear_flags(TASK_UI, 1);
    task_clear_flags(TASK_UI, 2);
    task_clear_byte6(TASK_UI, 0x21);
}

void ui_slot_b_reset(void)
{
    slot_b_p24_b.f.b = 0;
    ui_slot_b_field_clear = 0;
    ui_slot_b_flag_clear = 0;
    ui_slot_b_default_id = 0x11;
    task_clear_flags(TASK_UI, 1);
}

void ui_slot_init(struct ui_slot *s, uint16_t st)
{
    s->flags |= 1;
    s->flags &= 0xf9;
    s->state = st;
    s->cmd = 0x11;
}

void ui_slot_fill_template(struct tpl *t, uint8_t op)
{
    struct tpl_ent *e;
    uint32_t lv;
    if (!t->s[0].a)
        e = &t->s[0];
    else if (!t->s[1].a)
        e = &t->s[1];
    else if (!t->s[2].a)
        e = &t->s[2];
    else
        e = &t->s[3];
    switch (op) {
    case 0:
        break;
    case 2:
        e->a = 9;
        e->b = 0;
        e->p = &msgq_buf[0];
        break;
    case 3:
    case 0x1b:
        if ((!(ui_call_screen_flags & 1) || line_sub == 9
             || (!(dial_pack_flags_9586 & 8) && !(rec33_table.rows[coin_class_idx][0x1b] & 1) && call_coin_route_pending))
            && op != 0x1b)
            break;
        e->a = 9;
        e->b = 0x16;
        if (ui_dial_flag0_test()) {
            if (call_coin_route_pending && op != 0x1b)
                msgq_reset_put_dial_digits(&aux_dev_dtmf_buf_d[0]);
        }
        e->p = &msgq_buf[0];
        break;
    case 4:
        e->a = 4;
        e->b = 0x1d;
        e->p = &pin_buf[0];
        break;
    case 18:
        e->a = 0x12;
        e->b = 0;
        e->p = rec33_table.rows[call_mode_arg_942b] + 7;
        break;
    case 7:
        e->a = 0xc;
        e->b = 0x21;
        e->p = &call_credit_snapshot.b.b0;
        break;
    case 17:
        e->a = 0xc;
        e->b = 0xd;
        e->p = &call_credit_snapshot.b.b0;
        break;
    case 8:
        e->a = 0xc;
        e->b = 0x21;
        e->p = &call_charge_step_acc.b.b0;
        break;
    case 19:
        e->a = 0xc;
        e->b = 0xd;
        ui_tariff_period_charge_tmp = 0;
        tariff_period_charge_query(1, &ui_tariff_period_charge_tmp);
        e->p = (uint8_t *)&ui_tariff_period_charge_tmp;
        break;
    case 20:
        e->a = 0xc;
        e->b = 0x21;
        e->p = (uint8_t *)&ui_template_value_u32;
        ui_template_value_u32 = 0;
        tariff_period_charge_query(2, &lv);
        ui_template_value_u32 = lv;
        break;
    case 23:
        e->a = 0x19;
        e->b = 6;
        ui_tariff_period_len_b = 0;
        tariff_period_len_query(1, 1, &ui_tariff_period_len_b);
        if (ui_tariff_period_len_b < 0)
            ui_tariff_period_len_b = 999;
        e->p = (uint8_t *)&ui_tariff_period_len_b;
        break;
    case 24:
        e->a = 0x19;
        e->b = 0x1a;
        ui_tariff_period_len_a = 0;
        tariff_period_len_query(2, 1, &ui_tariff_period_len_a);
        if (ui_tariff_period_len_a < 0)
            ui_tariff_period_len_a = 999;
        e->p = (uint8_t *)&ui_tariff_period_len_a;
        break;
    case 5:
        e->a = 0x15;
        e->b = 0xe;
        e->p = &ui_prompt_elapsed_snapshot.b.b0;
        break;
    case 6:
        e->a = 0x10;
        e->b = 0;
        e->p = &call_open_count_a;
        break;
    case 15:
        e->a = 0xb;
        e->b = 0xd;
        e->p = &ui_prompt_elapsed_snapshot.b.b0;
        break;
    case 13:
        t->flags |= 2;
        break;
    case 14:
        t->flags |= 4;
        break;
    default:
        error_report(0x51);
        error_report(0x2030);
        break;
    }
}

void ui_primary_slot_set(uint16_t st, uint8_t b)
{
    ui_slot_init((struct ui_slot *)ui_slot_ctl_state_a.raw, st);
    ui_slot_fill_template((struct tpl *)ui_slot_ctl_state_a.raw, b);
}

void ui_state_post_notify(uint16_t st, uint8_t b, uint16_t ticks)
{
    ui_slots_reset_task13();
    ui_primary_slot_set(st, b);
    ui_slot_status_flags |= 1;
    task_set_flags(TASK_UI, 2, ticks);
}

void ui_render_slots(uint8_t mask)
{
    uint8_t i;
    uint8_t sel;
    uint8_t t;
    uint8_t *line;
    struct tpl_ent *ent;
    struct tpl *s;
    uint8_t buf[40];

    if (ui_slot_status_flags & 1)
        s = (struct tpl *)ui_slot_ctl_state_a.raw;
    else if (ui_slot_status_flags & 2)
        s = (struct tpl *)slot_b_p24_b.raw;
    else
        return;
    if (mask & 1) {
        vfd_ctrl_cmd(0x11, 0);
        vfd_ctrl_cmd(0x17, 0);
        if (s->flags & 2) {
            vfd_ctrl_cmd(0x16, 0);
            vfd_ctrl_cmd(0x16, 0x13);
        }
        if (s->flags & 4) {
            vfd_ctrl_cmd(0x16, 0x14);
            vfd_ctrl_cmd(0x16, 0x27);
        }
        vfd_set_cursor(0);
        i = s->state;
        if (s->state & 0x100) {
            line = buf;
            craft_msg_lines_copy(config_sel_tbl_index, i, buf);
        } else {
            if (config_image.sig2 == 0x1f2e && (ui_cardslot_flags.b.lo & 8))
                sel = config_sel_needs_advance();
            else
                sel = (config_image.sig2 == 0x1f2e) ? config_sel_changed_flag : config_sel_msg_current;
            line = buf;
            if (config_image.sig2 == 0x1f2e)
                msgtab_fetch(buf, i * 2, sel);
            else
                lang_msg_lines_fetch(sel, i, buf);
        }
        for (i = 0; i < 0x28; i++)
            vfd_put_char(*line++);
    }
    vfd_ctrl_cmd(s->cmd, 0);
    for (i = 0; i < 4; i++) {
        ent = &s->s[i];
        if (!ent->a)
            continue;
        vfd_set_cursor(ent->b);
        switch (ent->a) {
        case 9:
            vfd_ctrl_cmd(0x15, 0);
            display_put_packed_nibbles(ent->p);
            break;
        case 4:
            if (!(mask & 0x10))
                break;
            call_pin_digits_remaining = 4;
            ui_cursor_offset = 4;
            call_state = 0x13;
            break;
        case 0x1c:
            if (!(mask & 0x10))
                break;
            call_pin_digits_remaining = 4;
            ui_cursor_offset = 4;
            break;
        case 0x12:
            if (!(mask & 8))
                break;
            display_class_text_line20();
            break;
        case 0xc:
            if (!(mask & 2))
                break;
            amount_print_dollars((int32_t)*(int16_t *)ent->p);
            break;
        case 0xb:
            if (!(mask & 4))
                break;
            display_format_time_digits((uint32_t *)ent->p, 0xb);
            break;
        case 0xa:
            if (!(mask & 4))
                break;
            display_format_time_digits((uint32_t *)ent->p, 0xa);
            break;
        case 0x15:
            if (!(mask & 4))
                break;
            display_format_time_digits((uint32_t *)ent->p, 0x15);
            break;
        case 0x10:
            if ((i = *ent->p % 100) < 10)
                vfd_put_char(0x20);
            else
                vfd_put_char(i / 10 + '0');
            vfd_put_char('0' + i % 10);
            break;
        case 0x19:
            if (!((*(int16_t *)ent->p) / 100)) {
                vfd_put_char(0x20);
                if (!((*(int16_t *)ent->p) / 10)) {
                    vfd_put_char(0x20);
                } else {
                    t = (*(int16_t *)ent->p) % 100 / 10;
                    vfd_put_char(t + '0');
                }
            } else {
                t = (*(int16_t *)ent->p) / 100;
                vfd_put_char(t + '0');
                t = (*(int16_t *)ent->p) % 100 / 10;
                vfd_put_char(t + '0');
            }
            t = (*(int16_t *)ent->p) % 100 % 10;
            vfd_put_char(t + '0');
            break;
        default:
            error_report(0x51);
            error_report(0x2030);
            break;
        }
    }
}

void ui_state_set_ex(uint16_t st, uint8_t b)
{
    ui_slots_reset_task13();
    ui_primary_slot_set(st, b);
    ui_slot_status_flags |= 1;
    ui_render_slots(0x1f);
}

void ui_state_set(uint16_t st)
{
    ui_state_set_ex(st, 0);
}

void display_text_line_from_tbl(uint8_t row, uint16_t v)
{
    uint8_t *line;
    uint8_t buf[40];
    uint8_t idx;
    uint8_t sel;
    idx = v & 0xff;
    if (v & 0x100) {
        line = buf;
        craft_msg_lines_copy(config_sel_tbl_index, idx, buf);
    } else {
        sel = (config_image.sig2 == 0x1f2e) ? config_sel_changed_flag : config_sel_msg_current;
        line = buf;
        if (config_image.sig2 == 0x1f2e)
            msgtab_fetch(buf, idx * 2, sel);
        else
            lang_msg_lines_fetch(sel, idx, buf);
    }
    vfd_ctrl_cmd(0x11, 0);
    if (!row) {
        vfd_set_cursor(0);
    } else {
        vfd_set_cursor(0x14);
        line += 0x14;
    }
    row = 0;
    while (row < 0x14) {
        vfd_put_char(*line++);
        row++;
    }
    ui_slot_status_flags |= 1;
}

void display_text_line_ab08_tbl(half)
uint8_t half;
{
    uint8_t *src;

    vfd_ctrl_cmd(0x11, 0);
    if (half == 0) {
        vfd_set_cursor(0);
        src = (uint8_t *)(line_records.raw + (uint16_t)ui_call_screen_tab_index * 0x39 + 0x0b);
    } else {
        vfd_set_cursor(0x14);
        src = (uint8_t *)(line_records.raw + (uint16_t)ui_call_screen_tab_index * 0x39 + 0x1f);
    }
    for (half = 0; half < 0x14; half++)
        vfd_put_char(*src++);
}

void ui_state_set_notify(uint16_t st, uint8_t b, uint16_t ticks)
{
    ui_state_set_ex(st, b);
    task_set_flags(TASK_UI, 1, ticks);
}

void ui_task_start_reset(void) { ui_slots_reset_task13(); vfd_clear_screen(); vfd_ctrl_cmd(0x17, 0); }

void ui_secondary_slot_set(uint16_t st, uint8_t bits, uint8_t b)
{
    ui_slot_init((struct ui_slot *)slot_b_p24_b.raw, st);
    ui_slot_status_flags |= bits;
    ui_slot_fill_template((struct tpl *)slot_b_p24_b.raw, b);
    task_set_flags(TASK_UI, 1, ui_secondary_slot_timeout);
}

void ui_secondary_state_set(uint16_t st, uint8_t bits, uint8_t b)
{
    ui_slots_reset_task13();
    ui_secondary_slot_set(st, bits, b);
    ui_slot_status_flags |= 2;
    ui_render_slots(0x1f);
}

void ui_state_set_clear_aux(uint8_t arg)
{
    uint8_t v = arg;
    if (ui_call_screen_flags & 2) {
        ui_task_aux_state = 0;
        task_set_flags(TASK_UI, 4, 0x7d);
    }
    ui_state_set(v);
}

int ui_task_handler(int unused)
{
    if (event_grp23.w & 3) {
        if (vfd_status_read() & 2) {
            if (++ui_task_phase_counter == 5) {
                event_flag_update(9, 1, 0);
                ui_task_phase_counter = 6;
            }
            timer_slot_start(TASK_UI, 2, 0x108, 0x1e, 0, 0);
        } else {
            timer_cancel(TASK_UI, 2, 0xc000);
            event_flag_update(9, 0, 0);
            ui_task_phase_counter = 0;
        }
    }
    if (event_grp0.b.ctl_events & 1) {
        if (ui_slot_status_flags & 2) {
            ui_slot_status_flags &= 0xfd;
            if (ui_slot_ctl_state_a.raw[0] & 1) {
                ui_slot_status_flags |= 1;
                if (ui_slot_ctl_state_a.raw[0] & 8)
                    task_signal(TASK_PERIPH_UI, 1);
                if (ui_slot_ctl_state_a.raw[0] & 0x10)
                    task_set_flags(TASK_PERIPH_UI, 4, ui_slot_task_arg_a88d);
            }
            if (ui_slot_status_flags & 4)
                task_set_flags(TASK_UI, 1, ui_menu_timeout_ticks);
            ui_render_slots(0x1f);
            return 0;
        } else if (slot_b_p24_b.raw[0] & 1) {
            ui_slot_status_flags = (ui_slot_status_flags & 0xfe) | 2;
            if (slot_b_p24_b.raw[0] & 8)
                task_signal(TASK_PERIPH_UI, 1);
            if (slot_b_p24_b.raw[0] & 0x10)
                task_set_flags(TASK_PERIPH_UI, 4, ui_slot_task_arg_a88d);
            task_set_flags(TASK_UI, 1, ui_menu_timeout_ticks);
            ui_render_slots(0x1f);
            return 0;
        } else if (ui_slot_status_flags & 1) {
            ui_task_start_reset();
            return 0;
        }
    }
    if ((event_grp0.w & 0x80) || (event_grp0.b.ctl_events & 2)) {
        ui_render_slots(0x1f);
        task_signal(TASK_CALL_STATE_EVENT, 1);
    }
    if (event_grp0.b.line_call_status_flags & 0x20)
        ui_render_slots(2);
    if (event_grp0.b.line_call_status_flags & 1) {
        ui_render_slots(4);
        call_credit_snapshot.l = cardslot_time_ref_get();
        ui_render_slots(2);
    }
    if (event_grp0.b.ctl_events & 8) {
        if (ui_task_aux_state == 1) {
            task_set_flags_cur(4, 0x7d);
            ui_render_slots(0x1f);
            ui_task_aux_state = 0;
        } else if (ui_task_aux_state == 0) {
            task_set_flags_cur(4, 0x19);
            vfd_clear_screen();
            ui_task_aux_state = 1;
        }
    }
    return 0;
}
