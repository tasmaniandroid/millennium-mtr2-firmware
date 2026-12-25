/* CDRRESET.H -- prototypes of the functions CDRRESET.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CDRRESET_H
#define CDRRESET_H

#include "TYPES.H"
#include "CDR.H"

void cdr_accum_fields_reset(uint8_t flags);
uint8_t cdr_flag_filter(uint8_t pay_type);

#endif
