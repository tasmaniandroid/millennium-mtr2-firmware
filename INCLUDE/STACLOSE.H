/* STACLOSE.H -- prototypes of the functions STACLOSE.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef STACLOSE_H
#define STACLOSE_H

#include "TYPES.H"
#include "CDR.H"

void call_stats_close_time_calc(uint16_t x, uint8_t y);
void call_stats_sched_refresh(void);
void stats_close_time_fixed_args(uint16_t x, uint8_t y);

#endif
