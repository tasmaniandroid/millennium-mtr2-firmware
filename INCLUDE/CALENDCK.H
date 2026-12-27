/* CALENDCK.H -- prototypes of the functions CALENDCK.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALENDCK_H
#define CALENDCK_H

#include "TYPES.H"
#include "CALL.H"

void call_end_periph_ph_teardown(uint8_t unused);
void ui_msg_request_4_a0_wrapper(void);

#endif
