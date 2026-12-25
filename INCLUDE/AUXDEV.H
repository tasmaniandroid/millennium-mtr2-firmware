/* AUXDEV.H -- prototypes of the functions AUXDEV.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef AUXDEV_H
#define AUXDEV_H

#include "TYPES.H"
#include "PERIPH.H"

uint8_t aux_dev_bit1_test(void);
void aux_dev_latch43_reset(void);
void aux_dev_num_append_dial_rec(void);
void aux_dev_number_snapshot(void);
void aux_dev_nums_to_dial_buf(void);
uint8_t aux_dev_ready_test(void);
void aux_dev_reset_list(void);
void aux_dev_shutdown_clear_bufs(void);
void aux_dev_state_init(void);
void call_aux_display_update(void);
void call_aux_rdy_far_b24_codes(void);
uint8_t call_enter_state3_943f_bit1(void);
void call_star_a_key_message(uint8_t key);
uint16_t call_state_event_handler_large(void);
uint8_t call_task26_byte6_cleanup(void);
void call_task26_tmr_or_cleanup(void);
void call_timer_start_task_26(void);
uint8_t cdr_num_done_enter_state_b(void);
uint8_t cdr_number_ready_flag_check(void);
void hw_latch43_clear7_set6(void);
void opt0_latched_set_if_on(void);
void opt_flag_set_bit7_cond(void);
uint8_t ui_dial_flag0_test(void);

#endif
