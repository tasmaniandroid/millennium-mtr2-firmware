/* PRMEN.H -- prototypes of the functions PRMEN.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef PRMEN_H
#define PRMEN_H

#include "TYPES.H"
#include "PROMPT.H"

void prompt_en_record_copy(uint8_t *dst, uint16_t idx);

#endif
