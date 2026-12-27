/* CALLOOP.C -- Call input event loop.
 * 1 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
void call_reset_to_idle(void);
extern uint8_t call_charge_tmr_key_fsm();
extern uint8_t idle_notice_key(uint8_t t);
uint8_t call_key_post_if_ready(uint8_t t, uint8_t c);
uint8_t call_dial_flag0_in_phase3(void);
extern uint8_t craft_key_hold_check();
extern uint8_t apdu_op_ret_0_stub_c();

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "APDSESS.H"
#include "AUXCRKEY.H"
#include "AUXSTAGE.H"
#include "BUFRING.H"
#include "CALCHALW.H"
#include "CALEV44.H"
#include "CALEVENT.H"
#include "CALSTATE.H"
#include "CRFMENU.H"
#include "CRFOPS.H"
#include "ERRCTR.H"
#include "HKSTATE.H"
#include "KSCHED.H"
#include "KTIME.H"
#include "LRCSTATE.H"
#include "NCCSESS.H"
#include "PERTXQ.H"
#include "SIOCSIO.H"
#include "TMRSLOT.H"
#include "UIMODE.H"

#undef diag_inc_thunk

#define diag_inc_thunk(a) ncc_diag_inc((uint16_t *)(uintptr_t)(a))

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
uint16_t call_input_event_loop(void);

uint16_t call_input_event_loop(void)
{
    uint8_t c;
    uint16_t p;
    uint8_t t;
    uint8_t r;
    r = 0;
    if (event_grp0.b.ctl_events & 1)
        task10_clear_evt_and_flags();
    if (event_grp23.w & 1) {
        while (call_input_pending_cnt > 0) {
            call_input_pending_dec();
            if ((p = ringbuf_pop_byte(call_input_ringbuf)) != 0xffff) {
                c = (uint8_t)p;
                if (c == 0x60 || c == 0x6c) {
                    craft_session_active = 0;
                    if (periph_main_event_flags & 2) {
                        periph_main_event_flags = 0x10;
                        timer_slot_start(TASK_PERIPH_MAIN, 0x200, 0x108, 5, 0, 0);
                        sig929d_set_bits(TASK_PERIPH_MAIN, 2);
                    }
                } else if (c == 0x62 || c == 0x6e) {
                    craft_session_active = 1;
                    if (ui_dial_flag1_test()) {
                        call_acct_poll_count = call_acct_poll_count + 1;
                        if (call_acct_poll_count > 10) {
                            ram_u8_bf29 = craft_session_active;
                            call_phase_epilogue();
                            return 0;
                        }
                    }
                }
                wdog_strobe();
                switch (c) {
                case 0x20: case 0x3a: case 0x3c: case 0x3e:
                    error_report(0x4043);
                    break;
                case 0x22: case 0x24: case 0x26: case 0x28: case 0x2a: case 0x2c:
                case 0x2e: case 0x30: case 0x32: case 0x34: case 0x36: case 0x38:
                    t = tbl_0bd6[(uint8_t)(c - 0x20) >> 1];
                    r = idle_notice_key(t);
                    if (r)
                        break;
                    craft_key_hold_check(t);
                    r = menu_digit_key_offer(c);
                    if (r)
                        break;
                    if (craft_session_active == 1)
                        r = call_charge_tmr_key_fsm(t);
                    if (r)
                        break;
                    if (craft_session_active == 1) {
                        call_key_post_if_ready(t, c);
                        r = 1;
                    }
                    if (r)
                        break;
                    if (craft_session_active == 0 && ui_dial_flag0_test()) {
                        call_key_post_if_ready(t, c);
                        r = 1;
                    }
                    if (r) {
                    }
                    break;
                case 0x40:
                    dl_settings_load_defaults();
                    break;
                case 0x42:
                    dl_settings_commit();
                    break;
                case 0x44: case 0x46: case 0x48:
                    break;
                case 0x4a:
                    craft_shared_op_restart_wait();
                    break;
                case 0x4c: case 0x4e: case 0x50: case 0x52:
                    break;
                case 0x54:
                    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) || craft_session_active == 0)
                        key_event_disp_by_code(c);
                    break;
                case 0x56:
                    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) || craft_session_active == 0)
                        key_event_disp_by_code(c);
                    break;
                case 0x58:
                    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)) {
                        key_event_disp_by_code(c);
                    } else {
                        if (craft_session_active == 0)
                            key_event_disp_by_code(c);
                        if (craft_session_active == 1 || call_dial_flag0_in_phase3())
                            call_event_entry_not_st12();
                    }
                    break;
                case 0x5a:
                    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)) {
                        key_event_disp_by_code(c);
                    } else {
                        if (craft_session_active == 0)
                            key_event_disp_by_code(c);
                        ui_screen_poll_dispatch();
                        if (ui_dial_flag1_test() && call_state == 0x64) {
                            call_acct_poll_count = call_acct_poll_count + 1;
                            if (call_acct_poll_count > 10)
                                call_phase_epilogue();
                        }
                    }
                    break;
                case 0x5e:
                    call_charge_tmr_key_fsm(0x5e);
                    break;
                case 0x60:
                    key_event_disp_by_code(c);
                    ram_u8_bf29 = 0;
                    ram_u8_bf2a = 0;
                    if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) {
                        if (lrec_cur_id_if_source_is_1() == 0)
                            call_input_wait_flag = 0;
                        else
                            call_input_wait_flag = 1;
                        call_event_dispatch_switch(0);
                    }
                    break;
                case 0x62:
                    key_event_disp_by_code(c);
                    ram_u8_bf29 = 1;
                    ram_u8_bf2a = 0;
                    if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) {
                        if (lrec_cur_id_if_source_is_1() == 0)
                            call_input_wait_flag = 0;
                        else
                            call_input_wait_flag = 1;
                        call_reset_to_idle();
                    }
                    break;
                case 0x64:
                    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)) {
                        key_event_disp_by_code(c);
                    } else {
                        if (craft_session_active == 0)
                            key_event_disp_by_code(c);
                        context_push(TASK_CALL_TONE, 8, 0);
                    }
                    break;
                case 0x66:
                    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)) {
                        key_event_disp_by_code(c);
                    } else {
                        if (craft_session_active == 0)
                            key_event_disp_by_code(c);
                        context_push(TASK_CALL_TONE, 8, 1);
                    }
                    break;
                case 0x68:
                    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)) {
                        key_event_disp_by_code(c);
                    } else {
                        if (craft_session_active == 0)
                            key_event_disp_by_code(c);
                        if (apdu_op_ret_0_stub_c() == 0 && call_event_hold_flag == 0)
                            context_push(TASK_CALL_TONE, 8, 2);
                    }
                    break;
                case 0x6a:
                    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)) {
                        key_event_disp_by_code(c);
                    } else {
                        if (craft_session_active == 0)
                            key_event_disp_by_code(c);
                        if (call_event_hold_flag == 0)
                            context_push(TASK_CALL_TONE, 8, 2);
                        if (apdu_op_ret_0_stub_c()) {
                        }
                    }
                    break;
                case 0x6c:
                    key_event_disp_by_code(c);
                    break;
                case 0x6e:
                    break;
                default:
                    periph_cmd_disp_large(c);
                    break;
                }
            } else {
                error_report(0x4046);
            }
        }
    }
    return 0;
}
