/* CRDTABLE.H -- prototypes of the functions CRDTABLE.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRDTABLE_H
#define CRDTABLE_H

#include "TYPES.H"
#include "CARD.H"

uint8_t card_byte_inverse_convert(uint8_t conv, uint8_t byte);

#endif
