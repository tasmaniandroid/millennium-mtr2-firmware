/* UIDISP.C -- Display helpers and UI slot init/reset (packed nibbles, time digits, text lines).
 * Window 18, logical 5000-7A46; 21 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void tariff_period_len_query();
extern void tariff_period_charge_query();
extern uint16_t msgtab_fetch(uint8_t *dst, uint16_t row, uint16_t lang);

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
#include "UI.H"
#include "CALL.H"
#include "EEPROM.H"
#include "AUXDEV.H"
#include "CFGSEL.H"
#include "EVTFLAG.H"
#include "LRCSTATE.H"
#include "MSGQ.H"
#include "PERTXQ.H"
#include "RATTARIF.H"
#include "TMRSLOT.H"
#include "UIDISP.H"
#include "VFDDRV.H"
/* prototypes from FARFETCH.H, KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */






struct tpl;

struct ui_slot;

struct ui_slot { uint8_t flags; uint16_t state; uint8_t cmd; };

struct tpl_ent { uint8_t a; uint8_t b; uint8_t *p; };

struct tpl { uint8_t flags; uint16_t state; uint8_t cmd; struct tpl_ent s[4]; };







struct ui_element { uint8_t type; uint8_t col; void *payload; };


/* ---- functions this module calls ---- */

extern void display_put_packed_nibbles_alt(uint8_t *p);
extern void task_clear_byte6(uint16_t a, uint16_t b);
extern void task_clear_flags(uint16_t a, uint16_t b);
extern void task_set_flags_cur();
extern void task_signal();

/* ---- functions defined in this module ---- */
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

void display_put_packed_nibbles(const uint8_t *s)
{
    while (*s != 0) {
        if (*s & 0x40) put_nibble_glyph(0x10);
        put_nibble_glyph(*s & 0x0f);
        if (*s++ & 0x80) put_nibble_glyph(0x10);
    }
}

/* ---- natural boundary: the packed-nibble display output above, amounts, time digits, text lines, UI slots below.  Not split into two modules: the part above
   (88 bytes) would have fitted the 3323-byte free tail of window 15, so SLINK's next-fit would
   have placed it there; the ROM keeps it here, which one object explains without a bank break. ---- */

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
    task_clear_flags(0x13, 1);
    task_clear_flags(0x13, 2);
    task_clear_byte6(0x13, 0x21);
}

