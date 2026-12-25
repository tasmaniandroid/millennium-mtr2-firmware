/* MSGQ.H -- prototypes of the functions MSGQ.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef MSGQ_H
#define MSGQ_H

#include "TYPES.H"
#include "UI.H"

void msgq_reset_put_dial_digits(uint8_t *p);
void route_dig_merge_flags(uint8_t *arg1, uint8_t arg2);

#endif
