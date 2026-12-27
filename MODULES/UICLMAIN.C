/* UICLMAIN.C -- UI call-screen: allowed check, slot show, wait/timer expiry, main handler.
 * 10 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
struct tpl;
void ui_input_tasks_or_byte6_40(void);
void ui_call_event_task_reset(void);
extern void msgq_reset_put_dial_digits(uint8_t *);
void ui_show_msg_0f_2(void);
void ui_input_task_block(void);
void ui_call_input_task_signal(void);
void ui_call_input_task_block(void);
extern uint8_t swipe_is_active();
extern void ui_slots_reset_task13();
extern void ui_slot_fill_template(struct tpl *t, uint8_t op);
extern void display_text_line_ab08_tbl(uint8_t half);
extern void call_line_slot_select_start();
void ui_idle_status_refresh();
extern uint8_t slot_find_first_active();
extern uint8_t lrec_cur_id_if_source_is_1();
extern uint8_t ui_dial_flag2_test();
extern void call_timer_start_task_26();
void ui_show_msg_1b_or_32_by_thr(void);
extern void coin_acct_update_if_enabled();

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "ALMLOG.H"
#include "AUXIO.H"
#include "AUXSTAGE.H"
#include "CALTONE.H"
#include "CFGSEL.H"
#include "LRCSTATE.H"
#include "RATADJ.H"
#include "RATMSG.H"
#include "SWPCTL.H"
#include "UIEVT.H"
#include "UIMODE.H"
#include "UISTATE.H"
#include "UITASK.H"
#include "VFDDRV.H"
/* prototypes from ERRCTR.H, KIPC.H, MSGQ.H, PERTXQ.H, UIDISP.H, UISLOT.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void display_class_text_line20(void);
extern void periph_task14_clear_notify(void);
extern void speech_prompt_state_reset(void);
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_flags_lo4_all(uint16_t task);   /* hand asm, RESIDENT/KIPC.ASM */
extern void ui_msg_request(uint8_t m, uint16_t word);
extern void ui_secondary_slot_set(uint16_t st, uint8_t bits, uint8_t b);
extern void ui_slot_ctl_post_0x11(uint16_t word);
extern void ui_state_post_notify(uint16_t st, uint8_t b, uint16_t ticks);
extern void ui_state_set(uint16_t st);
extern void ui_state_set_ex(uint16_t st, uint8_t b);
extern void ui_task_start_reset(void);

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

extern void error_report();
extern void evt_bcast_pending_set();
extern void periph_txq_put_char();
extern void task_set_flags();
extern void task_signal();
extern void task_signal_grp(uint16_t a, uint16_t b);
extern void ui_slot_ctl();

/* ---- functions defined in this module ---- */
uint8_t ui_call_screen_allow_chk(void);
void ui_call_screen_slot_show(void);
uint8_t ui_mode_is_3_or_10(void);
void ui_event_2_show_msg_b_or_3e(void);
void ui_call_wait_credit_check(void);
void ui_call_wait_timeout_check(void);
void ui_call_timer_expire_check(void);
void ui_enter_line_slot_select();
uint16_t ui_call_screen_main_handler(uint16_t p);
void ui_screen_resume_redraw(void);

uint8_t ui_call_screen_allow_chk(void)
{
    if (call_flags_a & 1) goto r0;
    if (call_phase == 3) goto r0;
    if (!(call_dial_flags_aab9 & 0x40)) {
        if (call_phase == 1) goto r0;
    }
    if (ui_dial_flag0_test() != 0) {
        if (!(call_dial_flags_aab9 & 2)) goto r0;
    }
    if (!(ui_prompt_mode_flags & 2)) {
        if (call_event_flags & 0x80) goto r0;
    }
    if (call_mode_flags_9464 & 0x20) goto r0;
    if (dial_pack_state_9582 == 2) {
        if (call_coin_route_pending != 0) goto r0;
        if (line_sub == 9) goto r0;
    }
    return 1;
r0:
    return 0;
}

