/* SVMUI.C -- Service/limited-service mode UI entry/leave, terminal status, service messages, all-clear.
 * Window 09, logical 5000-59FD; 20 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void lrec_noop_stub();
extern void modreg_init_all();
extern void cmd_cursor_rescan_hdlr_0e();
extern uint8_t bitmap_b4c1_test_bit(uint16_t code);
extern void dtmf_sess_event_flags_hdlr();
extern void call_end_disp_by_flag_arg();
extern void call_end_periph_ph_teardown();
extern void dtmf_event_flags_update();
extern void ui_state_set(uint16_t a);
extern void swipe_disable();
extern void swipe_state_clear();
extern void rate_msg_stop();
extern void ui_state_set_clear_aux(uint8_t arg);
extern void config_sel_cycle_next_b();
extern uint8_t config_sel_pick_first_b();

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
#include "HW.H"
#include "UI.H"
#include "EEPROM.H"



#include "CPUZ180.H"
#include "CALENDCK.H"
#include "CALEVDSP.H"
#include "CFGSEL.H"
#include "CMDTAB.H"
#include "DTMEVT.H"
#include "EVTFLAG.H"
#include "HWBOOT.H"
#include "LRCSTATE.H"
#include "RATMSG.H"
#include "SVMUI.H"
#include "SWPCTL.H"
#include "SWPSTATE.H"
#include "VFDDRV.H"



/* ---- functions this module calls ---- */

extern void context_push(uint16_t a, uint16_t b, uint16_t c);
extern void task_clear_flags(uint16_t task, uint16_t flags);
extern void task_or_byte6(uint16_t a, uint16_t b);
extern void task_set_flags(uint16_t task, uint16_t grp, uint16_t delay);
extern void task_signal(uint16_t task, uint16_t ev);
extern void task_signal_grp(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
int terminal_status_commit(void);
void service_limited_enter(void);
void service_limited_ui_suspend(void);
void service_limited_ui_resume(void);
void service_msg_by_mode(uint8_t m);
void service_msg_display(uint16_t a);
void service_msg_language_cycle(void);
void service_mem_bad_enter(void);
void service_noop_stub(void);
void service_oos_enter(void);
void service_oos_leave(void);
void service_ui_enable_apply(void);
void service_degrade_enter(void);
void service_degrade_leave(uint8_t m);
void service_op_mode_recalc(void);
void eeprom_wr_done_stat_refresh(void);
void term_all_clear_pending_set(void);
void all_clear_pending_clear(void);
void all_clear_event_post(void);
uint8_t try_func_4300_codes_82_85(void);

int terminal_status_commit(void)
{
    uint8_t prev;

    if (event_grp23.b.queue_events & 0x10) {
        terminal_status_phase = 2;
        service_limited_flag = 1;
        task_signal(0x0b, 0x400);
        terminal_status = 0;
        service_msg_prev_code = 0;
    } else
        service_limited_flag = 0;
    if (terminal_status_phase == 0)
        return 0;
    ncc_dla_state_flags.b.craft_call_mode_flags &= 0xe7;
    terminal_status_shadow &= 0xef;
    if (ui_cardslot_flags.b.lo & 8) {
        if (!(event_grp23.b.queue_events & 0xf7))
            return 0;
        if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 1))
            terminal_status_shadow |= 0x10;
    }
    prev = terminal_status;
    terminal_status = terminal_status_shadow;
    if (((prev & 0x40) && !(terminal_status & 0x40)) ||
        ((prev & 1) && !(terminal_status & 1) && !(terminal_status & 0x40)))
        modreg_init_all(0);
    else if (service_limited_flag && !(terminal_status & 0x40))
        modreg_init_all(1);
    if ((!(prev & 1) && (terminal_status & 1)) || ((terminal_status & 0x40) && !(terminal_status & 0x10)))
        lrec_noop_stub();
    if (service_limited_flag) {
        if (terminal_status & 0x80) {   /* fault event 23 (RAM defective; public alarm-table label) */
            service_mem_bad_enter();
            service_oos_enter();
            call_mode_flags_985c &= 0xfe;
        } else if (terminal_status & 0x50) {
            service_oos_enter();
            call_mode_flags_985c &= 0xfe;
        } else
            service_oos_leave();
        terminal_status_phase = 3;
        service_msg_by_mode(8);
        return 0;
    }
    if (terminal_status == 0)
        ui_mode_phase_request = config_image.install_mode;
    if (terminal_status & 0x80) {
        if ((event_grp23.b.queue_events & 0x40) || !(prev & 0x80)) {
            service_mem_bad_enter();
            service_oos_enter();
            call_mode_flags_985c &= 0xfe;
            service_msg_by_mode(8);
            return 0;
        }
    }
    if (!(terminal_status & 0x80) && ((event_grp23.b.queue_events & 0x20) || (prev & 0x80)))
        service_noop_stub();
    if (!(terminal_status & 0x50) && !(prev & 4)) {
        if (terminal_status & 4) {
            if (!(input_status_b4c4 & 1) && (terminal_status & 3) == 3 && !(terminal_status & 0x10)) {
                call_mode_flags_985c |= 1;
                service_limited_enter();
                service_msg_by_mode(8);
                return 0;
            }
            if (call_mode_flags_985c & 1) {
                service_limited_ui_suspend();
                service_msg_by_mode(0x80);
            }
        } else
            call_mode_flags_985c &= 0xfe;
    }
    if ((terminal_status & 0x50) && ((event_grp23.b.queue_events & 0x40) || !(prev & 0x40))) {
        call_mode_flags_985c &= 0xfe;
        service_oos_enter();
        service_msg_by_mode(8);
        return 0;
    }
    if (!(terminal_status & 4) && ((event_grp23.b.queue_events & 0x20) || (prev & 4))) {
        call_mode_flags_985c &= 0xfe;
        service_limited_ui_resume();
    } else if (!(terminal_status & 0x50) && ((event_grp23.b.queue_events & 0x20) || (prev & 0x50))) {
        if (terminal_status & 4) {
            call_mode_flags_985c |= 1;
            service_limited_enter();
            service_msg_by_mode(8);
            return 0;
        } else
            service_oos_leave();
    } else if (!(terminal_status & 0xf0)) {
        if ((terminal_status & 3) && ((event_grp23.b.queue_events & 0x40) || !(prev & 3)))
            service_degrade_enter();
        else if (!(terminal_status & 3) && ((event_grp23.b.queue_events & 0x20) || (prev & 3)))
            service_degrade_leave(prev);
        if (ui_mode_phase_request == 3) {
            if (ncc_dla_state_flags.b.craft_call_mode_flags & 4) {
                ncc_dla_state_flags.b.craft_call_mode_flags &= 0xfb;
                if (craft_session_active == 0)
                    swipe_state_clear();
            }
        } else if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) {
            if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 4)) {
                ncc_dla_state_flags.b.craft_call_mode_flags |= 4;
                context_push(0x16, 0x80, 0);
                swipe_disable();
            }
        }
    }
    event_grp23.b.queue_events |= event_grp0.b.ctl_events & 3;
    if (event_grp23.b.queue_events & 7)
        service_msg_by_mode(event_grp23.b.queue_events);
    else if (terminal_status & 0xf0)
        service_msg_by_mode(0x80);
    return 0;
}

