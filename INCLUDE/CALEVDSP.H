/* CALEVDSP.H -- prototypes of the functions CALEVDSP.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALEVDSP_H
#define CALEVDSP_H

#include "TYPES.H"
#include "CALL.H"

void call_charge_commit_seq(void);
void call_end_disp_by_flag_arg(uint8_t arg);

#endif