void ui_call_screen_slot_show(void)
{
    if (ui_call_screen_allow_chk() == 0)
        return;
    if (call_mode_flags_aabe & 8) {
        ui_state_post_notify(0xab, 0x13, ui_task_flag_arg);
        ui_slot_fill_template((struct tpl *)ui_slot_ctl_state_a.raw, 0x17);
        ui_slot_fill_template((struct tpl *)ui_slot_ctl_state_a.raw, 0x14);
        ui_slot_fill_template((struct tpl *)ui_slot_ctl_state_a.raw, 0x18);
    } else {
        ui_state_post_notify(0x43, 0x13, ui_task_flag_arg);
        ui_slot_fill_template((struct tpl *)ui_slot_ctl_state_a.raw, 0x14);
    }
}

uint8_t ui_mode_is_3_or_10(void)
{
    if (call_phase == 3 || call_phase == 0x10)
        return 1;
    return 0;
}

void ui_event_2_show_msg_b_or_3e(void)
{
    ui_event_handler(0x02, 0);
    if (call_phase == 2) {
        ui_state_set(0x3e);
        ui_secondary_slot_set(0x3e, 4, 0);
    } else {
        ui_state_set(0x0b);
        ui_secondary_slot_set(0x0b, 4, 0);
    }
    if (!ui_dial_flag0_test())
        ui_slot_ctl(0x14, 1, 0x0a);
}

void ui_call_wait_credit_check(void)
{
    if (call_charge_step_acc.sl > 0) {
        if (call_credit_snapshot.l > 0) {
            ui_state_post_notify(0x27, 8, 0);
            ui_slot_fill_template((struct tpl *)ui_slot_ctl_state_a.raw, 0x11);
            ui_slot_ctl_post_0x11(0x28);
        } else {
            ui_state_set_ex(0x26, 8);
            ui_slot_ctl_post_0x11(0x1f);
        }
        ui_event_handler(0x11, 0);
        ui_call_event_or_byte6_20();
        cardslot_waitcard_timer = 1;
    } else {
        ui_task_start_reset();
        cardslot_waitcard_timer = 2;
    }
}

void ui_call_wait_timeout_check(void)
{
    if (call_phase == 2 || call_phase == 1 || call_phase == 0x10) {
        if (call_input_mode == 2) {
            ui_state_set(0x3c);
            ui_slot_ctl_post_0x11(5);
        } else if (call_phase == 1 || call_phase == 0x10) {
            if (call_dial_flags_aab9 & 2)
                ui_state_set_ex(0x4c, 8);
            else {
                ui_state_set(0x3c);
                if (!ui_dial_flag0_test())
                    ui_slot_ctl_post_0x11(5);
            }
        } else if (call_phase == 2 || call_phase == 3) {
            if (cdr_list_ring.f.stored.s >= cdr_list_ring.f.capacity.s && (call_dial_flags_aab9 & 1))
                ui_state_set_ex(0x26, 8);
            else if (call_charge_step_acc.sl > 0) {
                ui_state_set_ex(0x3d, 8);
                if (!ui_dial_flag0_test())
                    ui_slot_ctl_post_0x11(0x1f);
            }
        }
        if (call_charge_step_acc.l)
            ui_event_handler(0x11, 0);
        ui_call_event_or_byte6_20();
        cardslot_waitcard_timer = 1;
    } else
        ui_call_wait_credit_check();
}

void ui_call_timer_expire_check(void)
{
    coin_acct_update_if_enabled();
    if (call_charge_step_acc.sl > 0) {
        if (call_credit_snapshot.l > 0) {
            ui_state_post_notify(0x27, 8, 0);
            ui_slot_fill_template((struct tpl *)ui_slot_ctl_state_a.raw, 0x11);
            ui_slot_ctl_post_0x11(0x28);
        } else {
            ui_state_set_ex(0x26, 8);
            ui_slot_ctl_post_0x11(0x1f);
        }
        ui_event_handler(0x11, 0);
        ui_call_event_or_byte6_20();
        cardslot_waitcard_timer = 1;
    } else {
        ui_task_start_reset();
        cardslot_waitcard_timer = 2;
    }
}

