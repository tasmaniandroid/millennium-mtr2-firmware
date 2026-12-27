/* AUXCRKEY.H -- prototypes of the functions AUXCRKEY.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef AUXCRKEY_H
#define AUXCRKEY_H

#include "TYPES.H"
#include "PERIPH.H"

uint8_t aux_dev_gate_not_mode1_sub9(void);
void aux_dev_buffers_reinit(void);
uint8_t call_enter_state3_943f_bit1(void);
void call_task26_tmr_or_cleanup(void);
uint8_t craft_key_hold_check(uint8_t key);

#endif
