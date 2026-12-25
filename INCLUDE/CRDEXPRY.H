/* CRDEXPRY.H -- prototypes of the functions CRDEXPRY.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRDEXPRY_H
#define CRDEXPRY_H

#include "TYPES.H"
#include "CARD.H"

uint8_t card_type_tbl_find_prefix(uint8_t *b, uint8_t start, uint8_t sub);
uint8_t expiry_compare_rtc(uint8_t *t, uint8_t n, uint8_t m, uint8_t *o);

#endif
