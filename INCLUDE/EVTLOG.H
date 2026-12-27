/* EVTLOG.H -- prototypes of the functions EVTLOG.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef EVTLOG_H
#define EVTLOG_H

#include "TYPES.H"
#include "KERNEL.H"

void event_ring_zero_fill(void);
void event_timestamp_encode_bcd(uint8_t *out);

#endif
