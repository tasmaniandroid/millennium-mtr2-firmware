/* CALGATE.H -- prototypes of the functions CALGATE.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALGATE_H
#define CALGATE_H

#include "TYPES.H"
#include "CALL.H"

void call_gate_dispatch_check(uint8_t mode);
uint8_t call_event_flag_gate(void);
void call_gate_tail(void);
uint8_t coin_vend_threshold_check(void);

#endif
