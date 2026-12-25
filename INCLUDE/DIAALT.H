/* DIAALT.H -- prototypes of the functions DIAALT.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef DIAALT_H
#define DIAALT_H

#include "TYPES.H"
#include "CALL.H"

void alt_dial_end_clr_task_flags(void);
void alt_dial_finish_to_state_0d(void);
uint8_t call_alt_dial(void);
void call_dial_restart_reset(void);
uint8_t call_digits_display_loop(uint8_t *digits);

#endif
