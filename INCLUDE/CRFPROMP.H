/* CRFPROMP.H -- prototypes of the functions CRFPROMP.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRFPROMP_H
#define CRFPROMP_H

#include "TYPES.H"
#include "CRAFT.H"

uint8_t craft_op_make_answer_call(uint8_t op, uint8_t key, uint8_t *out);

#endif
