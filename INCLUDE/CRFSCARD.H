/* CRFSCARD.H -- prototypes of the functions CRFSCARD.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRFSCARD_H
#define CRFSCARD_H

#include "TYPES.H"
#include "CRAFT.H"

uint8_t craft_op_728_check_smartcard(uint8_t op, uint8_t arg, uint8_t *out);
void craft_smartcard_result_sig(uint16_t code);

#endif
