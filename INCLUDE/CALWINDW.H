/* CALWINDW.H -- prototypes of the functions CALWINDW.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALWINDW_H
#define CALWINDW_H

#include "TYPES.H"
#include "CALL.H"

int call_state_input_flags_dispatch(int unused);
void timer20_window_arm_wrapper(void);

#endif
