/* CALREC.H -- prototypes of the functions CALREC.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALREC_H
#define CALREC_H

#include "TYPES.H"
#include "CALL.H"

void call_record_build(void);
void call_record_publish(void);
void call_record_setup(void);
void call_slot_busy_check(void);

#endif
