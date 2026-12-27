/* CALROUTE.H -- prototypes of the functions CALROUTE.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALROUTE_H
#define CALROUTE_H

#include "TYPES.H"
#include "CALL.H"

void call_route_finalize(void);
void call_route_rebuild_string(uint8_t sel);
uint8_t call_route_select_index(uint8_t k);
void call_route_translate(void);
uint8_t route_select_by_rate_mode(uint8_t v);

#endif
