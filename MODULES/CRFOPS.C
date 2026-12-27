/* CRFOPS.C -- Craft op-codes: digit entry, number write/show, line/display/dialpad/answer checks, op run. ROM object (pinned, one object); mixed by the original, not split.
 * 31 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
struct ring;
extern void msgq_init_buf_set_cursor(uint8_t a);
extern void display_text_line_from_tbl();
extern uint16_t ring_poll_pending_flush(struct ring *r);
extern uint8_t nibble_append_bounded();
extern void ui_msg_request(uint8_t id, uint16_t word);
extern void alarm_show_entry();
extern uint8_t alarm_log_next();
extern uint8_t alarm_log_prev();
extern uint8_t alarm_log_first();
extern void alarm_list_open();
extern void cdr_summary_by_req();

#include "TIMERREQ.H"
#include "BUFPOOL.H"
#include "NCCRING.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "CFGTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "ALMLOG.H"
#include "CDRSUM.H"
#include "CRFMENU.H"
#include "CRFOPS.H"
#include "DIGPACK.H"
#include "EEPCFGRW.H"
#include "EVTFLAG.H"
#include "RNGREC.H"
#include "TMRSLOT.H"
#include "UIDISP.H"
#include "VFDDRV.H"

#include <STRING.H>

/* prototypes from DLAHAND.H, ERRCTR.H, HWBOOT.H, KIPC.H, KSCHED.H, PERTXQ.H, RATMSG.H, SIONCC1.H, UISLOT.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern uint8_t hw_input_sense(uint8_t sel);
extern void nibble_array_put_next(uint8_t *buf, uint8_t *idx, uint8_t nib);

struct rs_rec {
    uint8_t flags;
    uint16_t m1;
    uint16_t m3;
    uint16_t m5;
    uint16_t m7;
    uint16_t m9;
    uint8_t (*fn)(void);
};

/* ---- functions this module calls ---- */

extern void context_push();
extern uint8_t crc16_table_calc();
extern void dla_handoff_try_complete();
extern void error_counters_clear();
extern void error_report();
extern uint8_t get_install_mode(void);
extern void  periph_rx_frame_handle();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void task_clear_flags4_locked();
extern void task_set_flag40();
extern void task_set_flags();
extern void task_signal();

