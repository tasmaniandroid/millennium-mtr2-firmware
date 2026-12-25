/* TRCRING.H -- prototypes of the functions TRCRING.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef TRCRING_H
#define TRCRING_H

#include "TYPES.H"
#include "CDR.H"

uint16_t card_msg_task(void);
uint16_t card_route_check_pair_state(uint8_t *msg);
void dispatch_fail(void);
uint8_t desc_state_invalid(void);
uint16_t card_route_filter_and_defer(uint8_t *msg);
uint8_t desc_state_lookup(void);
void periph_stack_reinit(uint8_t mode);
void route_pend_msg_trace_clear(void);
void trace_ring_clear(void);

#endif
