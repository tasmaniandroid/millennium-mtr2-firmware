/* AUXDEV.H -- prototypes of the functions AUXDEV.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef AUXDEV_H
#define AUXDEV_H

#include "TYPES.H"
#include "PERIPH.H"

void aux_dev_num_card_bufs_cls(void);
void aux_dev_number_snapshot(void);
void aux_dev_number_to_card_buf(void);
void aux_dev_save_num_route_try(void);
void aux_dev_session_stop(void);
void call_aux_stage_reset_5(void);
void call_star_a_key_message(uint8_t key);
void card_num_post_dial_digits(void);
uint8_t cdr_num_done_enter_state_b(void);
uint8_t cdr_number_ready_flag_check(void);
void hw_latch43_clear7_set6(void);
void hw_latch43_clear_bit4(void);

#endif
