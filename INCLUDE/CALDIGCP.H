/* CALDIGCP.H -- prototypes of the functions CALDIGCP.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALDIGCP_H
#define CALDIGCP_H

#include "TYPES.H"
#include "CALL.H"

uint8_t call_route_copy_digits(void);
void call_teardown_clr_tsk_slots(void);
void call_teardown_idle_state(void);

#endif
