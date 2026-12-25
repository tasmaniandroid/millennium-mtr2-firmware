/* SWPSTATE.H -- prototypes of the functions SWPSTATE.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef SWPSTATE_H
#define SWPSTATE_H

#include "TYPES.H"
#include "CARD.H"

uint8_t swipe_buffer_empty_check(void);
void swipe_reset_restart_dma(void);
void swipe_sensors_read(void);
void swipe_state_clear(void);
uint16_t swipe_state_idle(uint16_t unused);
void swipe_state_run_if_active(void);

#endif
