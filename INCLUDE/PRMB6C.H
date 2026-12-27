/* PRMB6C.H -- prototypes of the functions PRMB6C.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef PRMB6C_H
#define PRMB6C_H

#include "TYPES.H"
#include "PROMPT.H"

void prompt_es_record_copy(uint8_t *dst, uint16_t idx);

#endif
