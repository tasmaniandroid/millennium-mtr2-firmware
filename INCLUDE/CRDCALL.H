/* CRDCALL.H -- prototypes of the functions CRDCALL.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRDCALL_H
#define CRDCALL_H

#include "TYPES.H"
#include "CARD.H"

void card_call_slot_cb_274(struct card_slot *s);
uint16_t card_slot1_event_handler(uint16_t unused);
uint16_t card_slot2_event_handler(uint16_t unused);
void card_slot2_init(void);
struct card_slot *card_slot_claim_ctx(struct card_slot *s);
void card_slot_fin_reset_state(uint8_t *c);

#endif
