/* CRDMODE.H -- prototypes of the functions CRDMODE.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRDMODE_H
#define CRDMODE_H

#include "TYPES.H"
#include "CARD.H"

void card_op_state_clr_alt_far_a(void);
void card_op_state_clear_alt(void);
void card_op_state_clr_alt_far_b(void);
void card_op_state_clear_far_a(void);
void card_op_state_clear(void);
void card_op_state_clear_far_b(void);
void ret_stub_b5d_78a9(void);
void card_op_nop_ret(void);

#endif
