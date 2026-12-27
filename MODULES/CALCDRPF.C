/* CALCDRPF.C -- Call CDR pending flag arm, tone, answer established, status codes; call phase epilogue. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * 8 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "AUXDEV.H"
#include "CALCDRPF.H"
#include "CALEV44.H"
#include "CALEVDSP.H"
#include "CALPOST.H"
#include "CALSTATE.H"
#include "CALSTEP.H"
#include "KIPC.H"
#include "KTIME.H"
#include "LRCSTATE.H"
#include "PERTXQ.H"
#include "TMRSLOT.H"
/* prototypes from BUFRING.H, CALPHVAL.H, CDRREC.H, LINCTL.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void cdr_call_record_build(uint32_t arg);
extern void cdr_open_record_stage(void);
extern void slot_disarm(uint8_t idx);

/* ---- functions this module calls ---- */
extern void __di(void);
extern void call_phase_nibble_validate(uint16_t a, uint16_t b);
extern void cdr_close_record_commit(uint16_t a);
extern void io_port_store_byte(uint16_t port, uint16_t val);
extern void periph_txq_put_char_alt2(uint8_t code);
extern uint8_t periph_txq_put_char(uint8_t ch);
extern void slot_arm(uint16_t a, uint16_t b, uint16_t c);

/* ---- functions defined in this module ---- */
void call_phase_epilogue(void);
void call_cdr_pending_flag_arm(void);
void call_tone(uint8_t ev);
uint16_t call_tone_step_event_handler(uint16_t ev);
void call_port40_bit0_set(void);
void pulse_interval_classify(void);
void call_answer_estab_open(void);
uint8_t call_status_code(void);

void call_phase_epilogue(void)
{
    call_period_timer_armed = 0;
    call_state_post_disp();
    if (call_state == 0x0d) {
        call_charge_commit_seq();
        if (call_state == 0x0e)
            call_phase_nibble_validate(0x10, 0);
    } else {
        call_mode_9465 = (call_mode_9465 & 0xf0) | 2;
    }
    cdr_close_record_commit(0);
    periph_txq_put_char(0x40);
    periph_txq_put_char(0x2d);
    periph_txq_put_char(0x27);
    periph_txq_put_char(0x2a);
    switch (call_phase) {
    case 0x10:
        lrec_clear();
        cardslot_clear_tsvalid_call();
        task_signal(TASK_UI_CALL_INPUT, 0x8000);
        break;
    case 3:
        task_signal(TASK_UI_CALL_EVENT, 0x8000);
        break;
    default:
        task_signal(TASK_UI_CALL_SCREEN, 0x8000);
        break;
    }
}

void call_cdr_pending_flag_arm(void)
{
    if (call_type_is_special(call_mode_9465) && (ring_flags_a829 & 0x0d))
        cdr_pending_flag_991f = 1;
    if (call_mode_9465 == 0x33 && (ring_flags_a829 & 5))
        cdr_pending_flag_991f = 1;
}

void call_tone(uint8_t ev)
{
    switch (call_tone_state) {
    case 1:
        if (ev & 4)
            call_tone_step = 2;
        if (ev & 1) {
            periph_txq_put_char_alt2(0x2b);
            periph_txq_put_char_alt2(0x26);
            if (call_state == 0x10) {
                periph_txq_put_char_alt2(0x2d);
                periph_txq_put_char_alt2(0x43);
            } else {
                call_evcode_44_46_by_arg(1);
                periph_txq_put_char_alt2(0x2e);
                if (call_flags_a & 2) {
                    call_cdr_pending_flag_arm();
                    cdr_call_record_build(0);
                    call_open_count_a++;
                    cnt_9473++;
                } else {
                    cdr_open_record_stage();
                }
                call_state = 0x0d;
                task_signal(TASK_CALL_UI_EVENTS, 4);
                task_signal(TASK_RATE_MSG, 0x10);
            }
            task_set_flags(TASK_CALL_TONE, 1, route_entry_pool.f.call_tone_timeout);
            call_tone_step = 6;
        }
        break;
    case 2:
        if (ev & 4) {
            task_set_flags(TASK_CALL_TONE, 1, route_entry_pool.f.call_tone_timeout);
            call_tone_step = 3;
        }
        if (ev & 1) {
            if (ev & 2) {
                periph_txq_put_char_alt2(0x2b);
                call_tone_step = 5;
                call_state = 0x0d;
                task_signal(TASK_RATE_MSG, 0x10);
            } else {
                call_tone_step = 4;
                call_state = 0x0c;
            }
            if (!(*(volatile uint8_t *)(uintptr_t)(line_rec_cur_ptr.w + 2) & 0x80))
                periph_txq_put_char_alt2(0x26);
            task_set_flags(TASK_CALL_TONE, 1, route_entry_pool.f.call_tone_timeout);
        }
        break;
    default:
        error_report(0x53);
        error_report(0x2030);
        call_event_dispatch_switch(1);
        call_reset_to_idle();
    }
    call_tone_pending_flag = 0;
}

