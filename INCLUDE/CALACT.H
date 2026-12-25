/* CALACT.H -- prototypes of the functions CALACT.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALACT_H
#define CALACT_H

#include "TYPES.H"
#include "CALL.H"

void call_enter_state_3_or_11(void);
void call_release(void);
void call_setup_commit_and_route(void);

#endif
