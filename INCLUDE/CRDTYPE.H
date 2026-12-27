/* CRDTYPE.H -- prototypes of the functions CRDTYPE.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRDTYPE_H
#define CRDTYPE_H

#include "TYPES.H"
#include "CARD.H"

uint8_t card_type_match_lookup(uint8_t *p, uint8_t *v);
void scard_des_key_cache_clear(void);
void ui_credit_snapshot_reset(void);

#endif
