/* DIASTR.H -- prototypes of the functions DIASTR.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef DIASTR_H
#define DIASTR_H

#include "TYPES.H"
#include "CALL.H"
#include "UI.H"

void dialstr_clear_state(void);
uint8_t dialstr_end_any(void);
uint8_t dialstr_get_state(void);
uint16_t dialstr_state_machine(void);

#endif
