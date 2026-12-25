/* SPCITC.H -- prototypes of the functions SPCITC.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef SPCITC_H
#define SPCITC_H

#include "TYPES.H"
#include "PROMPT.H"

void itc_disable_int0(void);
void itc_enable_int0(void);

#endif
