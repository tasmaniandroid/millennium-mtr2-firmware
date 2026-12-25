/* CALCDRPF.H -- prototypes of the functions CALCDRPF.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALCDRPF_H
#define CALCDRPF_H

#include "TYPES.H"
#include "CALL.H"

void call_phase_epilogue(void);
void call_tone(uint8_t ev);
uint16_t call_tone_step_event_handler(uint16_t ev);

#endif