uint16_t call_tone_step_event_handler(uint16_t ev)
{
    uint16_t el = 0;
    uint8_t  ok = 0;
    uint32_t tmp;

    if (event_grp0.b.ctl_events & 2)
        call_phase_epilogue();
    if ((event_grp23.w & 8) && ev == 1)
        task_clear_flags(TASK_CALL_TONE, 2);
    if ((event_grp23.w & 8) && ev == 0) {
        switch (call_tone_step) {
        case 0:
            break;
        case 1: case 2: case 3: case 4: case 5:
        case 6: case 7: case 8: case 9: case 10:
            task_set_flags(TASK_CALL_TONE, 2, call_tone_step_arg_aad5);
            break;
        default:
            error_report(0x53);
            error_report(0x2030);
            call_phase_epilogue();
            break;
        }
    }
    switch (call_tone_step) {
    case 0:
    case 2:
        break;
    case 3:
        if (event_grp0.b.ctl_events & 1)
            call_tone_step = 1;
        break;
    case 1:
        if ((event_grp23.w & 8) && ev == 2) {
            call_evcode_44_46_by_arg(2);
            task_set_flags(TASK_CALL_TONE, 1, route_entry_pool.f.call_tone_timeout_b);
            call_tone_pending_flag = 1;
            call_tone_step = 8;
        }
        break;
    case 4:
        if (event_grp0.b.ctl_events & 1) {
            switch (call_status_code()) {
            case 2:
            case 3:
                call_tone_gap_count_a = call_tone_gap_count_b = call_tone_gap_count_c = 0;
                call_tone_gap_tick = 0;
                break;
            case 4:
                call_tone_gap_count_a = call_tone_gap_count_b = call_tone_gap_count_c = 0;
                call_tone_gap_tick = 0;
                call_port40_bit0_set();
                tone_pulse_seen_flag = 0;
                tone_pulse_elapsed_ticks = tone_gap_elapsed_ticks = 0;
                tone_gap_start_tick_c024 = tone_start_tick_c022 = 999;
                tone_gap_count_b_u32 = tone_gap_count_a_u32 = tone_gap_count_small = 0;
                tone_prev_count_c018 = 0;
                tone_step_reserved_flag_c017 = 0;
                slot_arm(0, 2, 1);
                task_set_flags(TASK_CALL_TONE, 4, (int16_t)call_tone_step_hold_b * (int16_t)100);
                break;
            case 7:
                if ((call_mode_9465 & 0xf) == 7) {
                    task_set_flags(TASK_CALL_TONE, 4, 0x1c2);
                    tone_step_reserved_flag_c017 = 0;
                } else {
                    call_port40_bit0_set();
                    tone_pulse_seen_flag = 0;
                    tone_pulse_elapsed_ticks = tone_gap_elapsed_ticks = 0;
                    tone_gap_start_tick_c024 = tone_start_tick_c022 = 999;
                    tone_gap_count_b_u32 = tone_gap_count_a_u32 = tone_gap_count_small = 0;
                    tone_prev_count_c018 = 0;
                    tone_step_reserved_flag_c017 = 0;
                    slot_arm(0, 2, 1);
                    task_set_flags(TASK_CALL_TONE, 4, (int16_t)call_tone_step_hold_a * (int16_t)100);
                }
                break;
            }
            tone_gap_active_flag = 0;
            call_tone_step = 7;
        }
        break;
    case 5:
        if (event_grp0.b.ctl_events & 1) {
            call_tone_step = 8;
            call_evcode_44_46_by_arg(2);
            periph_txq_put_char_alt2(0x2e);
        }
        break;
    case 6:
        if (event_grp0.b.ctl_events & 1)
            call_tone_step = 9;
        break;
    case 7:
        switch (call_status_code()) {
        case 2:
        case 3:
        case 4:
            if (event_grp23.w & 0x100)
                pulse_interval_classify();
            if (event_grp0.b.ctl_events & 8) {
                tone_pulse_seen_flag = 1;
                task_set_flags(TASK_CALL_TONE, 4, 0x1f4);
            }
            if (call_tone_gap_count_a >= 2 || call_tone_gap_count_c >= 4) {
                if (call_tone_gap_count_b != 0 || tick_elapsed(call_tone_gap_tick) > 500)
                    call_answer_estab_open();
            }
            switch (call_status_code()) {
            case 4:
                if ((call_mode_9465 & 0xf) == 7) {
                    if ((event_grp23.w & 8) && ev == 2)
                        tone_step_reserved_flag_c017++;
                    if (event_grp0.b.ctl_events & 8)
                        tone_step_reserved_flag_c017++;
                    if (tone_step_reserved_flag_c017 == 2)
                        call_answer_estab_open();
                } else if ((event_grp23.w & 8) && ev == 2) {
                    tone_gap_active_flag = 1;
                    call_tone_step = 10;
                    periph_txq_put_char_alt2(0x26);
                    periph_txq_put_char_alt2(0x2e);
                    tone_gap_count_small = 0;
                    cdr_open_record_stage();
                    tmp = (uint32_t)call_tone_step_offset_f6 + dl_schedule_timer_arg.l;
                    timer_slot_start(TASK_CALL_TONE, 0x20, 0x10, &tmp, 0, 0);
                    if (tone_pulse_seen_flag)
                        task_set_flags(TASK_CALL_TONE, 4, 1);
                }
                break;
            case 2:
                if ((event_grp23.w & 8) && ev == 2)
                    call_answer_estab_open();
                break;
            case 3:
                if ((event_grp23.w & 8) && ev == 2) {
                    periph_txq_put_char_alt2(0x26);
                    periph_txq_put_char_alt2(0x2e);
                    cdr_open_record_stage();
                    call_tone_step = 10;
                    if (call_mode_flags_9464 & 2) {
                        if (call_tone_step_delay_f7)
                            task_set_flags(TASK_CALL_TONE, 3, (int16_t)call_tone_step_delay_f7 * (int16_t)100);
                        else
                            task_set_flags(TASK_CALL_TONE, 3, 1);
                    } else {
                        if (call_tone_step_delay_c8)
                            task_set_flags(TASK_CALL_TONE, 3, (int16_t)call_tone_step_delay_c8 * (int16_t)100);
                        else
                            task_set_flags(TASK_CALL_TONE, 3, 1);
                    }
                }
                break;
            default:
                error_report(0x53);
                error_report(0x2030);
                call_phase_epilogue();
                break;
            }
            break;
        case 7:
            if ((call_mode_9465 & 0xf) == 7) {
                if ((event_grp23.w & 8) && ev == 2)
                    tone_step_reserved_flag_c017++;
                if (event_grp0.b.ctl_events & 8)
                    tone_step_reserved_flag_c017++;
                if (tone_step_reserved_flag_c017 == 2)
                    call_answer_estab_open();
                break;
            }
            if (event_grp23.w & 0x100)
                pulse_interval_classify();
            if (event_grp0.b.ctl_events & 8) {
                tone_pulse_seen_flag = 1;
                task_set_flags(TASK_CALL_TONE, 4, 0x1f4);
            }
            if ((event_grp23.w & 8) && ev == 2) {
                tone_gap_active_flag = 1;
                call_tone_step = 10;
                periph_txq_put_char_alt2(0x26);
                periph_txq_put_char_alt2(0x2e);
                tone_gap_count_small = 0;
                cdr_open_record_stage();
                tmp = (uint32_t)call_tone_step_offset_f6 + dl_schedule_timer_arg.l;
                timer_slot_start(TASK_CALL_TONE, 0x20, 0x10, &tmp, 0, 0);
                if (tone_pulse_seen_flag)
                    task_set_flags(TASK_CALL_TONE, 4, 1);
            }
            break;
        case 5:
            if ((event_grp23.w & 8) && ev == 2)
                call_answer_estab_open();
            break;
        case 6:
            if ((event_grp23.w & 8) && ev == 2) {
                periph_txq_put_char_alt2(0x26);
                periph_txq_put_char_alt2(0x2e);
                cdr_open_record_stage();
                call_tone_step = 10;
                if (call_mode_flags_9464 & 2) {
                    if (call_tone_step_delay_f7)
                        task_set_flags(TASK_CALL_TONE, 3, (int16_t)call_tone_step_delay_f7 * (int16_t)100);
                    else
                        task_set_flags(TASK_CALL_TONE, 3, 1);
                } else {
                    if (call_tone_step_delay_f5)
                        task_set_flags(TASK_CALL_TONE, 3, (int16_t)call_tone_step_delay_f5 * (int16_t)100);
                    else
                        task_set_flags(TASK_CALL_TONE, 3, 1);
                }
            }
            break;
        default:
            error_report(0x53);
            error_report(0x2030);
            call_phase_epilogue();
            break;
        }
        break;
    case 10:
        if (event_grp23.w & 0x100) {
            pulse_interval_classify();
            if (tone_gap_count_small == 2 && tone_step_reserved_flag_c017 == 0) {
                periph_txq_put_char_alt2(0x27);
                periph_txq_put_char_alt2(0x2d);
                tone_prev_count_c018 = tone_gap_count_small;
                tone_step_reserved_flag_c017 = 1;
                task_set_flags(TASK_CALL_TONE, 1, 0xdc);
            }
        }
        if (event_grp0.b.ctl_events & 1) {
            if (tone_prev_count_c018 == tone_gap_count_small) {
                periph_txq_put_char_alt2(0x26);
                periph_txq_put_char_alt2(0x2e);
                tone_gap_count_small = 0;
                tone_step_reserved_flag_c017 = 0;
            } else {
                periph_txq_put_char_alt2(0x27);
                periph_txq_put_char_alt2(0x2d);
            }
        }
        if (event_grp0.b.ctl_events & 8) {
            el = tick_elapsed(tone_gap_start_tick_c024);
            if (el >= 0x4b && el <= 500 && tone_gap_ok_flag) {
                task_set_flags(TASK_CALL_TONE, 4, 0x96);
                if (tone_gap_active_flag)
                    periph_txq_put_char_alt2(0x27);
            } else {
                slot_disarm(0);
                periph_txq_put_char_alt2(0x26);
                periph_txq_put_char_alt2(0x2e);
                switch (call_status_code()) {
                case 2:
                case 3:
                case 4:
                    if (call_mode_flags_9464 & 2) {
                        if (call_tone_step_delay_f7)
                            task_set_flags(TASK_CALL_TONE, 3, (int16_t)call_tone_step_delay_f7 * (int16_t)100);
                        else
                            ok = 1;
                    } else {
                        if (call_tone_step_delay_c8)
                            task_set_flags(TASK_CALL_TONE, 3, (int16_t)call_tone_step_delay_c8 * (int16_t)100);
                        else
                            ok = 1;
                    }
                    break;
                case 5:
                case 6:
                case 7:
                    if (call_mode_flags_9464 & 2) {
                        if (call_tone_step_delay_f7)
                            task_set_flags(TASK_CALL_TONE, 3, (int16_t)call_tone_step_delay_f7 * (int16_t)100);
                        else
                            ok = 1;
                    } else {
                        if (call_tone_step_delay_f5)
                            task_set_flags(TASK_CALL_TONE, 3, (int16_t)call_tone_step_delay_f5 * (int16_t)100);
                        else
                            ok = 1;
                    }
                    break;
                default:
                    error_report(0x53);
                    error_report(0x2030);
                    call_phase_epilogue();
                    break;
                }
            }
        }
        if ((event_grp0.b.ctl_events & 4) || (event_grp23.w & 0x10) || ok == 1 || (event_grp23.w & 0x20)) {
            timer_cancel(TASK_CALL_TONE, 0x20, 0xc000);
            ok = 0;
            task_clear_flags(TASK_CALL_TONE, 3);
            task_clear_flags(TASK_CALL_TONE, 4);
            call_answer_estab_open();
        }
        break;
    case 8:
        if (event_grp0.b.ctl_events & 1) {
            timer_cancel(TASK_CALL_TONE, 0x20, 0xc000);
            call_tone_pending_flag = 0;
        }
        if (call_tone_pending_flag == 0 && (event_grp23.w & 8) && ev == 2)
            call_phase_epilogue();
        break;
    case 9:
        if ((event_grp23.w & 8) && ev == 2)
            call_phase_epilogue();
        break;
    default:
        error_report(0x53);
        error_report(0x2030);
        call_phase_epilogue();
        break;
    }
    return 0;
}

