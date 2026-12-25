/* CRDBITS.H -- prototypes of the functions CRDBITS.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRDBITS_H
#define CRDBITS_H

#include "TYPES.H"
#include "CARD.H"

uint16_t card_cmd_handler(uint8_t *msg, uint8_t *reply);

#endif
