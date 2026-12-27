/* AUXSTAGE.H -- prototypes of the functions AUXSTAGE.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef AUXSTAGE_H
#define AUXSTAGE_H

#include "TYPES.H"
#include "PERIPH.H"

void aux_dev_reset_list(uint8_t craft);
uint8_t call_aux_stage7_idle_test(void);
void aux_dev_state_init(void);
void call_aux_stage_abort(uint8_t force);
void call_display_msg_48(void);
void call_display_msg_4b_dcond(void);
void call_display_msg_4b_variant(void);
uint8_t call_task26_byte6_cleanup(void);
void aux_dev_shutdown_clear_bufs(void);
void call_aux_stage_10_to_11(void);
void opt0_latched_set_if_on(void);
void opt_flag_set_bit7_cond(void);
uint8_t ui_dial_flag012_test(void);
uint8_t ui_dial_flag0_test(void);
uint8_t ui_dial_flag1_test(void);
uint8_t ui_dial_flag2_test(void);

#endif
