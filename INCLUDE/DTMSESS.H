/* DTMSESS.H -- prototypes of the functions DTMSESS.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef DTMSESS_H
#define DTMSESS_H

#include "TYPES.H"
#include "CALL.H"

uint8_t dtmf_sess_entry_init(uint8_t arg);
uint16_t dtmf_sess_poll(uint8_t unused);
void dtmf_sess_teardown_if_st3(void);

#endif
