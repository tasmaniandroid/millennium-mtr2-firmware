/* CALWTMR.H -- prototypes of the functions CALWTMR.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALWTMR_H
#define CALWTMR_H

#include "TYPES.H"
#include "CALL.H"

void call_wait_tmr_poll_tariff(void);
void speech_prompt_reset_on_wait(void);

#endif
