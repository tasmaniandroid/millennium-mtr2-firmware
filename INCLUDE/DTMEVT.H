/* DTMEVT.H -- prototypes of the functions DTMEVT.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef DTMEVT_H
#define DTMEVT_H

#include "TYPES.H"
#include "CALL.H"

uint16_t dtmf_event_handler(uint8_t unused);
void dtmf_sess_event_flags_hdlr(uint8_t f);
void dtmf_event_flags_update(uint8_t arg);

#endif