void service_limited_enter(void)
{
    ncc_dla_state_flags.b.craft_call_mode_flags |= 0x20;
    ncc_dla_state_flags.b.craft_call_mode_flags &= 0xfb;
    swipe_state_clear();
    ui_cardslot_flags.b.ncc_call_req_flags &= 0xbf;
    if (craft_session_active == 0) {
        if (!(ui_cardslot_flags.b.lo & 8))
            task_signal_grp(0x10, 0x4000);
        if (!(terminal_status & 0x10))
            svc_fault_clear_due = 1;
    }
    ui_mode_phase_request = 3;
    call_end_disp_by_flag_arg(service_limited_flag);
    dtmf_sess_event_flags_hdlr(9);
}

void service_limited_ui_suspend(void)
{
    if ((ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) || service_limited_flag) {
        call_end_periph_ph_teardown(service_limited_flag);
        dtmf_event_flags_update(4);
    }
    ncc_dla_state_flags.b.craft_call_mode_flags &= 0xdf;
    ui_cardslot_flags.b.ncc_call_req_flags &= 0xbf;
    if (!(terminal_status & 0x10))
        svc_fault_clear_due = 1;
}

void service_limited_ui_resume(void)
{
    if (!(ui_cardslot_flags.b.lo & 8) || (ncc_dla_state_flags.b.craft_call_mode_flags & 1)) {
        service_op_mode_recalc();
        if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20))
            ncc_dla_state_flags.b.craft_call_mode_flags |= 0x20;
        service_ui_enable_apply();
    }
}

