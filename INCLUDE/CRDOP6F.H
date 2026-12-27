/* CRDOP6F.H -- prototypes of the functions CRDOP6F.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRDOP6F_H
#define CRDOP6F_H

#include "TYPES.H"
#include "CARD.H"

uint8_t card_call_op_cb_27c_d(uint8_t *s, uint16_t other);
void card_op_reset_bitpos_b6f(void);
void card_op_complete_b6f(void);

#endif