void call_port40_bit0_set(void)
{
    __di();
    io_port_store_byte(0x40, port40_out_shadow |= 1);
    crit_exit_keep_ix();
}

/* pulse_interval_classify: a pulse routine between call routines -- the ROM places it here (link order kept) */

void pulse_interval_classify(void)
{
    if (event_grp23.w & 1) {
        tone_gap_start_tick_c024 = tick_get();
        tone_gap_ok_flag = 1;
    }
    if (event_grp23.w & 2) {
        tone_gap_ok_flag = 0;
        if (tone_gap_active_flag && tone_gap_count_small < 2)
            periph_txq_put_char_alt2(0x26);
        if (tone_gap_start_tick_c024 != 999) {
            tone_gap_elapsed_ticks = tick_elapsed(tone_gap_start_tick_c024);
            if (tone_gap_elapsed_ticks >= 45 && tone_gap_elapsed_ticks <= 55) {
                tone_pulse_seen_flag = 0;
                if (tone_start_tick_c022 != 999) {
                    tone_pulse_elapsed_ticks = tick_elapsed(tone_start_tick_c022);
                    if (tone_pulse_elapsed_ticks >= 95 && tone_pulse_elapsed_ticks <= 110) {
                        tone_start_tick_c022 = 999;
                        tone_gap_count_small++;
                        call_tone_gap_count_a++;
                        call_tone_gap_tick = tick_get();
                        task_set_flags(TASK_CALL_TONE, 4, 500);
                    } else {
                        tone_start_tick_c022 = tick_get();
                    }
                } else {
                    tone_start_tick_c022 = tick_get();
                    task_set_flags(TASK_CALL_TONE, 4, 500);
                }
            } else if (tone_gap_elapsed_ticks >= 150 && tone_gap_elapsed_ticks <= 600) {
                task_set_flags(TASK_CALL_TONE, 4, 500);
                tone_gap_count_small = 0;
                call_tone_gap_count_b++;
                tone_pulse_seen_flag = 0;
            } else if (tone_gap_elapsed_ticks >= 20 && tone_gap_elapsed_ticks <= 30) {
                tone_gap_count_b_u32++;
                if ((int32_t)tone_gap_count_b_u32 >= 7) {
                    tone_gap_count_b_u32 = 0;
                    task_set_flags(TASK_CALL_TONE, 4, 500);
                }
                call_tone_gap_count_c++;
                call_tone_gap_tick = tick_get();
            } else if (tone_gap_elapsed_ticks >= 55) {
                call_tone_gap_count_b++;
            } else {
                tone_gap_count_a_u32++;
            }
        }
    }
}