void service_msg_by_mode(uint8_t m)
{
    uint8_t  code;
    uint16_t val;

    if (ui_cardslot_flags.b.lo & 8) {
        if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 1))
            goto L2;
    }
    if ((terminal_status & 0xf0) == 0)
        goto L2;
    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20))
        goto L3;
L2:
    if (call_mode_flags_985c & 1) {
        service_msg_prev_code = 6;
        if (service_limited_flag && call_state == 0x0d)
            return;
    } else {
        service_msg_prev_code = 0;
        return;
    }
L3:
    if (m & 1)
        config_sel_init_b();
    if (m & 0x88) {
        if (!(input_status_b4c4 & 1) || (ui_cardslot_flags.b.lo & 8)) {
            if (call_mode_flags_985c & 1) {
                code = 6;
                val = 0x46;
            } else {
                code = 1;
                val = 0x1c;
            }
        } else if (ncc_dla_state_flags.b.lo & 1) {
            if (config_image.sig2 == 0x1f2e) {
                code = 2;
                val = 0x23;
            } else {
                code = 5;
                val = 0xff;
            }
        } else if (config_image.sig2 == 0x1f2e) {
            code = 3;
            val = 0x23;
        } else {
            code = 4;
            val = 0x22;
        }
        if (m == 8 || code != service_msg_prev_code) {
            service_msg_display(val);
            service_msg_prev_code = code;
            if (service_msg_prev_code == 3)
                task_set_flags(0x15, 2, ui_menu_timeout_ticks);
            return;
        }
    }
    if ((m & 2) && service_msg_prev_code == 3) {
        if (service_msg_code == 0x23)
            service_msg_display(0x22);
        else
            service_msg_display(0x23);
        task_set_flags(0x15, 2, ui_menu_timeout_ticks);
    } else if ((m & 1) || ((m & 4) && service_msg_prev_code == 1))
        service_msg_display(service_msg_code);
}

void service_msg_display(uint16_t a)
{
    service_msg_code = a;
    if (service_msg_code != 0xff) {
        if (a == 0x46) {
            if (call_input_mode == 0) {
                ui_state_set_clear_aux(0x46);
                rate_msg_stop();
            } else {
                task_clear_flags(0x13, 4);
                ui_state_set(0x45);
            }
        } else
            ui_state_set(a);
    } else
        vfd_clear_screen();
    switch (service_msg_code) {
    case 0x1c:
        if (ui_cardslot_flags.b.lo & 1) {
            vfd_set_cursor(5);
            if (rtc_date_time_bytes.raw[0] >= 100) {
                vfd_put_char(0x32);
                vfd_put_char(0x30);
            } else {
                vfd_put_char(0x31);
                vfd_put_char(0x39);
            }
            vfd_put_int_base(rtc_date_time_bytes.raw[0] % 100, 10, 2);
            vfd_put_char(0x2d);
            vfd_put_int_base(rtc_date_time_bytes.f.rtc_month, 10, 2);
            vfd_put_char(0x2d);
            vfd_put_int_base(rtc_date_time_bytes.f.rtc_day, 10, 2);
        }
        break;
    case 0x23:
        vfd_ctrl_cmd(0x16, 0);
        vfd_ctrl_cmd(0x16, 0x13);
        vfd_ctrl_cmd(0x16, 0x14);
        vfd_ctrl_cmd(0x16, 0x27);
        break;
    }
}

void service_msg_language_cycle(void)
{
    config_sel_cycle_next_b();
    if (config_sel_msg_current != config_sel_pick_first_b())
        task_set_flags(0x15, 1, service_msg_language_timeout);
    service_msg_display(service_msg_code);
}

void service_mem_bad_enter(void)
{
    rec_b2d8_hdr.w = 0;
    rec_b2d6_hdr.w = 0;
    call_stats_record_ptr.w = 0;
    index_image_valid = 0;
    rec_b2d2_hdr.w = 0;
    ui_mode_phase_request = 0;
}

void service_noop_stub(void) { }

