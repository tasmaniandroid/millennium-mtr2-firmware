/* CRFCHK.H -- prototypes of the functions CRFCHK.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRFCHK_H
#define CRFCHK_H

#include "TYPES.H"
#include "CRAFT.H"

uint8_t craft_op_check_cardreader(uint8_t op, uint8_t fl, uint8_t *out);
void craft_op_task11_flag_set(uint16_t a, uint16_t b, uint16_t c);

#endif
