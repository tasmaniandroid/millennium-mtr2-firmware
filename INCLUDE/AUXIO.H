/* AUXIO.H -- prototypes of the functions AUXIO.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef AUXIO_H
#define AUXIO_H

#include "TYPES.H"
#include "PERIPH.H"

void aux_dev_latch43_reset(void);
void aux_dev_nums_to_dial_buf(void);
void aux_dev_sample_input_bit2(void);
void call_aux_display_update(void);
void call_aux_rdy_far_b24_codes(void);
void call_display_toggle_clear(void);
void call_timer_start_task_26(void);
void hw_latch43_set_bit6_w39b(void);

#endif