/* ---- functions defined in this module ---- */
uint8_t craft_digit_entry_handler(uint8_t ev, uint8_t digit, uint8_t n, int mode, uint16_t p, uint8_t *out);
void craft_digit_entry_prompt(uint8_t a, uint8_t b, uint8_t c, uint16_t d, uint8_t e);
uint8_t craft_op_check_co_line(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_op_answer_detection(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_op_check_display(uint8_t op, uint8_t key, uint8_t *out);
void craft_vfd_put_bytes(uint8_t *buf, uint8_t len);
uint8_t craft_op_check_dialpad(uint8_t op, uint8_t key, uint8_t *out);
void emit_digit_char_dash_fmt();
uint8_t install_wizard_digit_entry(uint8_t ev, uint8_t key, uint8_t n, uint8_t mode, uint16_t id, uint8_t p3, uint8_t *out);
uint8_t craft_tel_number_write(uint8_t a, uint8_t b, uint16_t p);
uint8_t craft_amp_number_write(uint8_t a, uint8_t b, uint16_t p);
uint8_t craft_string_write(uint8_t a, uint8_t b, uint16_t p);
uint8_t craft_serial_number_write(uint8_t a, uint8_t b, uint8_t *c);
uint8_t craft_ncc_number_write(uint8_t a, uint8_t b, uint8_t *c);
void craft_tel_number_show(uint8_t a, uint8_t b, uint8_t *c);
void craft_ncc_number_show(uint8_t a, uint8_t b, uint8_t *c);
void craft_amp_number_show(uint8_t a, uint8_t b, uint8_t *c);
void craft_string_show(uint8_t a, uint8_t b, uint8_t *c);
void craft_op_run_shared_finish(uint8_t *p);
uint8_t craft_op_run_shared(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_op_vfd_brightness(uint8_t op, uint8_t key);
uint8_t craft_op_out_of_service(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_install_complete(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_op_check_memory(uint8_t op, uint8_t key, uint8_t *out);
void craft_fw_version_show(void);
uint8_t craft_op_fw_version(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_op_output_debug(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_op_show_alarms(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_op_cash_box_amount(uint8_t op, uint8_t key, uint8_t *out);
void craft_cdr_pending_call_start(void);
void craft_shared_op_restart_wait(void);

uint8_t craft_digit_entry_handler(uint8_t ev, uint8_t digit, uint8_t n, int mode, uint16_t p, uint8_t *out)
{
    uint8_t x = 0x0e;
    uint8_t r = 0;
    switch (ev) {
    case 0:
        craft_display_index = 0;
        vfd_set_cursor(3);
        switch ((uint8_t)mode) {
        case 3:
            if (craft_ncc_number_msg_code == 0x26e || config_image.sig2 != 0x1f2e) {
                msgq_init_buf_set_cursor(0);
            } else if (craft_ncc_number_msg_code == 0x2e1) {
                msgq_init_buf_set_cursor(6);
            } else {
                msgq_init_buf_set_cursor(0);
            }
            x = 0;
            break;
        case 5:
            craft_display_index = 1;
        case 4:
            vfd_set_cursor(0);
            break;
        case 6:
            vfd_set_cursor((uint8_t)(0x14 - n));
            vfd_put_int_base(p, 0x10, n);
            return 0;
        }
        for (;;) {
            if (n != 0 && craft_display_index == n) break;
            digit = *(uint8_t *)p;
            if (!(craft_display_index & 1)) {
                digit = digit >> 4;
            } else {
                digit = digit & 0x0f;
                p++;
            }
            if (digit == x) break;
            craft_display_index++;
            switch ((uint8_t)mode) {
            case 2:
                if (craft_display_index == 4 || craft_display_index == 7)
                    vfd_put_char(0x2d);
            case 1:
            case 4:
                vfd_put_char(digit + 0x30);
                break;
            case 3:
                if (digit == 10) digit = 0;
                vfd_put_char(digit + 0x30);
                break;
            case 5:
                if (digit >= 10) return 0;
                vfd_put_char(digit + 0x30);
                break;
            }
        }
        break;
    case 1:
        switch (digit) {
        case 0x36:
            timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
            *out = 1;
            r = 1;
            break;
        case 0x5a:
            *out = 1;
            break;
        }
        break;
    }
    return r;
}

void craft_digit_entry_prompt(uint8_t a, uint8_t b, uint8_t c, uint16_t d, uint8_t e)
{
    uint8_t v;
    if (a == 0)
        call_state_post(e ? 0x131 : 0x130);   /* the menu message post */
    craft_digit_entry_handler(a, b, c, 6, (void *)d, (uint16_t)&v);   /* stub 5000 = craft_digit_entry_handler in 0f window */
}

uint8_t craft_op_check_co_line(uint8_t op, uint8_t key, uint8_t *out)
{
    uint16_t d;
    uint8_t ret = 0;
    switch (op) {
    case 0:
        if (!craft_session_active) {
            craft_op_step = 2;
            call_state_post(0x10a);
        } else {
            call_state_post(0x10b);
            craft_test_mode = 1;
            context_push(TASK_CRAFT_TEST, 0x8000, 0);
            craft_op_step = 3;
            craft_op_answer_flags.b.craft_op_status_flags |= 0x11;
            task11_clear_lo4_flags(0xf);
        }
        break;
    default:
        if (op == 1) {
            if (key == 0x38)
                *out = 1;
        }
        switch (craft_op_step) {
        case 4:
        case 5:
            if (op == 1) {
                if (key == 0x36) {
                    timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
                    if (!craft_session_active) {
                        if ((*(menu_cur_raw.p + 1 + 1) & 2) && craft_op_step == 5) {
                            craft_op_check_co_line(0, 0, 0);
                            break;
                        }
                        ret = 1;
                        break;
                    } else {
                        call_state_post(0x10c);
                        if ((*(menu_cur_raw.p + 1 + 1) & 2) && craft_op_step == 5)
                            craft_op_step = 7;
                        else
                            craft_op_step = 6;
                    }
                }
            }
            break;
        case 2:
            if (op == 1) {
                if (key == 0x62) {
                    timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
                    call_state_post(0x10b);
                    craft_test_mode = 1;
                    context_push(TASK_CRAFT_TEST, 0x8000, 0);
                    craft_op_step = 3;
                    craft_op_answer_flags.b.craft_op_status_flags |= 0x11;
                    task11_clear_lo4_flags(0xf);
                }
            }
            break;
        case 3:
            if (op == 1) {
                timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
                context_push(TASK_CRAFT_TEST, 0x4000, key);
                break;
            }
            if (op == 3) {
                if (key & 0x20) {
                    d = 0x41;
                    craft_op_step = 5;
                } else if (key & 0x40) {
                    d = 0x42;
                    craft_op_step = 5;
                } else if (key & 0x10) {
                    d = 0;
                    craft_op_step = 4;
                } else {
                    break;
                }
                craft_digit_entry_prompt(0, 0, 2, d, craft_op_step - 4);
                craft_op_answer_flags.b.craft_op_status_flags &= 0xef;
            }
            break;
        case 6:
            if (!craft_session_active || key == 0x60)
                ret = 1;
            break;
        case 7:
            craft_op_check_co_line(0, 0, 0);
            break;
        }
        break;
    }
    return ret;
}

uint8_t craft_op_answer_detection(uint8_t op, uint8_t key, uint8_t *out)
{
    uint16_t d;
    switch (op) {
    case 0:
        if (!craft_session_active) {
            craft_op_step = 2;
            call_state_post(0x112);
        } else {
            call_state_post(0x113);
            craft_test_mode = 2;
            task_signal(TASK_CRAFT_TEST, 0x8000);
            craft_op_step = 3;
            craft_op_answer_flags.b.craft_op_status_flags |= 0x11;
            task11_clear_lo4_flags(0xf);
        }
        break;
    case 1:
    case 3:
        if (op == 1) {
            if (key == 0x38)
                *out = 1;
        }
        switch (craft_op_step) {
        case 4:
        case 5:
            if (op == 1) {
                if (key == 0x36) {
                    timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
                    if (craft_op_step != 4 && craft_op_state_code == 0x3e9)
                        goto l_case2;
                    if (!craft_session_active) {
                        if ((*(menu_cur_raw.p + 1 + 1) & 2) && craft_op_step == 5) {
                            craft_op_answer_detection(0, 0, 0);
                            break;
                        }
                        craft_op_answer_flags.b.craft_op_status_flags |= 0x40;
                        return 1;
                    } else {
                        call_state_post(0x10c);
                        if ((*(menu_cur_raw.p + 1 + 1) & 2) && craft_op_step == 5)
                            craft_op_step = 7;
                        else
                            craft_op_step = 6;
                    }
                }
            }
            break;
        case 2:
l_case2:
            if (craft_session_active) {
                timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
                call_state_post(0x113);
                craft_test_mode = 2;
                task_signal(TASK_CRAFT_TEST, 0x8000);
                craft_op_step = 3;
                craft_op_answer_flags.b.craft_op_status_flags |= 0x11;
                task11_clear_lo4_flags(0xf);
            }
            break;
        case 3:
            if (op == 1) {
                timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
                context_push(TASK_CRAFT_TEST, 0x4000, key);
                break;
            }
            if (op == 3) {
                if (key & 0x20) {
                    d = 0x51;
                    craft_op_step = 5;
                } else if (key & 0x10) {
                    d = 0;
                    craft_op_step = 4;
                } else {
                    break;
                }
                craft_digit_entry_prompt(0, 0, 2, d, craft_op_step - 4);
                craft_op_answer_flags.b.craft_op_status_flags &= 0xef;
            }
            break;
        case 6:
            if (craft_session_active != 1) {
                craft_op_answer_flags.b.craft_op_status_flags |= 0x40;
                return 1;
            }
            break;
        case 7:
            craft_op_answer_detection(0, 0, 0);
            break;
        }
        break;
    }
    return 0;
}

uint8_t craft_op_check_display(uint8_t op, uint8_t key, uint8_t *out)
{
    uint8_t ret = 0;
    switch (op) {
    case 0:
        vfd_clear_screen();
        craft_display_copy = craft_display_src;
        craft_display_index = 0;
        while (craft_display_index < 0x28) {
            vfd_put_char(0xb8);
            craft_display_index++;
        }
        task_set_flags(TASK_MENU, 1, 0x1f4);
        craft_op_step = 2;
        break;
    case 2:
        switch (craft_op_step) {
        case 2:
            vfd_clear_screen();
            task_set_flags(TASK_MENU, 1, 0x64);
            craft_display_index = 0;
            craft_op_step++;
            break;
        case 3:
            vfd_set_cursor(craft_display_index);
            vfd_put_char(0xb8);
            task_set_flags(TASK_MENU, 1, 0x32);
            craft_op_step++;
            break;
        case 4:
            vfd_set_cursor(craft_display_index);
            vfd_put_char(0x20);
            if (++craft_display_index == 0x28) {
                ret = 1;
            } else {
                task_set_flags(TASK_MENU, 1, 0xc);
                craft_op_step = 3;
            }
            break;
        }
    case 1:
        if (key == 0x5a)
            *out = 1;
        break;
    }
    return ret;
}

void craft_vfd_put_bytes(uint8_t *buf, uint8_t len)
{
    uint8_t i;
    for (i = 0; i < len; i++)
        vfd_put_char(buf[i]);   /* via its veneer: portable across the 0e/0f overlap */
}

uint8_t craft_op_check_dialpad(uint8_t op, uint8_t key, uint8_t *out)
{
    uint8_t ret = 0;
    switch (op) {
    case 0:
        if (!craft_session_active) {
            craft_op_step = 3;
        } else {
            call_state_post(0x133);
            vfd_set_cursor(0);
            vfd_ctrl_cmd(0x15, 0);
            craft_op_step = 2;
        }
        break;
    case 1:
        switch (craft_op_step) {
        case 3:
            if (key == 0x62) {
                timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
                call_state_post(0x133);
                vfd_set_cursor(0);
                vfd_ctrl_cmd(0x15, 0);
                craft_op_step = 2;
            }
            break;
        case 2:
            timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
            switch (key) {
            case 0x34:
                key = 0x20;
            case 0x22: case 0x24: case 0x26: case 0x28: case 0x2a:
            case 0x2c: case 0x2e: case 0x30: case 0x32:
                key = ((uint8_t)(key - 0x20) >> 1) + 0x30;
                break;
            case 0x20:
                key = 0x38;
            case 0x3a: case 0x3c: case 0x3e:
                key = ((uint8_t)(key - 0x38) >> 1) + 0x41;
                break;
            case 0x52:
                key = 0x3e;
            case 0x40: case 0x42: case 0x44: case 0x46: case 0x48:
            case 0x4a: case 0x4c: case 0x4e: case 0x50:
                vfd_put_char(0x41);
                key = ((uint8_t)(key - 0x3e) >> 1) + 0x30;
                break;
            case 0x54:
            case 0x56:
                vfd_put_char(0x56);
                key = (key == 0x54) ? 0x2d : 0x2b;
                break;
            case 0x36:
                key = 0x2a;
                break;
            case 0x38:
                key = 0x23;
                break;
            case 0x58:
                key = 0xb7;
                break;
            case 0x5a:
                if (!craft_session_active)
                    key = 0;
                else
                    key = 0x4c;
                break;
            case 0x60:
                ret = 1;
            default:
                key = 0;
                break;
            }
            if (key != 0 && key != 0x60) {
                *out = 1;
                vfd_put_char(key);
            }
            break;
        }
        break;
    }
    return ret;
}

void emit_digit_char_dash_fmt(d, sel, lim)
uint8_t d;
uint8_t sel;
uint8_t lim;
{
    if (craft_op_step != 3) {
        vfd_col_save();
        display_text_line_from_tbl(1, 0x010e);
        vfd_col_restore();
        craft_op_step = 3;
    }
    if (craft_display_index >= lim)
        return;
    d = (d + 0xe0) >> 1;
    nibble_array_put_next(call_dial_number_buf, &craft_display_index, d);
    switch (sel) {
    case 2:
        if (craft_display_index == 4 || craft_display_index == 7)
            vfd_put_char('-');
    case 1:
        vfd_put_char(d + '0');
        break;
    case 3:
        if (d == 10)
            d = 0;
        vfd_put_char(d + '0');
        break;
    }
}

uint8_t install_wizard_digit_entry(uint8_t ev, uint8_t key, uint8_t n, uint8_t mode, uint16_t id, uint8_t p3, uint8_t *out)
{
    uint8_t r = 0;
    uint8_t f = 0;
    if (id == 0x10d || id == 0x110) f = 1;
    switch (ev) {
    case 0:
        if (mode == 3) {
            memset(call_dial_number_buf, 0, 10);
            if (config_image.sig2 == 0x1f2e) msgq_init_buf_set_cursor(0);
            else msgq_init_buf_set_cursor(0);
        }
        call_state_post(id);
        vfd_set_cursor(p3);
        craft_display_index = 0;
        craft_op_step = 2;
        break;
    case 1:
        timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
        switch (key) {
        case 0x34:
            if (mode == 2 && craft_display_index == 0) return 0;
            if (mode != 3) key = 0x20;
            emit_digit_char_dash_fmt(key, mode, n);
            install_wizard_digit_flag = 0;
            break;
        case 0x22:
            if (install_wizard_digit_flag == 1) {
                emit_digit_char_dash_fmt(0x36, mode, n);
                install_wizard_digit_flag = 0;
                break;
            }
            if (mode == 2 && craft_display_index == 0) return 0;
        case 0x24:
            if (install_wizard_digit_flag == 1) {
                emit_digit_char_dash_fmt(0x38, mode, n);
                install_wizard_digit_flag = 0;
                break;
            }
        case 0x26:
            if (install_wizard_digit_flag == 1) {
                emit_digit_char_dash_fmt(0x3a, mode, n);
                install_wizard_digit_flag = 0;
                break;
            }
        case 0x28:
            if (install_wizard_digit_flag == 1) {
                emit_digit_char_dash_fmt(0x3c, mode, n);
                install_wizard_digit_flag = 0;
                break;
            }
        case 0x2a:
            if (install_wizard_digit_flag == 1) {
                emit_digit_char_dash_fmt(0x3e, mode, n);
                install_wizard_digit_flag = 0;
                break;
            }
        case 0x2c:
        case 0x2e:
        case 0x30:
        case 0x32:
            emit_digit_char_dash_fmt(key, mode, n);
            install_wizard_digit_flag = 0;
            break;
        case 0x36:
            *out = 1;
            if (install_wizard_digit_flag == 1) {
                emit_digit_char_dash_fmt(0x36, mode, n);
                install_wizard_digit_flag = 0;
                break;
            }
            if (mode != 3) {
                if (craft_display_index == n) return 1;
            } else if (mode == 3 && (id != 0x111 || craft_display_index != 0)) return 1;
            vfd_col_save();
            display_text_line_from_tbl(1, 0x10f);
            vfd_col_restore();
            craft_op_step = 4;
            break;
        case 0x38:
            if (install_wizard_digit_flag == 1) {
                emit_digit_char_dash_fmt(0x38, mode, n);
                install_wizard_digit_flag = 0;
            }
            break;
        case 0x58:
            if (mode == 3) {
                memset(call_dial_number_buf, 0, 10);
                if (config_image.sig2 == 0x1f2e) msgq_init_buf_set_cursor(0);
                else msgq_init_buf_set_cursor(0);
            }
            call_state_post(id);
            vfd_set_cursor(p3);
            craft_display_index = 0;
            craft_op_step = 2;
            *out = 1;
            install_wizard_digit_flag = 0;
            break;
        case 0x5a:
            *out = 1;
            if (f == 0) install_wizard_digit_flag = (install_wizard_digit_flag == 0);
            else install_wizard_digit_flag = 0;
            break;
        }
        break;
    }
    return r;
}

uint8_t craft_tel_number_write(uint8_t a, uint8_t b, uint16_t p)
{
    if (!install_wizard_digit_entry(a, b, 10, 2, 0x10d, 3, p))
        return 0;
    memcpy(craft_tel_number_rec.raw, call_dial_number_buf, 5);
    if (crc16_table_calc(0x30, ram_u8_b2a2, ram_u8_b2a0))
        error_report(0x0d97);
    if (!config_block_rw(craft_tel_number_rec.raw, 0x24, 5))
        term_fault_word_b.b.craft_change_flags |= 0x800;
    return 1;
}

uint8_t craft_amp_number_write(uint8_t a, uint8_t b, uint16_t p)
{
    if (!install_wizard_digit_entry(a, b, 12, 3, 0x147, 0, p))
        return 0;
    memcpy(dial_prefix_c_packed, call_dial_number_buf, 6);
    if (crc16_table_calc(0x25, route_entry_pool.raw + 683 /* route_entry_pool+683 */, route_entry_pool.raw + 681 /* route_entry_pool+681 */))
        error_report(0x0d97);
    if (!config_block_rw(dial_prefix_c_packed, 0x80, 6))
        term_fault_word_b.b.craft_change_flags |= 0x800;
    return 1;
}

uint8_t craft_string_write(uint8_t a, uint8_t b, uint16_t p)
{
    if (!install_wizard_digit_entry(a, b, 8, 3, 0x13c, 6, p)) return 0;
    memcpy(dial_prefix_b_packed, call_dial_number_buf, 4);
    memcpy(dial_prefix_a_packed, call_dial_number_buf, 4);
    if (crc16_table_calc(0x25, route_entry_pool.raw + 683 /* route_entry_pool+683 */, route_entry_pool.raw + 681 /* route_entry_pool+681 */)) error_report(0xd97);
    if (!config_block_rw(dial_prefix_a_packed, 0x1a, 8)) term_fault_word_b.b.craft_change_flags |= 0x800;
    return 1;
}

uint8_t craft_serial_number_write(uint8_t a, uint8_t b, uint8_t *c)
{
    if (!install_wizard_digit_entry(a, b, 0xa, 1, 0x110, 3, c))
        return 0;
    memcpy(msg_record_bytes_a0c6, call_dial_number_buf, 5);
    if (crc16_table_calc(6, ram_u8_a0c5, ram_u8_a0c3))
        error_report(0xd97);
    if (!config_block_rw(msg_record_bytes_a0c6, 0x11, 5))
        term_fault_word_b.b.craft_change_flags |= 0x800;
    return 1;
}

uint8_t craft_ncc_number_write(uint8_t a, uint8_t b, uint8_t *c)
{
    uint8_t n;
    if (config_image.sig2 == 0x1f2e)
        n = 0x14;
    else
        n = 0x14;
    if (!install_wizard_digit_entry(a, b, n, 3, 0x111, 0, c))
        return 0;
    if (craft_display_index & 1)
        nibble_array_put_next(call_dial_number_buf, &craft_display_index, 0);
    memcpy(craft_ncc_num1_head, call_dial_number_buf, 10);
    memcpy(craft_ncc_num2_head, call_dial_number_buf, 10);
    if (crc16_table_calc(0x30, ram_u8_b2a2, ram_u8_b2a0))
        error_report(0xd97);
    if (!config_block_rw(craft_ncc_num1_head, 4, 6))
        term_fault_word_b.b.craft_change_flags |= 0x800;
    if (!config_block_rw(craft_ncc_num1_tail, 0x86, 4))
        term_fault_word_b.b.craft_change_flags |= 0x800;
    if (!config_block_rw(craft_ncc_num2_head, 0xa, 6))
        term_fault_word_b.b.craft_change_flags |= 0x800;
    if (!config_block_rw(craft_ncc_num2_tail, 0x8a, 4))
        term_fault_word_b.b.craft_change_flags |= 0x800;
    return 1;
}

void craft_tel_number_show(uint8_t a, uint8_t b, uint8_t *c)
{
    craft_digit_entry_handler(a, b, 10, 2, craft_tel_number_rec.raw, (uint16_t)(uintptr_t)c);   /* 0x5000=craft_digit_entry_handler in 0f window; literal keeps bytes portable across the 0e/0f/10 overlap */
}

void craft_ncc_number_show(uint8_t a, uint8_t b, uint8_t *c)
{
    uint8_t buf[15];
    buf[0] = 0x14;
    memset(&buf[1], 0, 14);
    if (ncc_busy_flag_970b) {
        if (craft_ncc_number_msg_code == 0x26e) {
            if (dial_select_flags & 9) {
                nibble_append_bounded(&buf[1], 0x1c, dial_prefix_b_packed, 8, 0);
                buf[0] = 0x1c;
            }
        }
        nibble_append_bounded(&buf[1], 0x1c, craft_ncc_num2_head, 0x14, 0);
    } else if (config_image.sig2 == 0x1f2e) {
        if (craft_ncc_number_msg_code == 0x26e) {
            if (dial_select_flags & 9) {
                nibble_append_bounded(&buf[1], 0x1c, dial_prefix_a_packed, 8, 0);
                buf[0] = 0x1c;
            }
        }
        nibble_append_bounded(&buf[1], 0x1c, craft_ncc_num1_head, 0x14, 0);
    } else {
        nibble_append_bounded(&buf[1], 0x1c, call_dial_number_buf, 0x14, 0);
        buf[0] = 0x14;
    }
    craft_digit_entry_handler(a, b, buf[0], 3, &buf[1], c);
}

void craft_amp_number_show(uint8_t a, uint8_t b, uint8_t *c)
{
    craft_digit_entry_handler(a, b, 12, 3, dial_prefix_c_packed, (uint16_t)(uintptr_t)c);   /* stub 5000=craft_digit_entry_handler in 0f window; portable literal across 0e/0f/10 overlap */
}

void craft_string_show(uint8_t a, uint8_t b, uint8_t *c)
{
    if (ncc_busy_flag_970b)
        craft_digit_entry_handler(a, b, 8, 3, dial_prefix_b_packed, (uint16_t)(uintptr_t)c);   /* portable literal (=craft_digit_entry_handler) */
    else
        craft_digit_entry_handler(a, b, 8, 3, dial_prefix_a_packed, (uint16_t)(uintptr_t)c);
}

void craft_op_run_shared_finish(uint8_t *p)
{
    timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
    ncc_dla_state_flags.b.craft_call_mode_flags |= 0x40;
    if (*p & 1)
        craft_status_bytes.f.craft_status_flags_9843 |= 2;
    else if (craft_op_state_code == 0x3e9)
        craft_status_flags_9845 |= 2;
    else
        craft_status_flags_9845 |= 1;
    task_signal(TASK_DLA, 0x1000);
    call_state_post(0x115);
    craft_op_answer_flags.b.craft_op_status_flags |= 1;
    task11_clear_lo4_flags(0xf);
    craft_op_step = 0xc;
}

uint8_t craft_op_run_shared(uint8_t op, uint8_t key, uint8_t *out)
{
    uint16_t m = 0;
    uint8_t ret = 0;
    struct rs_rec *p = menu_aux_raw.rs_rec;
    switch (op) {
    case 0:
        task11_clear_lo4_flags(6);
        timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
        if (p->flags & 1) {
            if (p->fn() && config_image.sig2 == 0x1f2e) {
                if (p->flags & 8) {
                    m = p->m5;
                    craft_op_step = 0xa;
                } else {
                    m = p->m1;
                    craft_op_step = 0xd;
                }
            } else if (p->flags & 4) {
                ret = 1;
            } else {
                m = p->m3;
                craft_op_step = 8;
            }
        } else {
            craft_op_step = 0xa;
            m = p->m5;
        }
        if (!ret)
            call_state_post(m);
        break;
    case 1:
        task11_clear_lo4_flags(6);
        timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
        *out = 1;
        switch (craft_op_step) {
        case 6:
            if (key == 0x38) {
                task11_post_state_arm_tmo(0x115);
                craft_op_step = 7;
                *out = 1;
            }
        case 7:
            break;
        case 11:
            if (key == 0x36) {
                timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
                craft_ncc_number_write(0, 0, 0);
                *out = 1;
                break;
            }
            if (key == 0x38) {
                timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
                call_state_post(p->m5);
                craft_op_step = 0xa;
                *out = 1;
            }
            break;
        case 10:
            if (key == 0x38) {
                timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
                *out = 1;
                if (!(p->flags & 0x10)) {
                    if (p->flags & 0x20) {
                        call_state_post(0x116);
                        craft_ncc_number_show(0, 0, 0);
                        craft_op_step = 0xb;
                    }
                } else {
                    ret = 1;
                }
                break;
            }
            if (key == 0x36) {
                craft_op_run_shared_finish((uint8_t *)p);
                *out = 1;
            }
            break;
        case 9:
            if (key == 0x36) {
                *out = 1;
                if (p->flags & 0x10) {
                    ret = 1;
                    break;
                }
                if (p->flags & 0x20) {
                    call_state_post(p->m7);
                    craft_ncc_number_show(0, 0, 0);
                    craft_op_step = 0xb;
                    break;
                }
                call_state_post(p->m1);
                craft_op_step = 0xd;
            }
            break;
        case 12:
            if (key == 0x38) {
                timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
                *out = 1;
                ncc_dla_state_flags.b.craft_call_mode_flags &= 0xbf;
                dla_handoff_try_complete(8);
                task_clear_flags4_locked(TASK_MENU, 0xff00);
                timer_cancel(TASK_MENU, TREQ_ABSOLUTE, TREQ_ANY_CLASS);
                if (p->flags & 0x10) {
                    ret = 1;
                    break;
                }
                if (p->flags & 0x20) {
                    call_state_post(p->m7);
                    craft_ncc_number_show(0, 0, 0);
                    craft_op_step = 0xb;
                    break;
                }
                call_state_post(p->m1);
                craft_op_step = 0xd;
            }
            break;
        case 8:
            if (key == 0x36) {
                timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
                *out = 1;
                ncc_dla_state_flags.b.craft_call_mode_flags &= 0xbf;
                ret = 1;
            }
            break;
        case 2:
        case 3:
        case 4:
            if (craft_ncc_number_write(op, key, out)) {
                if (p->flags & 1) {
                    if (p->fn()) {
                        m = p->m5;
                        craft_op_step = 0xa;
                    } else {
                        m = p->m3;
                        craft_op_step = 8;
                    }
                    call_state_post(m);
                    break;
                }
                craft_op_step = 0xa;
                call_state_post(p->m5);
                break;
            }
            break;
        case 13:
            if (key == 0x38) {
                craft_op_run_shared_finish((uint8_t *)p);
                break;
            }
            if (key == 0x36)
                ret = 1;
            break;
        }
        break;
    case 2:
        if (craft_op_step == 7) {
            *out = 1;
            call_state_post(p->m9);
            craft_op_step = 6;
        }
        break;
    case 6:
        if (key == 3) {
            if (craft_op_step == 0xa) {
                *out = 1;
                craft_op_run_shared_finish((uint8_t *)p);
                break;
            }
            if (craft_op_step == 8 || craft_op_step == 9)
                ret = 1;
        }
        break;
    case 3:
        if (craft_op_step == 0xa || craft_op_step == 0xb)
            break;
        ncc_dla_state_flags.b.craft_call_mode_flags &= 0xbf;
        task_clear_flags4_locked(TASK_MENU, 0x100);
        timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
        if (key == 0x10) {
            if (p->flags & 1)
                m = 0x143;
            else
                m = 0x117;
            call_state_post(m);
            craft_op_step = 6;
            craft_op_answer_flags.b.craft_op_status_flags |= 1;
            task11_clear_lo4_flags(0xf);
            break;
        }
        if (key & 0x20) {
            craft_op_step = 8;
            if (p->flags & 1)
                m = 0;
            else
                m = get_install_mode();
        }
        if (p->flags & 1) {
            if (p->fn()) {
                m = 0x35;
                craft_op_step = 9;
            }
        } else {
            if (provision_flags_sync(2)) {   /* 2.12: arg 2 (2.11: 0) */
                m = 0x34;
                craft_op_step = 9;
            }
        }
        if (config_image.install_mode == 0 || config_image.install_mode > 3) {
            m = 0x32;
            craft_op_step = 9;
        }
        if (config_image.install_mode != 2) {
            m = 0x32;
            craft_op_step = 9;
        }
        if ((int)key & 0x80) {
            m = 0x33;
            craft_op_step = 9;
        }
        if (key & 0x40) {
            m = craft_op_msg_tbl[craft_op_msg_index];
            craft_op_step = 9;
        }
        craft_digit_entry_prompt(0, 0, 2, m, craft_op_step - 8);
        break;
    }
    return ret;
}

uint8_t craft_op_vfd_brightness(uint8_t op, uint8_t key)
{
    uint8_t ret = 0;
    switch (op) {
    case 0: break;
    case 1:
        craft_vfd_brightness_level = (uint8_t)(key - 0x22) >> 1;
        if ((int)craft_vfd_brightness_level >= 0 && (int)craft_vfd_brightness_level <= 2) {
            timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
            craft_vfd_brightness_level = craft_vfd_brightness_level * 16;
            vfd_put_char(0x1a);
            vfd_put_char(craft_vfd_brightness_level);
            if (!config_block_rw(&craft_vfd_brightness_level, 0x16, 1))
                term_fault_word_b.b.craft_change_flags |= 0x800;
            vfd_put_char(0x1a);
            vfd_put_char(craft_vfd_brightness_level);
            ret = 1;
        }
        break;
    }
    return ret;
}

uint8_t craft_op_out_of_service(uint8_t op, uint8_t key, uint8_t *out)
{
    uint8_t ret = 0;
    switch (op) {
    case 0:
        craft_op_step = 2;
        break;
    case 1:
        if (craft_op_step == 2) {
            if (key == 0x36 || key == 0x38) {
                *out = 1;
                return 1;
            }
            if (key == 0x22 && config_image.install_mode != 3) {
                timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
                *out = 1;
                craft_op_out_of_service_msg = 0x3e6;
                term_fault_word_a.b.lo |= 2;
            }
            if (key == 0x24 && config_image.install_mode != 1) {   /* 2.12: independent tests (2.11: else-if chain) */
                timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
                *out = 1;
                craft_op_out_of_service_msg = 0x3e5;
                term_fault_word_a.b.craft_oos_flags |= 2;
            }
            if (key == 0x26) {
                timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
                *out = 1;
                craft_op_out_of_service_msg = 0x3e7;
                term_fault_word_b.b.craft_change_flags |= 1;
            }
            if (*out) {
                craft_op_step = 3;
                ncc_maint_queue_scan(craft_op_out_of_service_msg);
                task11_post_state_arm_tmo(0x12c);
            }
        }
        break;
    case 2:
        if (craft_op_step == 3)
            ret = 1;
        break;
    }
    return ret;
}

uint8_t craft_install_complete(uint8_t op, uint8_t key, uint8_t *out)
{
    uint8_t ret = 0;
    switch (op) {
    case 0:
        if (!craft_install_done_flag) {
            task11_post_state_arm_tmo(0x11c);
            craft_install_param.w = 0x1f2e;
            periph_rx_frame_handle(10);
            if (!config_block_rw(&craft_install_param.w, 0x18, 2))
                term_fault_word_b.b.craft_change_flags |= 0x800;
            else
                craft_install_clear_987a = 0;
            craft_op_step = 3;
        } else {
            craft_digit_entry_prompt(0, 0, 2, 0x71, 1);
            craft_op_step = 2;
        }
        break;
    case 1:
        switch (craft_op_step) {
        case 2:
            if (key == 0x36) {
                config_table_find_by_id(0x3e9, 0);
                *out = 1;
            }
            break;
        case 3:
        case 4:
        case 5:
        case 6:
            if (key == 0x36) {
                craft_install_pending[0] = 0;
                config_table_find_by_id(0x3eb, 0);
                *out = 1;
            }
            break;
        }
        break;
    case 2:
        if (craft_op_step >= 3) {
            if (!hw_input_sense(0)) {
                ret = 1;
            } else if (craft_op_step++ < 6) {
                task11_post_state_arm_tmo(0);
            } else {
                config_table_find_by_id(0x3eb, 0);
                *out = 1;
            }
        }
        break;
    }
    return ret;
}

uint8_t craft_op_check_memory(uint8_t op, uint8_t key, uint8_t *out)
{
    uint16_t d;
    uint8_t flag;
    switch (op) {
    case 0:
        call_state_post(0x115);
        craft_op_step = 2;
        craft_error_count_clear = 0;
        ring_flags.b.craft_error_flags |= 0x10;
        craft_op_answer_flags.b.craft_op_status_flags |= 1;
        task11_clear_lo4_flags(0xf);
        task_set_flag40(TASK_RAM_AUDIT);   /* kick the RAM audit task */
        break;
    case 3:
        flag = 0;
        craft_op_step = 3;
        if (key & 0x20) {
            flag = 1;
            d = 0x12;
        } else if (craft_op_answer_flags.b.craft_op_status_flags & 4) {
            d = 0x11;
        } else {
            d = 0;
        }
        op = key = 0;
    case 1:
        if (key == 0x38)
            *out = 1;
        if (craft_op_step == 3) {
            timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
            *out = 1;
            craft_digit_entry_prompt(op, key, 2, d, flag);
            return;
        }
        break;
    }
    return 0;
}

void craft_fw_version_show(void)
{
    uint8_t i;
    vfd_set_cursor(2);
    for (i = 0; i < 7; i++)
        vfd_put_char(fw_load_id_text[i]);
    vfd_put_char(' ');
    vfd_put_char(' ');
    for (i = 0; i < 4; i++)
        vfd_put_char(fw_version_text[i]);
    vfd_put_char('/');
    for (i = 0; i < 2; i++)
        vfd_put_char(fw_build_text[i]);
}

uint8_t craft_op_fw_version(uint8_t op, uint8_t key, uint8_t *out)
{
    uint8_t ret = 0;
    switch (op) {
    case 0:
        craft_fw_version_show();
        break;
    case 1:
        switch (key) {
        case 0x36:
            timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
            *out = 1;
            ret = 1;
            break;
        case 0x5a:
            *out = 1;
            break;
        }
        break;
    }
    return ret;
}

uint8_t craft_op_output_debug(uint8_t op, uint8_t key, uint8_t *out)
{
    uint8_t c;
    uint8_t *p;
    switch (key) {
    case 0:
    case 0x36:
        break;
    case 0x38:
        return 1;
    case 0x54:
        *out = 1;
        timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
        if (craft_op_step < 2)
            return 0;
        if (craft_op_step == 2)
            craft_op_step--;
        else
            craft_op_step -= 2;
        break;
    case 0x56:
        break;
    case 0x58:
        timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
        *out = 1;
        error_counters_clear(1);
        break;
    default:
        return 0;
    }
    switch (craft_op_step) {
    case 1:
        break;
    case 2:
        vfd_clear_screen();
        vfd_set_cursor(1);
        vfd_put_int_base(ui_cardslot_flags.w, 0x10, 4);
        vfd_put_char(0x20);
        vfd_put_int_base(ncc_dla_state_flags.w, 0x10, 4);
        vfd_put_char(0x20);
        vfd_put_int_base(term_fault_word_b.w, 0x10, 4);
        vfd_put_char(0x20);
        vfd_put_int_base(term_fault_word_a.w, 0x10, 4);
        vfd_set_cursor(0x16);
        for (p = (uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base; p < (uint8_t *)&boot_state_tab_copy_c; p++) {
            vfd_put_char(0x20);
            vfd_put_int_base(*p, 0x10, 2);
        }
        break;
    default:
        if (craft_op_step > 0xd)
            return 0;
        c = (craft_op_step - 2) * 8;
        p = cfg_ram_block + c;
        vfd_clear_screen();
        vfd_put_int_base(c, 0xa, 2);
        vfd_set_cursor(4);
        c = 0;
        while (c < 8) {
            vfd_put_char(0x20);
            vfd_put_int_base(*p, 0x10, 2);
            if (c == 3)
                vfd_set_cursor(0x18);
            c++;
            p++;
        }
        break;
    }
    craft_op_step++;
    return 0;
}

uint8_t craft_op_show_alarms(uint8_t op, uint8_t key, uint8_t *out)
{
    uint8_t ret = 0;
    uint8_t show = 0;
    if (op == 0) {
        alarm_list_open();
    } else if (op == 1) {
        *out = 1;
        switch (key) {
        case 0x38:
            ret = 1;
            break;
        case 0x36:
            if (craft_op_step == 1) {
                craft_alarm_view_idx = alarm_log_first();
                craft_op_step = 0;
                show = 1;
            }
            break;
        case 0x56:
            if (craft_op_step != 1) {
                craft_alarm_view_idx = alarm_log_next(craft_alarm_view_idx);
                show = 1;
            }
            break;
        case 0x54:
            if (craft_op_step != 1) {
                craft_alarm_view_idx = alarm_log_prev(craft_alarm_view_idx);
                show = 1;
            }
            break;
        }
    }
    if (show)
        alarm_show_entry(craft_alarm_view_idx);
    return ret;
}

uint8_t craft_op_cash_box_amount(uint8_t op, uint8_t key, uint8_t *out)
{
    uint8_t ret = 0;
    switch (op) {
    case 0:
        if (craft_session_active == 0) {
            call_state_post(0x14d);
        } else {
            call_state_post(0x14e);
            ui_msg_request(1, 0xf1);
        }
        break;
    case 1:
        *out = 1;
        switch (key) {
        case 0x62:
            call_state_post(0x14e);
            ui_msg_request(1, 0xf1);
            break;
        case 0x38:
            ret = 1;
            break;
        case 0x36:
            if (craft_session_active == 0)
                call_state_post(0x14d);
            else
                ui_msg_request(1, 0xf1);
            break;
        default:
            if (craft_session_active == 1)
                break;
        case 0x60:
            ret = 1;
            break;
        }
        break;
    }
    return ret;
}

void craft_cdr_pending_call_start(void)
{
    uint8_t done;
    if (ring_poll_pending_flush(&cdr_list_ring.f))
        cdr_summary_by_req(1);
    if (cdr_list_ring.f.stored.u) {
        craft_op_step = 0xd;
        menu_aux_raw.rs_rec->flags |= 1;
        craft_op_run_shared(1, 0x38, &done);
    }
}

void craft_shared_op_restart_wait(void)
{
    uint8_t done;
    craft_op_step = 0xa;
    menu_aux_raw.rs_rec->flags &= ~1;
    craft_op_run_shared(1, 0x36, &done);
}
