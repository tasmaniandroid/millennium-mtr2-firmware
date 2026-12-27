/* CALSTATE.H -- prototypes of the functions CALSTATE.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALSTATE_H
#define CALSTATE_H

#include "TYPES.H"
#include "CALL.H"

void call_event_dispatch_body(uint8_t a);
void call_event_dispatch_switch(uint8_t a);
void call_reset_to_idle(void);
uint8_t call_key_post_if_ready(uint8_t t, uint8_t c);
uint8_t call_dial_flag0_in_phase3(void);
void call_reset_to_idle_core(uint8_t unused);
void call_state_adjust_c(uint16_t w1);
void call_state_dispatch_sub(uint8_t *dst, int8_t b, int8_t c, uint8_t *src);
void call_state_step(uint8_t mode);
void call_state_vars_reset(void);

#endif
