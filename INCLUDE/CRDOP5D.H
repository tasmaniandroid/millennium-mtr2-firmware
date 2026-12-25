/* CRDOP5D.H -- prototypes of the functions CRDOP5D.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRDOP5D_H
#define CRDOP5D_H

#include "TYPES.H"
#include "CARD.H"

uint8_t card_call_op_cb_27c_c(struct card_slot *s, uint16_t other);
uint8_t card_call_op_cb_27c_b(struct card_slot *s, uint16_t other);
void card_op_state_clr_alt_far_a(void);
void card_op_state_clear_alt(void);
void card_op_state_clr_alt_far_b(void);
void card_op_state_clear_far_a(void);
void card_op_state_clear(void);
void card_op_state_clear_far_b(void);
void ret_stub_b5d_78a9(void);
void card_op_nop_ret(void);

#endif
