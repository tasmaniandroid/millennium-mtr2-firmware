/* APDSEND.H -- prototypes of the functions APDSEND.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef APDSEND_H
#define APDSEND_H

#include "TYPES.H"
#include "APDU.H"
#include "CARD.H"

uint8_t card_apdu_hdr_build_c0(uint8_t *c, uint8_t p1, uint8_t p2);
uint8_t card_slot_request_build(struct card_slot *s, uint8_t b0, uint8_t b1, uint16_t len, const uint8_t *data);

#endif
