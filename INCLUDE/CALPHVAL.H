/* CALPHVAL.H -- prototypes of the functions CALPHVAL.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALPHVAL_H
#define CALPHVAL_H

#include "TYPES.H"
#include "CALL.H"

uint8_t call_phase_nibble_validate(uint8_t a, uint8_t b2);
void call_phase_set_from_slot(void);

#endif
