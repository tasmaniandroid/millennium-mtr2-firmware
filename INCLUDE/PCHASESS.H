/* PCHASESS.H -- prototypes of the functions PCHASESS.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef PCHASESS_H
#define PCHASESS_H

#include "TYPES.H"
#include "PCHAN.H"

uint8_t pchan_a_sess_event_disp(b48_evt32_t *evt);

#endif
