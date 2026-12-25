/* LINEND.H -- prototypes of the functions LINEND.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef LINEND_H
#define LINEND_H

#include "TYPES.H"
#include "CALL.H"

uint8_t call_end_cleanup_signal(void);
void line_event_notify(uint8_t ev);
void line_tdown_tone_stop_slots(void);
void modem_write_cr0_1b_cr3_00(void);

#endif
