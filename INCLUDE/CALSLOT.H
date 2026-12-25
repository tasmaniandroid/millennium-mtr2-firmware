/* CALSLOT.H -- prototypes of the functions CALSLOT.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALSLOT_H
#define CALSLOT_H

#include "TYPES.H"
#include "CALL.H"

uint8_t call_line_rec_plain_test(uint8_t v);
void call_line_slot_select_start(uint16_t flags, uint8_t slot);

#endif
