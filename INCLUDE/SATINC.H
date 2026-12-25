/* SATINC.H -- prototypes of the functions SATINC.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef SATINC_H
#define SATINC_H

#include "TYPES.H"
#include "KERNEL.H"

void u8_inc_saturate(uint8_t *p);

#endif
