/* HWPORTC3.H -- prototypes of the functions HWPORTC3.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef HWPORTC3_H
#define HWPORTC3_H

#include "TYPES.H"
#include "HW.H"

uint16_t card_async_sess_event_hdlr(uint16_t unused);
void card_async_task27_notify(void);
void portc3_release_seq(void);
void portc3_release_signal_task(void);

#endif
