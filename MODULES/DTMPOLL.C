/* DTMPOLL.C -- DTMF code poll and DTMF timeout polls.
 * 2 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void ui_event_handler(uint8_t ev, uint8_t arg);
extern void speech_prompt_reset_on_wait();

#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

#include "CPUZ180.H"
#include "CALWTMR.H"
#include "RTCCAL.H"

/* ---- functions this module calls ---- */

extern uint8_t date_leap_year_offset(uint8_t year);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void task_signal(uint16_t task, uint16_t events);

/* ---- functions defined in this module ---- */
uint8_t aux_dev_dial_classify(uint8_t pos, uint8_t digit);
void dtmf_code_poll(void);

uint8_t aux_dev_dial_classify(uint8_t pos, uint8_t digit)
{
    switch (pos) {
    case 1:
        switch (digit) {
        case 10:
            aux_dev_dial_class |= 1;
            aux_dev_dial_expect_len += 5;
            break;
        case 1:
            aux_dev_dial_class |= 2;
            aux_dev_dial_expect_len += 5;
            break;
        default:
            aux_dev_dial_class |= 0x84;
            aux_dev_dial_expect_len += 7;
            break;
        }
        break;
    case 2:
        switch (digit) {
        case 10:
            if (aux_dev_dial_class & 2) {
                aux_dev_dial_expect_len += 0;
                aux_dev_dial_class |= 8;
            }
            break;
        case 1:
            if (aux_dev_dial_class & 4)
                aux_dev_dial_expect_len += 0;
            else if (aux_dev_dial_class & 1) {
                aux_dev_dial_class |= 0xa0;
                aux_dev_dial_expect_len += 2;
            }
            break;
        default:
            if (!(aux_dev_dial_class & 4)) {
                if (aux_dev_dial_class & 2) {
                    aux_dev_dial_class |= 0x90;
                    aux_dev_dial_expect_len += 6;
                } else if (aux_dev_dial_class & 1) {
                    aux_dev_dial_class |= 0x80;
                    aux_dev_dial_expect_len += 2;
                }
            }
            break;
        }
        break;
    case 3:
        switch (digit) {
        case 1:
            aux_dev_dial_class |= 0x40;
            aux_dev_dial_expect_len += 2;
            break;
        }
        break;
    }
    if (pos > 3 && (aux_dev_dial_class & 8) && !(aux_dev_dial_class & 0x80)) {
        if (aux_dev_dial_class & 0x40) {
            if (pos > 7) {
                if (pos == 8)
                    aux_dev_dial_classify(1, digit);
                else if (pos == 9)
                    aux_dev_dial_classify(2, digit);
                else if (pos == 10)
                    aux_dev_dial_classify(3, digit);
            }
        } else if (pos > 5) {
            if (pos == 6)
                aux_dev_dial_classify(1, digit);
            else if (pos == 7)
                aux_dev_dial_classify(2, digit);
            else if (pos == 8)
                aux_dev_dial_classify(3, digit);
        }
    }
    return aux_dev_dial_class;
}

