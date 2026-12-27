/* CALMODCH.H -- prototypes of the functions CALMODCH.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALMODCH_H
#define CALMODCH_H

#include "TYPES.H"
#include "CALL.H"

void call_mode_chg_by_new_mode(uint8_t x);
void call_mode_clear_bit2_revert(void);
void call_mode_set_bit2_dispatch(void);

#endif
