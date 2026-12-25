/* LINDIAL.C -- Line call step, dial string prepare, dial number select/load.
 * Window 21, logical 6DE8-75D8; 5 C function(s).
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
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "BANK_21_.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "PERIPH.H"
#include "DIGPACK.H"
#include "EVTFLAG.H"
#include "KTIME.H"
#include "LINDIAL.H"
#include "LINEND.H"
#include "PERTXQ.H"
/* prototypes from KIPC.H, LINCTL.H, MDMREG.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern uint8_t line_timeout_200tick_check(uint8_t flags);
extern void modem_opt_write(void);   /* hand asm, ASM/MDMREG_3.ASI */
extern void modem_set_transmit(void);   /* hand asm, ASM/MDMREG_7.ASI */
extern void modem_write_cr1_08_cr0_1b(void);   /* hand asm, ASM/MDMREG_6.ASI */
extern void p40_set_bits_0_1_2(void);
extern void slot_disarm(uint8_t idx);
extern void task_signal_grp(uint8_t task, uint16_t flags);   /* hand asm, RESIDENT/KIPC.ASM */












/* ---- functions this module calls ---- */
extern void call_tone_state_b_set_flag_alt2(uint8_t *p);
extern void call_tone_state_b_set_flag_alt(uint16_t a);
extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void * memset();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void modem_regs_init_full(void);
extern void nibble_unpack_alt(uint16_t a, uint16_t b, uint16_t c);
extern void slot_arm(uint16_t a, uint16_t b, uint16_t c);
extern void task_clear_byte6(uint16_t a, uint16_t b);
extern void task_clear_flags(uint16_t a, uint16_t b);
extern void task_or_byte6(uint16_t a, uint16_t b);
extern void task_set_flags_cur(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
uint16_t line_call_step(uint8_t unused);
void line_call_prep_dial_string(void);
void call_select_dial_number(void);
void dial_number_load_by_flag(void);
void dial_cnt_thresh_flag_update(void);

uint16_t line_call_step(uint8_t unused)
{
    if ((event_grp0.b.ctl_events & 2) && line_call_state != 2) {
        if (line_call_state == 7 || tick_elapsed(line_call_step_tick) > 500)
            craft_op_msg_index = 6;
        else
            craft_op_msg_index = 5;
        line_event_notify(13);
        task_signal_grp(8, 0x10);
    } else {
        switch (line_call_state) {
        case 0:
            if (dla_handoff_status) {
                task_or_byte6(7, 2);
                break;
            }
            if ((event_grp23.w & 0x8000) || (event_grp0.b.ctl_events & 4) || (event_grp0.b.line_call_status_flags & 2)) {
                task_clear_byte6(7, 2);
                if (!line_timeout_200tick_check(0x40))
                    break;
                p40_set_bits_0_1_2();
                dla_handoff_status = 1;
                task_set_flags_cur(1, cfg_task_evt_flags_1);
                slot_armed_mask = 0;
                line_event_notify(3);
                line_call_state = 1;
                break;
            }
            error_report(0x49);
            error_report(0x2030);
            craft_op_msg_index = 10;
            task_signal_grp(8, 0x10);
            break;
        case 1:
            if (event_grp0.b.ctl_events & 1) {
                modem_regs_init_full();
                slot_arm(0, 2, 0);
                task_set_flags_cur(2, 0x258);
                line_call_state = 2;
            }
            break;
        case 2:
            if (event_grp23.w & 1) {
                task_set_flags_cur(1, cfg_task_evt_flags_2);
                break;
            }
            if ((event_grp0.b.ctl_events & 2) || (event_grp23.w & 2)) {
                craft_op_msg_index = 1;
                line_event_notify(12);
                task_signal_grp(8, 0x10);
                if (line_call_step_retry_limit == 0)
                    break;
                if (craft_session_active != 1)
                    break;
                line_call_step_counter++;
                if (line_call_step_counter < line_call_step_retry_limit)
                    break;
                event_flag_update(0x22, 1, 0);
                break;
            }
            if (!(event_grp0.b.ctl_events & 1))
                break;
            if (line_call_step_retry_limit && craft_session_active == 1)
                line_call_step_counter = 0;
            task_clear_flags(7, 2);
            if (config_image.sig2 == 0x1f2e)
                line_call_prep_dial_string();
            else
                call_select_dial_number();
            break;
        case 14:
            if (event_grp0.b.line_call_status_flags & 4)
                call_select_dial_number();
            break;
        case 13:
            if (event_grp0.b.line_call_status_flags & 4) {
                dial_number_load_by_flag();
                task_or_byte6(7, 4);
                line_call_state = 3;
            }
            break;
        case 3:
            if (event_grp0.b.line_call_status_flags & 4) {
                task_clear_byte6(7, 4);
                line_event_notify(4);
                slot_arm(0, 2, 1);
                slot_arm(1, 4, 2);
                slot_arm(5, 0x10, 3);
                task_set_flags_cur(2, 0x7d0);
                line_call_state = 5;
            }
            break;
        case 5:
            if (!(event_grp23.w & 1))
                break;
            if (event_grp23.w & 0x2200) {
                slot_disarm(0xff);
                modem_opt_write();
                modem_set_transmit();
                task_set_flags_cur(1, cfg_line_dial_evt_flags_b);
                line_call_state = 8;
                break;
            }
            if (!(event_grp23.w & 0x100))
                break;
            task_set_flags_cur(1, cfg_line_dial_evt_flags_a);
            line_call_retry_count = 0;
            line_call_state = 6;
            break;
        case 6:
            if ((event_grp23.w & 1) && (event_grp23.w & 0x2200)) {
                slot_disarm(0);
                modem_opt_write();
                modem_set_transmit();
                task_set_flags_cur(1, cfg_line_dial_evt_flags_b);
                line_call_state = 8;
                break;
            }
            if (event_grp0.b.ctl_events & 1) {
                if (line_call_retry_count >= cfg_call_retry_limit) {
                    line_event_notify(5);
                    craft_op_msg_index = 2;
                    task_signal_grp(8, 0x10);
                    break;
                }
                line_call_state = 7;
            }
            if ((event_grp23.w & 0x100) && (event_grp23.w & 3))
                line_call_step_tick = tick_get();
            line_call_retry_count++;
            break;
        case 7:
            if ((event_grp23.w & 1) && (event_grp23.w & 0x2200)) {
                slot_disarm(0xff);
                modem_opt_write();
                modem_set_transmit();
                task_set_flags_cur(1, cfg_line_dial_evt_flags_b);
                line_call_state = 8;
                break;
            }
            if (event_grp23.w & 0x103)
                line_call_step_tick = tick_get();
            break;
        case 8:
            if (event_grp0.b.ctl_events & 1) {
                slot_disarm(0xff);
                slot_arm(2, 0x28, 3);
                line_call_state = 10;
            }
            break;
        case 9:
            error_report(0x49);
            error_report(0x2030);
            slot_disarm(0xff);
            slot_arm(2, 8, 4);
            line_call_state = 10;
            break;
        case 10:
            if (event_grp23.w & 1) {
                modem_write_cr1_08_cr0_1b();
                slot_disarm(0xff);
                line_event_notify(6);
                slot_arm(2, 8, 4);
                line_call_state = 11;
                task_set_flags_cur(1, cfg_line_dial_evt_flags_c);
                task_clear_flags(7, 2);
            }
            break;
        case 11:
            if ((event_grp23.w & 2) && (line_call_status_flags_b9c0 & 2)) {
                task_clear_flags(7, 1);
                craft_op_msg_index = 3;
                task_signal_grp(8, 0x10);
                break;
            }
            if (event_grp0.b.ctl_events & 1) {
                task_signal_grp(8, 0x40);
                line_call_state = 12;
            }
            break;
        case 12:
            if ((event_grp23.w & 2) && (line_call_status_flags_b9c0 & 2)) {
                craft_op_msg_index = 3;
                task_signal_grp(8, 0x10);
            }
            break;
        default:
            error_report(0x49);
            error_report(0x2030);
            break;
        }
    }
    return 0;
}

void line_call_prep_dial_string(void)
{
    uint8_t done;

    done = 0;
    memset(dial_session_string_buf, 0, 0x15);
    if (dial_select_flags & 0x40) {
        nibble_unpack(dial_prefix_c_packed, dial_session_string_buf, 0x0c);
        if (dial_session_string_buf[0] & 0xff) {
            call_tone_state_b_set_flag_alt2(dial_session_string_buf);
            line_call_state = 0x0e;
            done = 1;
        }
    }
    if (!done)
        call_select_dial_number();
    task_or_byte6(7, 4);
    slot_disarm(0xff);
}

void call_select_dial_number(void)
{
    uint8_t buf[10];
    uint8_t done;

    done = 0;
    memset(buf, 0, 10);
    memset(dial_session_string_buf, 0, 0x15);
    if ((call_dial_flags_aab9 & 0x10) && dial_flag_interval_cfg)
        dial_cnt_thresh_flag_update();
    if (config_image.sig2 == 0x1f2e) {
        if (dial_select_flags & 0x30) {
            if (ncc_busy_flag_970b && (dial_select_flags & 0x20))
                nibble_unpack(dial_prefix_b_packed, dial_session_string_buf, 8);
            else if (!ncc_busy_flag_970b && (dial_select_flags & 0x10))
                nibble_unpack(dial_prefix_a_packed, dial_session_string_buf, 8);
            if (dial_session_string_buf[0] & 0xff) {
                call_tone_state_b_set_flag_alt2(dial_session_string_buf);
                line_call_state = 0x0d;
                done = 1;
            }
        }
    }
    if (!done) {
        if (config_image.sig2 != 0x1f2e) {
            memcpy(buf, call_dial_number_buf, 10);
            nibble_unpack(buf, dial_session_string_buf, 0x14);
            call_tone_state_b_set_flag_alt2(dial_session_string_buf);
        } else
            dial_number_load_by_flag();
        line_call_state = 3;
    }
    task_or_byte6(7, 4);
    slot_disarm(0xff);
}

void dial_number_load_by_flag(void)
{
    if (ncc_busy_flag_970b != 0)
        nibble_unpack_alt(0xb2b2, 0x9223, 0x14);
    else
        nibble_unpack_alt(0xb2a8, 0x9223, 0x14);
    call_tone_state_b_set_flag_alt(0x9223);
}

void dial_cnt_thresh_flag_update(void)
{
    if (ncc_call_req_active_flag == 1) {
        if (ncc_call_event_counter < dial_flag_interval_cfg) {
            ncc_busy_flag_970b = 0;
        } else if (ncc_call_event_counter >= dial_flag_interval_cfg && (ncc_call_event_counter % dial_flag_interval_cfg) == 0 && ncc_busy_flag_970b == 0) {
            ncc_busy_flag_970b = 1;
        } else if (ncc_call_event_counter >= dial_flag_interval_cfg && (ncc_call_event_counter % dial_flag_interval_cfg) == 0 && ncc_busy_flag_970b == 1) {
            ncc_busy_flag_970b = 0;
        }
    } else {
        if (ncc_call_event_counter < dial_flag_interval_cfg) {
            ncc_busy_flag_970b = 0;
        } else if (ncc_call_event_counter >= dial_flag_interval_cfg && ncc_call_idle_counter_b >= dial_flag_interval_cfg) {
            ncc_busy_flag_970b = 1;
        } else if (ncc_call_event_counter >= dial_flag_interval_cfg && ncc_call_idle_counter_b < dial_flag_interval_cfg) {
            if ((ncc_call_req_pend & 0x20) != 0 && (ncc_call_req_pend & 0x700) == 0)
                ncc_busy_flag_970b = 0;
            else
                ncc_busy_flag_970b = 1;
        }
    }
}