void dtmf_code_poll(void)
{
    uint8_t v;
    uint8_t d;
    if (aux_dev_capture_active_flag) {
        v = inp(0x41);
        if (v & 0x20) {
            if (aux_dev_capture_phase == 0) {
                if (aux_dev_capture_armed_flag == 1) {
                    d = v & 0x0f;
                    if (aux_dev_digit_count < 0x1d) {
                        *aux_dev_dtmf_wr_ptr_c++ = d, aux_dev_digit_count++;
                        if (!(aux_dev_dial_class & 0x80))
                            aux_dev_dial_classify(aux_dev_digit_count, d);
                    }
                    if (!(aux_dev_state_flags & 1)) {
                        aux_dev_state_flags |= 1;
                        speech_prompt_reset_on_wait();
                    }
                    aux_dev_state_flags |= 2;
                    aux_dev_capture_armed_flag = 0;
                    aux_dev_capture_tick_count = 0;
                }
            } else if (aux_dev_capture_phase == 1) {
                if (aux_dev_capture_armed_flag == 1) {
                    if (aux_dev_number_len_c == 0xffff)
                        aux_dev_number_len_c = aux_dev_capture_tick_count;
                    d = v & 0x0f;
                    if (aux_dev_digit_count < 0x15)
                        *aux_dev_91a0.p++ = d, aux_dev_digit_count++;
                    aux_dev_state_flags |= 4;
                    aux_dev_capture_armed_flag = 0;
                    aux_dev_capture_tick_count = 0;
                    ui_event_handler(0x10, 0);
                }
            } else if (aux_dev_capture_phase == 2) {
                if (aux_dev_capture_armed_flag == 1) {
                    if (aux_dev_number_len_b == 0xffff)
                        aux_dev_number_len_b = aux_dev_capture_tick_count;
                    d = v & 0x0f;
                    if (aux_dev_digit_count < 0x15)
                        *aux_dev_dtmf_wr_ptr_b++ = d, aux_dev_digit_count++;
                    aux_dev_state_flags |= 8;
                    aux_dev_capture_armed_flag = 0;
                    aux_dev_capture_tick_count = 0;
                    ui_event_handler(0x10, 0);
                }
            } else if (aux_dev_capture_phase == 3) {
                if (aux_dev_capture_armed_flag == 1) {
                    if (aux_dev_number_len_a == 0xffff)
                        aux_dev_number_len_a = aux_dev_capture_tick_count;
                    d = v & 0x0f;
                    if (aux_dev_digit_count < 0x15)
                        *aux_dev_dtmf_wr_ptr_a++ = d, aux_dev_digit_count++;
                    aux_dev_state_flags |= 0x10;
                    aux_dev_capture_armed_flag = 0;
                    aux_dev_capture_tick_count = 0;
                    ui_event_handler(0x10, 0);
                }
            }
        } else {
            if (aux_dev_capture_phase == 0) {
                if (!aux_dev_capture_armed_flag)
                    aux_dev_capture_armed_flag = 1;
                if (aux_dev_state_flags & 2) {
                    aux_dev_capture_tick_count++;
                    if ((aux_dev_digit_count >= aux_dev_dial_expect_len
                            && aux_dev_capture_tick_count >= aux_dev_capture_threshold_b)
                        || (aux_dev_digit_count > 0 && aux_dev_digit_count < aux_dev_dial_expect_len
                            && aux_dev_capture_tick_count >= 0x1f4)) {
                        *aux_dev_dtmf_wr_ptr_c = 0;
                        aux_dev_dtmf_wr_ptr_c = aux_dev_dtmf_buf_d;
                        task_signal(TASK_CALL_STATE_EVENT, 2);
                        aux_dev_capture_phase = 1;
                        aux_dev_digit_count = 0;
                    }
                } else {
                    aux_dev_capture_tick_count++;
                    if (aux_dev_capture_tick_count >= 0x4b0) {
                        aux_dev_capture_active_flag = 0;
                        ui_event_handler(4, 0);
                    }
                }
            } else if (aux_dev_capture_phase == 1) {
                if (!aux_dev_capture_armed_flag)
                    aux_dev_capture_armed_flag = 1;
                if (aux_dev_state_flags & 4) {
                    aux_dev_capture_tick_count++;
                    if (aux_dev_capture_tick_count >= aux_dev_capture_threshold_b) {
                        *aux_dev_91a0.p = 0;
                        aux_dev_91a0.p = aux_dev_dtmf_buf_c;
                        aux_dev_capture_phase = 2;
                        aux_dev_digit_count = 0;
                    }
                } else {
                    aux_dev_capture_tick_count++;
                    if (ui_dial_flags & 0x200) {
                        if (aux_dev_capture_tick_count >= aux_dev_capture_threshold_a) {
                            aux_dev_capture_active_flag = 0;
                            task_signal(TASK_CALL_STATE_EVENT, 4);
                        }
                    } else if (!(ui_dial_flags & 0x1000)) {
                        aux_dev_capture_active_flag = 0;
                        task_signal(TASK_CALL_STATE_EVENT, 4);
                    }
                }
            } else if (aux_dev_capture_phase == 2) {
                if (!aux_dev_capture_armed_flag)
                    aux_dev_capture_armed_flag = 1;
                if (aux_dev_state_flags & 8) {
                    aux_dev_capture_tick_count++;
                    if (aux_dev_capture_tick_count >= aux_dev_capture_threshold_b) {
                        *aux_dev_dtmf_wr_ptr_b = 0;
                        aux_dev_dtmf_wr_ptr_b = aux_dev_dtmf_buf_b;
                        aux_dev_capture_phase = 3;
                        aux_dev_digit_count = 0;
                        if (ui_dial_flags & 0x10) {
                            aux_dev_capture_active_flag = 0;
                            task_signal(TASK_CALL_STATE_EVENT, 4);
                        }
                    }
                } else {
                    aux_dev_capture_tick_count++;
                    if (aux_dev_capture_tick_count >= aux_dev_capture_threshold_a) {
                        aux_dev_capture_active_flag = 0;
                        task_signal(TASK_CALL_STATE_EVENT, 4);
                    }
                }
            } else if (aux_dev_capture_phase == 3) {
                if (!aux_dev_capture_armed_flag)
                    aux_dev_capture_armed_flag = 1;
                if (aux_dev_state_flags & 0x10) {
                    aux_dev_capture_tick_count++;
                    if (aux_dev_capture_tick_count >= aux_dev_capture_threshold_b) {
                        *aux_dev_dtmf_wr_ptr_a = 0;
                        aux_dev_dtmf_wr_ptr_a = aux_dev_dtmf_buf_a;
                        aux_dev_capture_phase = 4;
                        aux_dev_digit_count = 0;
                    }
                } else {
                    aux_dev_capture_tick_count++;
                    if (aux_dev_capture_tick_count >= aux_dev_capture_threshold_a) {
                        aux_dev_capture_active_flag = 0;
                        task_signal(TASK_CALL_STATE_EVENT, 4);
                    }
                }
            } else {
                aux_dev_capture_tick_count++;
                if (aux_dev_capture_tick_count >= aux_dev_capture_threshold_b) {
                    aux_dev_capture_active_flag = 0;
                    task_signal(TASK_CALL_STATE_EVENT, 4);
                }
            }
        }
    }
}
