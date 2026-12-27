/* EVLOGPST.H -- prototypes of the functions EVLOGPST.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef EVLOGPST_H
#define EVLOGPST_H

#include "TYPES.H"
#include "KERNEL.H"

uint8_t *event_log_post(uint8_t code, uint8_t subcode, uint16_t payload_len, const void *payload);

#endif
