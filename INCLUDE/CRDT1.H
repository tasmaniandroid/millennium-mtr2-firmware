/* CRDT1.H -- prototypes of the functions CRDT1.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRDT1_H
#define CRDT1_H

#include "TYPES.H"
#include "CARD.H"

void card_t1_send_r_block(uint8_t nr, uint8_t err);

#endif