void call_answer_estab_open(void)
{
    if (call_flags_a & 2) {
        if (call_msg_digit_buf.cdr_rec_valid_flag == 1)
            cdr_pending_flag_991f = 1;
        call_cdr_pending_flag_arm();
        cdr_call_record_build(0);
        call_open_count_a++;
        cnt_9473++;
    } else {
        cdr_open_record_stage();
    }
    call_evcode_44_46_by_arg(2);
    periph_txq_put_char_alt2(0x26);
    periph_txq_put_char_alt2(0x2e);
    task_set_flags(TASK_CALL_TONE, 1, route_entry_pool.f.call_tone_timeout_b);
    call_tone_pending_flag = 1;
    call_tone_step = 8;
    task_signal(TASK_CALL_UI_EVENTS, 4);
    if (call_mode_busy_flag == 3) {
        task_signal(TASK_CALL_STATE, 0x8000);
    } else if (dial_valid_flag_9476 == 3) {
        task_signal(TASK_CALL_STATE, 0x8000);
    } else {
        call_state = 0x0d;
    }
    if (call_phase != 0x10)
        task_signal(TASK_RATE_MSG, 0x10);
}

uint8_t call_status_code(void)
{
    uint8_t r = 0;

    if (ui_dial_flag0_test()) {
        if (call_tone_step_hold_b == 0)
            r = 2;
        else if (call_tone_step_hold_b == 0xff)
            r = 3;
        else
            r = 4;
    } else {
        if (call_tone_step_hold_a == 0)
            r = 5;
        else if (call_tone_step_hold_a == 0xff)
            r = 6;
        else
            r = 7;
    }
    return r;
}