void service_oos_enter(void)
{
    ncc_dla_state_flags.b.craft_call_mode_flags &= 0xfb;
    swipe_state_clear();
    if ((ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) || service_limited_flag) {
        call_end_periph_ph_teardown(service_limited_flag);
        dtmf_event_flags_update(4);
    }
    ncc_dla_state_flags.b.craft_call_mode_flags &= 0xdf;
    ui_mode_phase_request = 0;
    ui_cardslot_flags.b.ncc_call_req_flags &= 0xbf;
    if (!(terminal_status & 0x10)) {
        svc_fault_clear_due = 1;
        if (service_limited_flag == 0)
            cmd_cursor_rescan_hdlr_0e();
    }
}

void service_oos_leave(void)
{
    if (!(ui_cardslot_flags.b.lo & 8) || (ncc_dla_state_flags.b.craft_call_mode_flags & 1)) {
        if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)) {
            ncc_dla_state_flags.b.craft_call_mode_flags |= 0x20;
            service_op_mode_recalc();
            if ((call_mode_flags_985c & 1) && (terminal_status & 3) == 3 && svc_fault_clear_due == 1)
                ui_mode_phase_request = 3;
            service_ui_enable_apply();
        }
    }
}

void service_ui_enable_apply(void)
{
    if (ui_mode_phase_request != 3) {
        ncc_dla_state_flags.b.craft_call_mode_flags |= 4;
        context_push(0x16, 0x80, 0);
    }
    if (service_limited_flag == 0 || (ui_cardslot_flags.b.ncc_call_req_flags & 0x40))
        swipe_state_clear();
    if (service_limited_flag == 0 && svc_fault_clear_due == 1) {
        if ((terminal_status & 3) == 0 && !(boot_state_tab_master.ev_latched.svc_ui_status_flags & 1)) {
            term_all_clear_pending_set();
            svc_fault_clear_due = 0;
        }
        if (line_call_step_counter >= line_call_step_retry_limit) {
            line_call_step_counter = 0;
            event_flag_update(0x22, 0, 0);
        }
    }
    call_end_disp_by_flag_arg(service_limited_flag);
    dtmf_sess_event_flags_hdlr(9);
    ui_cardslot_flags.b.ncc_call_req_flags &= 0xbf;
}

void service_degrade_enter(void)
{
    service_op_mode_recalc();
    if (craft_session_active == 0) {
        task_signal_grp(0x10, 0x4000);
        if (!(terminal_status & 0x10))
            svc_fault_clear_due = 1;
    }
}

void service_degrade_leave(uint8_t m)
{
    service_op_mode_recalc();
    if (craft_session_active == 0) {
        if (ui_mode_phase_request != 3 && !(ncc_dla_state_flags.b.craft_call_mode_flags & 4)) {
            ncc_dla_state_flags.b.craft_call_mode_flags |= 4;
            context_push(0x16, 0x80, 0);
            task_or_byte6(0x10, 0x40);
        }
        task_signal_grp(0x10, 0x4000);
        if (svc_fault_clear_due == 1) {
            term_all_clear_pending_set();
            if ((m & 2) && !(terminal_status & 2) && !(terminal_status & 0x40)) {
                if (!(m & 1) || (terminal_status & 1) || (terminal_status & 0x40))
                    all_clear_event_post();
            }
            svc_fault_clear_due = 0;
        }
    }
}

void service_op_mode_recalc(void)
{
    uint8_t t;
    t = install_status_tbl_2465[config_image.install_mode] & ~(terminal_status & 3);
    ui_mode_phase_request = install_status_tbl_2465[t];
}

void eeprom_wr_done_stat_refresh(void)
{
    ui_cardslot_flags.b.lo &= 0xbf;
    if (config_image.sig2 == 0x1f2e)
        term_fault_word_b.b.craft_change_flags &= 0xfb;
    else
        term_fault_word_b.b.craft_change_flags |= 4;
    stat_flags_update_by_op(0, 0);
}

void term_all_clear_pending_set(void)
{
    if ((terminal_status & 3) == 0 && try_func_4300_codes_82_85())
        all_clear_pending = 1;
}

void all_clear_pending_clear(void)
{
    all_clear_pending = 0;
}

void all_clear_event_post(void)
{
    if (all_clear_pending) {
        event_flag_update(0x63, 1, 0);
        all_clear_pending = 0;
    }
}

uint8_t try_func_4300_codes_82_85(void)
{
    uint8_t r = 1;
    if (bitmap_b4c1_test_bit(0x82) || bitmap_b4c1_test_bit(0x83) || bitmap_b4c1_test_bit(0x84) || bitmap_b4c1_test_bit(0x85))
        r = 0;
    return r;
}
