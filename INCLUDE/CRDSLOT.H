/* CRDSLOT.H -- prototypes of the functions CRDSLOT.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRDSLOT_H
#define CRDSLOT_H

#include "TYPES.H"
#include "CARD.H"

void card_buffers_clear(void);
uint8_t card_slot_acquire(uint8_t idx);
void card_slot_register(uint8_t idx, uint16_t start_cb, uint16_t end_cb, uint8_t flags);
void card_slot_release(uint8_t idx);
void card_slot_start_scan_pend(uint8_t arg1, uint8_t arg2);
uint8_t card_slot_state_query(uint8_t a);

#endif
