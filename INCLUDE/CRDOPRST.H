/* CRDOPRST.H -- prototypes of the functions CRDOPRST.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRDOPRST_H
#define CRDOPRST_H

#include "TYPES.H"
#include "CARD.H"

void card_op_state_reset_ready(void);
void card_op_state_reset_wrapper(void);

#endif