void ui_enter_line_slot_select(slot)
uint8_t slot;
{
    ui_screen_id = 3;
    call_line_slot_select_start(4, slot);
}

uint16_t ui_call_screen_main_handler(uint16_t p)
{
    if (ui_screen_id != 1) {
        if (event_grp0.b.line_call_status_flags & 0x20)
            ui_input_tasks_block();
        if ((event_grp0.b.line_call_status_flags & 0x40) && swipe_rx_status_code != 0 && ui_screen_id != 10) {
            ui_call_event_task_block();
            if (swipe_is_active())
                ui_call_input_task_block();
            if (slot_find_first_active()) {
                ui_input_task_block();
                ui_call_input_task_signal();
            }
        }
        if (event_grp0.b.ctl_events & 8)
            ui_event_handler(0x20, 0);
        if (event_grp0.w & 0x10)
            ui_msg_request(0x82, 0xfe);
        if (event_grp23.w & 0x20) {
            if (ui_dial_flag0_test())
                periph_txq_put_char(0x2d);
            if (call_state == 0x15) {
                ui_screen_prev = ui_screen_id;
                ui_screen_id = 0x10;
                ui_state_set_ex(0xb0, 0);
                periph_task14_clear_notify();
                task_set_flags(TASK_CALL_STATE, 2, ui_secondary_slot_timeout);
            } else {
                if (dial_pack_flags_9586 & 0x20) {
                    ui_state_set_ex(0x11, 4);
                    ui_slot_ctl_post_0x11(100);
                } else if (ram_u8_9459 & 0x10)
                    ui_state_set_ex(0xac, 4);
                ui_screen_prev = ui_screen_id;
                ui_screen_id = 0x0e;
                ui_cursor_offset = 4;
                ui_event_handler(0x11, 0);
            }
        }
        if ((event_grp0.w & 0x100) && call_mode_sel_code != 0xff && call_state != 0x13 && call_state != 0x64
            && call_state != 0x0d) {
            ui_state_set_ex(0x2e, 0x12);
            display_class_text_line20();
        }
        if (event_grp0.w & 0x200)
            ui_key_event_2_handler(8);
        if (event_grp0.w & 0x8000) {
            ui_state_set(0x31);
            event_grp0.w &= 0x7fff;
        }
        if (event_grp0.w & 0x1000) {
            ui_state_set(0x30);
            event_grp0.w &= 0xefff;
        }
    }
    switch (ui_screen_id) {
    case 0:
        break;
    case 1:
        if (event_grp0.w & 0x20) {
            config_sel_init_b();
            rate_msg_stop();
            vfd_clear_screen();
            ui_state_set(0x1f);
            task_clear_flags_lo4_all(TASK_UI_CALL_SCREEN);
            ui_screen_id = 10;
        } else {
            if (event_grp0.b.ctl_events & 4) {
                config_sel_init_b();
                ui_mode_start_dispatch(0x40);
            }
            if (event_grp0.b.ctl_events & 1)
                ui_mode_start_dispatch(0x40);
            ui_mode_start_dispatch(event_grp0.b.line_call_status_flags);
            if (event_grp23.w & 2) {
                if (event_grp23.w & 4)
                    ui_state_set(0x14);
                else {
                    rate_msg_stop();
                    idle_notice_stop();
                    ui_task_start_reset();
                    display_text_line_ab08_tbl(0);
                    display_text_line_ab08_tbl(1);
                    task_set_flags(TASK_UI_CALL_SCREEN, 2, ui_call_screen_word_src_b);
                }
            }
            if (event_grp0.b.ctl_events & 2)
                ui_enter_line_slot_select(p);
        }
        break;
    case 2:
        if ((event_grp23.w & 3) || (event_grp0.w & 0x400)) {
            msgq_init_buf_set_cursor(0);
            ui_event_handler(0x10, 0);
            if (event_grp23.w & 1) {
                if (ram_u8_bf29)
                    ui_show_msg_0f_2();
                ui_task_flag_arg = ui_call_screen_word_src_a;
            } else if (event_grp23.w & 2) {
                if (event_grp23.w & 4) {
                    periph_task14_clear_notify();
                    ui_msg_request(2, 0xfc);
                    ui_state_set(0x14);
                    break;
                }
                ui_task_start_reset();
                display_text_line_ab08_tbl(0);
                display_text_line_ab08_tbl(1);
                if (line_records.line_rec[ui_call_screen_tab_index].flags & 0x40) {
                    if (line_records.line_rec[ui_call_screen_tab_index].unk_38 & 1)
                        task_signal(TASK_RATE_MSG, 0x20);
                } else {
                    display_text_line_ab08_tbl(0);
                    display_text_line_ab08_tbl(1);
                    msgq_reset_put_dial_digits(dial_digit_buf);
                    ui_task_flag_arg = ui_call_screen_word_src_b;
                    if (!ui_dial_flag2_test())
                        task_set_flags(TASK_UI_CALL_SCREEN, 2, ui_task_flag_arg);
                    else
                        ui_enter_line_slot_select(p);
                    ui_task_flag_arg = 0;
                }
            }
            if (!lrec_cur_id_if_source_is_1())
                ui_input_tasks_reset();
            ui_call_event_task_reset();
            if (!(event_grp23.w & 2))
                ui_screen_id = 3;
        }
        if (event_grp23.w & 8) {
            if (!ram_u8_bf29) {
                ui_state_set_ex(0xad, 2);
                call_state = 0x11;
            } else
                ui_state_set_ex(0x21, 2);
        }
        if (event_grp0.b.ctl_events & 2)
            ui_enter_line_slot_select(p);
        break;
    case 3:
        if (event_grp23.w & 0x80) {
            task_signal(TASK_UI_INPUT, 2);
            task_signal(TASK_UI_CALL_INPUT, 2);
            task_signal(TASK_UI_CALL_EVENT, 2);
            ui_screen_id = 4;
            if (event_grp23.w & 0x40) {
                if (ui_prompt_mode_flags & 0x4000)
                    ui_show_msg_1b_or_32_by_thr();
                else if (call_phase == 2)
                    ui_call_wait_timeout_check();
                else if (call_phase == 3)
                    ui_call_timer_expire_check();
            } else if (event_grp23.w & 0x2000)
                ui_event_2_show_msg_b_or_3e();
        } else if (event_grp23.w & 0x100) {
            ui_input_tasks_reset();
            ui_event_handler(2, 0);
            ui_call_screen_slot_show();
            ui_screen_id = 6;
        } else {
            if (event_grp23.w & 0x1000) {
                if (call_flags_9466 & 4)
                    ui_show_msg_0f_2();
                ui_key_event_2_handler(2);
                ui_screen_id = 5;
            }
            ui_key_event_c00d_18_hdlr();
            if (event_grp0.w & 0x200)
                ui_key_event_2_handler(8);
            if (event_grp23.w & 0x800)
                ui_key_event_2_handler(1);
            else {
                if (event_grp23.w & 3)
                    ui_event_handler(0x10, 0);
                if (event_grp23.w & 0x2000) {
                    ui_state_post_notify(0x0b, 0, ui_task_flag_arg);
                    ui_screen_id = 0x0f;
                }
                if ((call_flags_a & 1) && ui_screen_id == ui_screen_prev)
                    ui_screen_id = 9;
            }
        }
        break;
    case 4:
        if (event_grp23.w & 0x1000) {
            ui_task_flag_arg = 0;
            ui_key_event_2_handler(2);
            ui_screen_id = 5;
        }
        if (event_grp23.w & 0x100) {
            ui_event_handler(2, 0);
            ui_call_screen_slot_show();
            ui_screen_id = 6;
            break;
        }
        if (ui_dial_flag0_test()) {
            if (event_grp23.w & 0x80) {
                ui_state_set(0x3c);
                ui_secondary_slot_set(0x3c, 4, 0);
            }
        }
        ui_key_event_c00d_18_hdlr();
        if (event_grp23.w & 0x40) {
            if (ui_prompt_mode_flags & 0x4000)
                ui_show_msg_1b_or_32_by_thr();
            else if (call_phase == 2)
                ui_call_wait_timeout_check();
            else if (call_phase == 3)
                ui_call_timer_expire_check();
        } else if (event_grp23.w & 0x2000)
            ui_event_2_show_msg_b_or_3e();
        if (event_grp23.w & 0x100) {
            ui_event_handler(2, 0);
            ui_call_screen_slot_show();
            ui_screen_id = 6;
        }
        break;
    case 5:
        if (event_grp23.w & 0x100) {
            ui_key_event_2_handler(4);
            ui_event_handler(2, 0);
            ui_call_screen_slot_show();
            ui_screen_id = 6;
        } else if (event_grp23.w & 0x800) {
            ui_key_event_2_handler(1);
        } else {
            if (event_grp23.w & 0x80)
                task_signal(TASK_UI_CALL_INPUT, 2);
            ui_key_event_c00d_18_hdlr();
        }
        break;
    case 0x0f:
        if (event_grp23.w & 0x100) {
            ui_input_tasks_reset();
            ui_event_handler(2, 0);
            ui_call_screen_slot_show();
            ui_screen_id = 6;
            break;
        }
    case 6:
        if (event_grp23.w & 0x40) {
            if (ui_prompt_mode_flags & 0x4000)
                ui_show_msg_1b_or_32_by_thr();
            else if (call_phase == 3) {
                ui_call_timer_expire_check();
                ui_call_screen_slot_show();
            }
        }
        if (event_grp23.w & 0x200) {
            periph_task14_clear_notify();
            if (ui_call_screen_allow_chk()) {
                if (!(ui_call_screen_flags & 0x80))
                    ui_state_set_ex(0x10, 3);
            } else
                ui_state_set_ex(0x10, 3);
        }
        if (event_grp23.w & 0x1000) {
            if (event_grp23.w & 0x4000) {
                if (dial_pack_state_9582 == 2 && !(dial_pack_flags_9586 & 8)) {
                    ui_state_set(0x0b);
                    task_set_flags(TASK_UI_CALL_SCREEN, 1, ui_call_screen_task_flags_b);
                } else {
                    ui_state_set(0x13);
                    task_set_flags(TASK_UI_CALL_SCREEN, 1, ui_call_screen_task_flags_c);
                }
                ui_screen_id = 8;
            } else
                ui_screen_id = 7;
        }
        if (event_grp23.w & 0x400) {
            speech_prompt_state_reset();
            ui_idle_status_refresh(1);
            if ((ui_dial_flag0_test() && (call_class_a.flags & 1) && (call_class_a.type & 0x0f) == 9)
                || (ui_dial_flag0_test() && (call_class_a.type & 0x0f) == 8))
                call_timer_start_task_26();
            ui_input_tasks_or_byte6_40();
            ui_screen_id = 9;
        }
        break;
    case 7:
        if (event_grp23.w & 0x400) {
            speech_prompt_state_reset();
            task_clear_flags(TASK_UI_CALL_SCREEN, 1);
        }
        if ((event_grp0.b.ctl_events & 1) || (event_grp23.w & 0x400)) {
            ui_idle_status_refresh(0);
            if (ui_dial_flag0_test())
                call_timer_start_task_26();
            ui_input_tasks_or_byte6_40();
            evt_bcast_pending_set(0x40);
            ui_screen_id = 9;
        }
        break;
    case 8:
        if ((event_grp23.w & 1) && rate_msg_active_flag == 0)
            ui_slots_reset_task13();
        if (event_grp23.w & 0x1000) {
            ui_state_set(0x0b);
            task_set_flags(TASK_UI_CALL_SCREEN, 1, ui_call_screen_task_flags_b);
        } else if (event_grp0.b.ctl_events & 1) {
            ui_idle_status_refresh(0);
            if (ui_dial_flag0_test())
                call_timer_start_task_26();
            ui_input_tasks_or_byte6_40();
            evt_bcast_pending_set(0x40);
            ui_screen_id = 9;
        } else
            ui_key_event_c00d_18_hdlr();
        break;
    case 9:
        if ((event_grp0.w & 0x100) && (call_state != 0x64 || !ui_mode_is_3_or_10() || (ui_prompt_mode_flags & 0x10)))
            ui_idle_status_refresh(1);
        if (event_grp23.w & 0x8000) {
            rate_msg_stop();
            ui_event_handler(1, 0);
            task_set_flags(TASK_UI_CALL_SCREEN, 4, ui_call_screen_task_flags_a);
            if (ui_dial_flag0_test())
                ui_state_set(0x49);
            else
                ui_idle_status_refresh(0);
        }
        break;
    case 10:
        if (event_grp0.w & 0x40) {
            ui_mode_start_dispatch(0x40);
            ui_screen_id = 1;
        }
        break;
    case 11:
        break;
    case 12:
        ui_event_handler(0, 0);
        if (event_grp0.b.ctl_events & 4) {
            config_sel_msg_current = coin_escrow_cfg_bits & 1;
            task_signal_grp(TASK_UI, 0x80);
        }
        break;
    case 13:
        break;
    case 14:
        if (ui_cursor_offset != 0 && (event_grp23.w & 1)) {
            vfd_set_cursor(0x20 - ui_cursor_offset);
            vfd_put_char(0x58);
            ui_cursor_offset--;
        }
        if (!(event_grp0.w & 0x80))
            break;
        ui_screen_id = ui_screen_prev;
        periph_task14_clear_notify();
        ui_event_handler(2, 0);
        ui_screen_resume_redraw();
        break;
    case 0x10:
        if (event_grp0.w & 0x80)
            ui_screen_id = ui_screen_prev;
        break;
    default:
        error_report(0x850);
        task_signal(TASK_CALL_STATE, 0x800);
        break;
    }
    return 0;
}

