/* CARDIO.H -- prototypes of the functions CARDIO.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CARDIO_H
#define CARDIO_H

#include "TYPES.H"
#include "CARD.H"

uint8_t card_op_done_cb_b6f(struct card_slot *s, uint16_t ev);
uint16_t dev1_card_cmd(uint8_t *req, uint8_t *reply);

#endif
