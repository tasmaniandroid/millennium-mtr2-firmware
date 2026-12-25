/* DTMPOLL.C -- DTMF code poll and DTMF timeout polls.
 * Window 00, logical 68EC-6E7C; 3 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern uint8_t port_in(uint16_t port);
extern void aux_dev_latch43_reset();
extern void ui_event_handler(uint8_t a, uint8_t b);
extern void speech_prompt_reset_on_wait();

#include "TIMERREQ.H"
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
#include "DT6.H"
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "Z180.H"









#include "CPUZ180.H"
#include "AUXDEV.H"
#include "CALWTMR.H"
#include "RTCCAL.H"












/* ---- functions this module calls ---- */

uint8_t date_leap_year_offset(uint8_t year);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void task_signal(uint16_t task, uint16_t events);
extern void task_signal_grp(uint16_t task, uint16_t events);

/* ---- functions defined in this module ---- */
void dtmf_code_poll(void);
void dtmf_timeout_poll_a(void);
void dtmf_timeout_poll_b(void);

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
                    if (aux_dev_digit_count < 0x1d)
                        *aux_dev_dtmf_wr_ptr_c++ = d, aux_dev_digit_count++;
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
                    if (aux_dev_number_len_c == 0x64)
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
                    if (aux_dev_number_len_b == 0x64)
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
                    if (aux_dev_number_len_a == 0x64)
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
                    if (aux_dev_capture_tick_count >= aux_dev_capture_threshold_b) {
                        *aux_dev_dtmf_wr_ptr_c = 0;
                        aux_dev_dtmf_wr_ptr_c = aux_dev_dtmf_buf_d;
                        task_signal(0x26, 2);
                        aux_dev_capture_phase = 1;
                        aux_dev_digit_count = 0;
                    }
                } else {
                    aux_dev_capture_tick_count++;
                    if (aux_dev_capture_tick_count >= 0x4b0) {
                        aux_dev_capture_active_flag = 0;
                        aux_dev_latch43_reset();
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
                            task_signal(0x26, 4);
                        }
                    } else if (!(ui_dial_flags & 0x1000)) {
                        aux_dev_capture_active_flag = 0;
                        task_signal(0x26, 4);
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
                            task_signal(0x26, 4);
                        }
                    }
                } else {
                    aux_dev_capture_tick_count++;
                    if (aux_dev_capture_tick_count >= aux_dev_capture_threshold_a) {
                        aux_dev_capture_active_flag = 0;
                        task_signal(0x26, 4);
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
                        task_signal(0x26, 4);
                    }
                }
            } else {
                aux_dev_capture_tick_count++;
                if (aux_dev_capture_tick_count >= aux_dev_capture_threshold_b) {
                    aux_dev_capture_active_flag = 0;
                    task_signal(0x26, 4);
                }
            }
        }
    }
}

void dtmf_timeout_poll_a(void)
{
    uint8_t v;
    uint8_t d;
    if (dtmf_poll_a_pending) {
        v = inp(0x41);
        if (v & 0x20) {
            if (!aux_dev_capture_phase && aux_dev_capture_armed_flag == 1) {
                d = v & 0x0f;
                if (aux_dev_digit_count < 0x15)
                    *aux_dev_91a0.p++ = d, aux_dev_digit_count++;
                aux_dev_state_flags |= 2;
                aux_dev_capture_armed_flag = 0;
                aux_dev_capture_tick_count = 0;
            }
        } else if (!aux_dev_capture_phase) {
            if (!aux_dev_capture_armed_flag)
                aux_dev_capture_armed_flag = 1;
            if (aux_dev_state_flags & 2) {
                aux_dev_capture_tick_count++;
                if (aux_dev_capture_tick_count >= aux_dev_capture_threshold_b) {
                    *aux_dev_91a0.p = 0;
                    aux_dev_91a0.p = dial_digit_save_buf;
                    dtmf_poll_a_pending = 0;
                    task_signal(0x26, 8);
                }
            } else {
                aux_dev_capture_tick_count++;
                if (aux_dev_capture_tick_count >= 0x4b0)
                    dtmf_poll_a_pending = 0;
            }
        }
    }
}

void dtmf_timeout_poll_b(void)
{
    uint8_t v;
    if (dtmf_poll_pending_flag) {
        v = port_in(0x41);
        if (v & 0x20) {
            if (dtmf_poll_b_pending == 1) {
                *dtmf_poll_digit_wr_cursor = v & 0x0f;
                if (*dtmf_poll_digit_wr_cursor == *dtmf_poll_expect_cursor) {
                    dtmf_poll_tick_cnt++;
                    dtmf_poll_digit_wr_cursor++;
                    dtmf_poll_expect_cursor++;
                } else {
                    dtmf_poll_tick_cnt = 0;
                    dtmf_poll_digit_wr_cursor = dtmf_poll_digit_buf;
                    dtmf_poll_expect_cursor = dtmf_poll_expect_buf;
                }
                dtmf_poll_b_pending = 0;
                dtmf_poll_timeout_cnt = 0;
            }
        } else {
            if (!dtmf_poll_b_pending)
                dtmf_poll_b_pending = 1;
            if (dtmf_poll_tick_cnt) {
                dtmf_poll_timeout_cnt++;
                if (dtmf_poll_timeout_cnt >= dtmf_poll_timeout_limit) {
                    if (dtmf_poll_tick_cnt == dtmf_poll_tick_limit) {
                        dtmf_poll_pending_flag = 0;
                        task_signal_grp(0x2f, dtmf_poll_signal_grp_arg);
                    } else {
                        dtmf_poll_tick_cnt = 0;
                        dtmf_poll_digit_wr_cursor = dtmf_poll_digit_buf;
                        dtmf_poll_expect_cursor = dtmf_poll_expect_buf;
                        dtmf_poll_timeout_cnt = 0;
                    }
                }
            }
        }
    }
}