void ui_slot_b_reset(void)
{
    slot_b_p24_b.f.b = 0;
    ui_slot_b_field_clear = 0;
    ui_slot_b_flag_clear = 0;
    ui_slot_b_default_id = 0x11;
    task_clear_flags(0x13, 1);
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
        if (!(ui_call_screen_flags & 1))
            break;
        if (line_sub == 9)
            break;
        if (!(dial_pack_flags_9586 & 8) && !(rec33_table.rows[coin_class_idx][0x1b] & 1) && call_coin_route_pending)
            break;
        e->a = 9;
        e->b = 0x16;
        if (ui_dial_flag0_test()) {
            if (call_coin_route_pending)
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
    task_set_flags(0x13, 2, ticks);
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
            line = tab_7a43[config_sel_tbl_index] + i * 2 * 20;
        } else {
            if (config_image.sig2 == 0x1f2e && (ui_cardslot_flags.b.lo & 8))
                sel = config_sel_needs_advance();
            else
                sel = (config_image.sig2 == 0x1f2e) ? config_sel_changed_flag : config_sel_msg_current;
            msgtab_fetch(buf, i * 2, sel);
            line = buf;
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
            display_put_packed_nibbles_alt(ent->p);
            break;
        case 4:
            if (!(mask & 0x10))
                break;
            call_pin_digits_remaining = 4;
            ui_cursor_offset = 4;
            call_state = 0x13;
            break;
        case 0x12:
            if (!(mask & 8))
                break;
            display_class_text_line20();
            break;
        case 0xc:
            if (!(mask & 2))
                break;
            amount_print_dollars(*(uint32_t *)ent->p);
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
        line = tab_7a43[config_sel_tbl_index] + (v & 0xff) * 2 * 20;
    } else {
        sel = (config_image.sig2 == 0x1f2e) ? config_sel_changed_flag : config_sel_msg_current;
        msgtab_fetch(buf, idx * 2, sel);
        line = buf;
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
    task_set_flags(0x13, 1, ticks);
}

void ui_task_start_reset(void) { ui_slots_reset_task13(); vfd_clear_screen(); vfd_ctrl_cmd(0x17, 0); }

void ui_secondary_slot_set(uint16_t st, uint8_t bits, uint8_t b)
{
    ui_slot_init((struct ui_slot *)slot_b_p24_b.raw, st);
    ui_slot_status_flags |= bits;
    ui_slot_fill_template((struct tpl *)slot_b_p24_b.raw, b);
    task_set_flags(0x13, 1, ui_secondary_slot_timeout);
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
        task_set_flags(0x13, 4, 0x7d);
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
            timer_slot_start(0x13, 2, 0x108, 0x1e, 0, 0);
        } else {
            timer_cancel(0x13, 2, 0xc000);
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
                    task_signal(0x14, 1);
                if (ui_slot_ctl_state_a.raw[0] & 0x10)
                    task_set_flags(0x14, 4, ui_slot_task_arg_a88d);
            }
            if (ui_slot_status_flags & 4)
                task_set_flags(0x13, 1, ui_menu_timeout_ticks);
            ui_render_slots(0x1f);
            return 0;
        } else if (slot_b_p24_b.raw[0] & 1) {
            ui_slot_status_flags = (ui_slot_status_flags & 0xfe) | 2;
            if (slot_b_p24_b.raw[0] & 8)
                task_signal(0x14, 1);
            if (slot_b_p24_b.raw[0] & 0x10)
                task_set_flags(0x14, 4, ui_slot_task_arg_a88d);
            task_set_flags(0x13, 1, ui_menu_timeout_ticks);
            ui_render_slots(0x1f);
            return 0;
        } else if (ui_slot_status_flags & 1) {
            ui_task_start_reset();
            return 0;
        }
    }
    if ((event_grp0.w & 0x80) || (event_grp0.b.ctl_events & 2)) {
        ui_render_slots(0x1f);
        task_signal(0x26, 1);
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

/* ui_msg_en_62d1 @ 18:62d1-6e89: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const char ui_msg_en_62d1[75][40] = {
    "Enter PIN:     \270\270\270\270\270\267=FIX,*=SAVE,#=STOP ",
    "Please use key now  & open the terminal ",
    "  Maintenance mode  *   Please wait    *",
    "Enter op code:   \270\270\270\267=FIX,*=SAVE,#=STOP ",
    "Not a valid opcode        Try again     ",
    "Last code not saved Maximum of 8 codes  ",
    "Use *=MENU,#=INSTALLor dial item number ",
    "Not installed       Use # to INSTALL    ",
    "Menu selection:  \270\270\270\267 = FIX             ",
    "Not a valid menu    item. Try again     ",
    "C.O.  line check    Go offhook          ",
    "Checking C.O.       connection          ",
    "Go back onhook                          ",
    "   \270\270\270-\270\270\270-\270\270\270\270     Enter line tel. num ",
    "   XXX-XXX-XXXX      Use \267= FIX, *= SAVE",
    "                      Enter ALL digits  ",
    "   \270\270\270\270\270\270\270\270\270\270       Enter serial number ",
    "                    Enter NCC tel.number",
    "Answer detect check Go offhook          ",
    "Checking answer     detection           ",
    "Press * to start NCC     download       ",
    "*   Please wait    *                    ",
    "                    Fix Number\077  *=Y,#=N",
    "Download in progress*   Please wait    *",
    "Go offhook,press allbuttons, then onhook",
    "Card reader problem Check for blockage  ",
    "Sensor error. Try   cleaning or replace ",
    "Clean and try again May need replacement",
    "Install is complete  close terminal now ",
    "227.Check cardreaderUse 1= DO IT, *=NEXT",
    "546. Check C.O. lineUse 1= DO IT, *=NEXT",
    "347. Check display  Use 1= DO IT, *=NEXT",
    "539. Check dialpad  Use 1= DO IT, *=NEXT",
    "225.Make/Answer callUse 1= DO IT, *=NEXT",
    "835.Show tel. numberUse 1= DO IT, *=NEXT",
    "                    To continue, press *",
    "622. Show NCC numberUse 1= DO IT, *=NEXT",
    "673. Enter op codes Use 1= DO IT, *=NEXT",
    "369. Force download Use 1= DO IT, *=NEXT",
    "732. Call records   Use 1= DO IT, *=NEXT",
    "Call records presentPress * for NCC call",
    "No call records     To continue, press *",
    "688. Out of service Use 1= DO IT, *=NEXT",
    "Press 1=card reader 2=coin, 3=whole set ",
    "Message activated   Op code sent to NCC ",
    "274. VFD brightness Use 1= DO IT, *=NEXT",
    "Choose level: 1=100%2 = 75%, 3 = 50%    ",
    "636. Check memory   Use 1= DO IT, *=NEXT",
    "Completed:          To continue, press *",
    "Failed:             Press * to try again",
    "349. Fix tel. numberUse 1= DO IT, #=BACK",
    "                    Go onhook when done ",
    "Deposit a           calibration coin    ",
    "Deposit a coin      to test escrow unit ",
    "264. Check coin unitUse 1= DO IT, *=NEXT",
    "Not a valid PIN     Access denied       ",
    "Memory errors       Attempting reboot   ",
    "737. Fix string     Use 1= DO IT, #=BACK",
    "                     Use \267= FIX, *= SAVE",
    "362. Fix NCC number Use 1= DO IT, #=BACK",
    "                    Enter predial string",
    "728.Check Smart CardUse 1= DO IT, *=NEXT",
    "  Please insert a        smart card     ",
    "Insert a smart card  to start the test  ",
    "Smard Card Test OkayTo continue, press *",
    "Smart Card Test FailTo continue, press *",
    "DO CDR UPLOAD       #-YES *-NO          ",
    "CDRs UPLOADING      PLEASE WAIT         ",
    "267.Answer DetectionUse 1= DO IT, *=NEXT",
    "324. Output debug   Use 1= DO IT, #=BACK",
    "738. Fix AMP        Use 1= DO IT, #=BACK",
    "                    Enter AMP string    ",
    "*   Please wait    *   Testing refund   ",
    "*   Please wait    * Testing collection ",
    "398. F/W Version    Use 1= DO IT, *=NEXT",
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* ui_msg_fr_6e89 @ 18:6e89-7a41: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const char ui_msg_fr_6e89[75][40] = {
    "Entrez NIP :   \270\270\270\270\270CORR:\267, SAUV:*,FIN:#",
    "Ouvrir le terminal  \241 l'aide de la cl\246  ",
    "* Mode maintenance *     Patientez      ",
    "Entrez code op:  \270\270\270CORR:\267, SAUV:*,FIN:#",
    "Code d'op\246ration nonvalide. Recommenc\246z ",
    "Dernier code non    enregistr\246. Max:8   ",
    "MENU:*, MISE SERV:# ou no option au menu",
    "Pas pr\247t pour mise  serv. Appuyez sur # ",
    "Option choisie:  \270\270\270Pour corriger :\267    ",
    "Option choisie non  valide. Recommencez ",
    "V\246rif racc au       central. D\246crochez  ",
    "V\246rif raccordement  au central en cours ",
    "Raccrochez                              ",
    "   \270\270\270-\270\270\270-\270\270\270\270     Entrez no du t\246l    ",
    "   XXX-XXX-XXXX     CORR: \267      SAUV: *",
    "                    Entrez TOUS chiffres",
    "   \270\270\270\270\270\270\270\270\270\270       Entrez no de s\246rie  ",
    "                    Entrez no du CCR    ",
    "V\246rif superv d\246croch     D\246crochez      ",
    "V\246rification superv d\246crochage en cours ",
    "T\246l\246chargement      depuis le CCR: *    ",
    "*    Patientez     *                    ",
    "                    Correction\077 O:*,N:# ",
    "T\246l\246chargement en   cours.     Patientez",
    "D\246crochez,app toutestouches, raccrochez ",
    "Anomalie du lecteur de cartes. Blocage\077 ",
    "Anomalie d\246tecteur  Nettoyez ou rempl   ",
    "Nettoyez et v\246rifiezRempl n\246cessaire\077   ",
    "Pr\247t pour mise serv Refermez le terminal",
    "227V\246rif lect cartesEx\246c:1,Option suiv:*",
    "546.V\246rif racc centrEx\246c:1,Option suiv:*",
    "347. V\246rif affichageEx\246c:1,Option suiv:*",
    "539. V\246rif clavier  Ex\246c:1,Option suiv:*",
    "225.Mode d\246p-arriv\246eEx\246c:1,Option suiv:*",
    "835. Affich no t\246l  Ex\246c:1,Option suiv:*",
    "                    Pour continuer: *   ",
    "622. Aff no du CCR  Ex\246c:1,Option suiv:*",
    "673. Entr\246e codes opEx\246c:1,Option suiv:*",
    "369. T\246l\246chargement Ex\246c:1,Option suiv:*",
    "732.Donn\246es communicEx\246c:1,Option suiv:*",
    "Donn\246es communic:OUIPour appeler CCR: * ",
    "Donn\246es communic:NONPour continuer: *   ",
    "688. Mise hors serv Ex\246c:1,Option suiv:*",
    "Lect cartes:1,Disp \241monnaie:2,Appareil:3",
    "Commande re\254ue      Code op transmis CCR",
    "274.Luminosit\246 \246cranEx\246c:1,Option suiv:*",
    "Choisir niveau:     100%:1 75%:2 50%:3  ",
    "636. V\246rif m\246moire  Ex\246c:1,Option suiv:*",
    "Commande ex\246cut\246e-  Pour continuer: *   ",
    "Commande non ex\246c-  Pour recommencer: * ",
    "349. Corr  no t\246l   Ex\246c:1,Option pr\246c:#",
    "                    Raccroch apr\245s v\246rif",
    "Mettre une          pi\245ce calibr\246e      ",
    "Mettre une          pi\245ce de monnaie    ",
    "264.Disp \241 monnaie  Ex\246c:1,Option suiv:*",
    "NIP non valide      Acces interdit      ",
    "Anomalie m\246moire    R\246initialis en cours",
    "737. Fix string     Use 1= DO IT, #=BACK",
    "                    CORR: \267      SAUV: *",
    "362. Fix NCC number Use 1= DO IT, #=BACK",
    "                    Enter predial string",
    "728.Check Smart CardUse 1= DO IT, *=NEXT",
    "  Please insert a        smart card     ",
    "Insert a smart card  to start the test  ",
    "Smard Card Test OkayTo continue, press *",
    "Smart Card Test FailTo continue, press *",
    "DO CDR UPLOAD       #-YES *-NO          ",
    "CDRs UPLOADING      PLEASE WAIT         ",
    "267. Superv d\246croch Ex\246c:1,Option suiv:*",
    "324. Output debug   Ex\246c:1,Option pr\246c:#",
    "738.  Changer le PMAEx\246c:1,Option suiv:*",
    "                       Entrez le PMA    ",
    "V\246rif. remboursement     Patientez      ",
    " V\246rif. collection       Patientez      ",
    "398. Ver. de Micro  Ex\246c:1,Option suiv:*",
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* ui_msg_fr_tail_7a41 @ 18:7a41-7a43: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const char ui_msg_fr_tail_7a41[2] = "K";
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* tab_7a43 @ 18:7a43-7a47: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
uint8_t *tab_7a43[2] = { (uint8_t *)ui_msg_en_62d1, (uint8_t *)ui_msg_fr_6e89 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)
