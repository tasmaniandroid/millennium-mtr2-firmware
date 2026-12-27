/* PRMFR.H -- prototypes of the functions PRMFR.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef PRMFR_H
#define PRMFR_H

#include "TYPES.H"
#include "PROMPT.H"

void prompt_fr_record_copy(uint8_t *dst, uint16_t idx);

#endif
