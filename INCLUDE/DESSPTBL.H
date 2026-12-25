/* DESSPTBL.H -- prototypes of the functions DESSPTBL.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef DESSPTBL_H
#define DESSPTBL_H

#include "TYPES.H"
#include "CARD.H"

void des_encrypt_block(uint8_t *key, uint8_t *in, uint8_t *out);

#endif
