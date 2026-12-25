/* CRDOP6C.H -- prototypes of the functions CRDOP6C.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRDOP6C_H
#define CRDOP6C_H

#include "TYPES.H"
#include "CARD.H"

uint8_t card_call_op_cb_27c_b_b6c(struct card_slot *s, uint16_t other);
void card_op_reset_prog_ticks_1(void);
void card_op_reset_bitpos(void);
void card_op_reset_wrapper(void);
void card_op_poll(void);

#endif
