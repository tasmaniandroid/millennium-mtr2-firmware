/* CALEVDSP.C -- Call state event dispatch and end check dispatch; call charge commit sequence. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 2a, logical 7482-78E2; 3 C function(s).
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
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "PERIPH.H"
#include "UI.H"
#include "AUXDEV.H"
#include "CALCDRPF.H"
#include "CALDIGCP.H"
#include "CALEVDSP.H"
#include "CALPHNRM.H"
#include "CALPOST.H"
#include "CALREC.H"
#include "CALSTATE.H"
#include "CALWTMR.H"
#include "KTIME.H"
#include "LRCSTATE.H"
#include "PERLINK.H"
#include "RATMSG.H"
#include "RATTARIF.H"
#include "SWPCTL.H"
#include "SWPSTATE.H"
#include "UISTATE.H"
/* prototypes from CALPHVAL.H, CDRREC.H, DTMEVT.H, KIPC.H, PERTXQ.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_clear_byte6(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_or_byte6(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */





/* ---- functions this module calls ---- */
extern void call_phase_nibble_validate(uint16_t a, uint16_t b);
extern void  cdr_close_record_commit();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void dtmf_event_flags_update(uint16_t a);
extern void periph_txq_put_char(uint8_t code);
extern void task_block(uint8_t t);

/* ---- functions defined in this module ---- */
void call_charge_commit_seq(void);
void call_state_event_dispatch(void);
void call_end_disp_by_flag_arg(uint8_t arg);

void call_charge_commit_seq(void)
{
    aux_dev_shutdown_clear_bufs();
    if (call_charge_commit_state == 0) {
        call_charge_commit_state = 1;
        if (call_period_timer_armed == 1 && call_sub_state == 0x23) {
            while (call_msg_remaining_i16 <= 0 && !(ui_prompt_mode_flags & 0x10))
                tariff_table_fsm_step(0x83);
            call_charge_accum_a += call_charge_pending;
        }
    }
    if (call_charge_commit_state == 1) {
        sched_lock();
        if ((call_sub_state == 0x12 || call_sub_state == 0x23)
            && (!(ui_prompt_mode_flags & 8) || (call_msg_remaining_i16 <= 0 && !(ui_prompt_mode_flags & 0x10)))) {
            call_credit_remaining -= call_tariff_rate_amount;
            call_charge_accum_b += call_tariff_rate_amount;
        } else if (call_sub_state == 0x36 && (call_dial_flags_aab9 & 0x40)) {
            call_charge_accum_b += call_tariff_rate_amount;
        }
        call_charge_commit_state = 2;
        sched_unlock();
        if (call_flags_9466 & 0x40) {
            call_phase_nibble_validate(2, 0x10);
            call_slot_busy_check();
        } else {
            if (call_flags_a & 1)
                call_phase_nibble_validate(2, 5);
            call_phase_nibble_validate(1, 0);
            call_slot_busy_check();
        }
    }
    if (call_charge_commit_state == 2) {
        cdr_close_record_commit(0);
        ui_prompt_mode_flags &= 1;
        call_state = (craft_session_active == 0) ? 0 : 0x0e;
        call_charge_commit_state = 0;
    }
    call_sub_state_norm_group();
}

void call_state_event_dispatch(void)
{
    aux_dev_latch43_reset();
    switch (call_state_mode_flags & 3) {
    case 0:
    case 1:
        periph_cmd_start_by_bits(1);
        call_state_post_disp();
        ui_call_screen_state = 0;
        if (craft_session_active == 0) {
            call_state = 1;
            call_event_dispatch_switch(1);
        } else {
            periph_txq_put_char(0x32);
            call_state = 0x11;
            ui_screen_enter_idle_by_sel(5);
        }
        periph_txq_put_char(0x2d);
        break;
    case 2:
        call_state = 0x0d;
        dtmf_event_flags_update(1);
        rate_msg_stop();
        if ((call_state_mode_flags & 0x0c) == 8) {
            call_tone_state = 2;
            call_tone_step = 8;
        } else {
            call_tone_state = 1;
            call_tone_step = 9;
        }
        if (call_state_mode_flags & 0x20) {
            call_flags_a = 0x20;
            call_sub_state = 0;
            task_block(0x1c);
            if (call_phase == 2 || call_phase == 3) {
                periph_cmd_start_by_bits(1);
                periph_phase_request_push(2);
            }
            call_phase = ui_mode_phase_request;
            ui_screen_enter_idle_by_sel(0);
            ui_call_screen_state = 0;
            swipe_reset_restart_dma();
        } else {
            switch (call_phase) {
            case 2:
                task_or_byte6(0x1c, 0x40);
                periph_phase_request_push(6);
                ui_screen_enter_idle_by_sel(3);
                break;
            case 1:
                task_signal(0x1c, 0x200);
                ui_screen_enter_idle_by_sel(2);
                break;
            case 3:
                if ((call_flags_a & 1) || call_mode_9465 == 0x27 || call_mode_9465 == 0x28) {
                    periph_phase_request_push(3);
                    ui_screen_enter_idle_by_sel(4);
                } else if (ui_prompt_mode_flags & 8) {
                    periph_phase_request_push(3);
                    call_phase_epilogue();
                } else {
                    ui_screen_enter_idle_by_sel(1);
                    call_wait_tmr_poll_tariff();
                    if (!(provision_table_checksum.periph_validator_status_flags & 4) && !(ui_prompt_mode_flags & 0x30) && !(terminal_status & 4))
                        periph_phase_request_push(6);
                }
                break;
            case 0x10:
                if (call_flags_a & 1) {
                    ui_screen_enter_idle_by_sel(7);
                } else {
                    task_or_byte6(0x1c, 0x40);
                    task_signal(0x1c, 0x200);
                    ui_prompt_mode_flags |= 0x0800;
                    ui_screen_enter_idle_by_sel(6);
                }
                break;
            }
        }
        if (call_phase != 2 && call_phase != 0x10)
            lrec_clear();
        if (call_phase == 1) {
            task_block(0x1c);
            task_clear_byte6(9, 0x20);
        }
        if (call_phase == 2 || call_phase == 1) {
            if (dial_pack_state_9582 == 0)
                task_or_byte6(9, 0x40);
            if (dial_pack_state_9582 != 2)
                swipe_rx_set_enable();
        }
        dla_handoff_flags |= 1;
        break;
    case 3:
        dtmf_event_flags_update(1);
        call_sub_state = 0;
        task_block(0x1c);
        if (call_phase == 2 || call_phase == 3) {
            periph_cmd_start_by_bits(1);
            periph_phase_request_push(2);
        }
        ui_call_screen_state = 0;
        call_state = 0x10;
        ui_screen_id = 0x0b;
        call_tone_state = 1;
        call_tone_step = 9;
        dla_handoff_flags |= 1;
        break;
    }
}

void call_end_disp_by_flag_arg(uint8_t arg)
{
    if (ui_cardslot_flags.b.ncc_call_req_flags & 0x40) {
        call_phase_epilogue();
        call_teardown_idle_state();
    } else if (arg) {
        if (call_state == 0x0d) {
            if ((startup_state_flags & 6) == 6)
                ncc_dla_state_flags.b.lo |= 8;
            else
                call_charge_commit_seq();
        } else
            call_charge_commit_state = 0;
        call_state_event_dispatch();
    } else
        call_teardown_idle_state();
}
