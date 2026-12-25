/* TMRSLOT.H -- prototypes of the functions TMRSLOT.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef TMRSLOT_H
#define TMRSLOT_H

#include "TYPES.H"
#include "KERNEL.H"

void clock_adjust_and_reschedule(uint32_t *delta, uint8_t flag);
uint16_t timer_cancel(uint16_t id_sel, uint16_t key, uint16_t cls);
uint16_t timer_cancel_by_key(uint16_t id, uint16_t key, uint16_t cls);
uint8_t timer_slot_start(uint8_t id, uint16_t key, uint16_t fl, uint16_t arg, uint16_t w5, uint32_t *t11p);

#endif