void ui_screen_resume_redraw(void)
{
    if (ui_screen_id == 2) {
        ui_event_handler(0x11, 0);
        if (dial_class_enable_flag && (dial_class_flags_942c & 2)) {
            ui_state_set_ex(0x2e, 0x12);
            display_class_text_line20();
            ui_msg_request(1, 0x0b);
            ui_event_handler(2, 0);
            ui_state_post_notify(0x0d, 0, ui_menu_timeout_ticks);
            ui_slot_ctl_post_0x11(2);
        } else if (call_flags_9466 & 4) {
            if (call_flags_a & 1) {
                vfd_clear_screen();
                ui_state_set_ex(0x10, 3);
            }
            if (!(call_flags_a & 1)) {
                if (call_state == 6)
                    ui_screen_id = 5;
            }
        } else {
            if (dial_pack_state_9582 == 2 && line_sub == 9)
                goto L_slot;
            if (dial_pack_state_9582 == 2 && !(dial_pack_flags_9586 & 8) && !(rec33_table.q12_coin_ent[coin_class_idx].flags & 1) && call_coin_route_pending) {
L_slot:
                ui_state_set_ex(0x10, 3);
                ui_event_handler(2, 0);
            } else {
                ui_state_set(0x0d);
                ui_slot_ctl_post_0x11(2);
            }
        }
    }
    if (ui_screen_id == 4 || ui_screen_id == 3) {
        if (call_state == 7) {
            vfd_clear_screen();
            ui_call_screen_slot_show();
            if (!(ui_call_screen_flags & 0x80))
                ui_state_set_ex(0x10, 3);
            ui_event_handler(2, 0);
            ui_screen_id = 6;
        } else {
            ui_task_flag_arg = ui_call_screen_word_src_a;
            if ((event_grp23.w & 0x1000) || ui_call_screen_state == 1) {
                ui_screen_id = 5;
                periph_txq_put_char(0x2d);
            }
            task_signal(TASK_CALL_STATE, 0x4000);
        }
    }
    if (ui_screen_id == 5) {
        ui_state_set(0x0a);
        ui_slot_ctl(0x0c, 1, 0x0a);
        if (event_grp23.w & 0x100) {
            ui_key_event_2_handler(4);
            ui_event_handler(2, 0);
            ui_screen_id = 6;
        }
    }
    if (ui_screen_id == 6 && call_state == 6) {
        ui_state_set(0x0a);
        ui_slot_ctl(0x0c, 1, 0x0a);
    }
}
