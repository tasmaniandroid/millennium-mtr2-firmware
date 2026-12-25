/* DLAHAND.H -- prototypes of the functions DLAHAND.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef DLAHAND_H
#define DLAHAND_H

#include "TYPES.H"
#include "NCC.H"

int dla_handoff_check(uint16_t unused);
uint16_t dla_handoff_try_complete(uint8_t code);
uint16_t dla_handoff_try_idle_check(uint8_t mode);
uint8_t ncc_pending_mask(uint8_t mask);
uint8_t ncc_tx_select(void);
void line_call_state_update(uint16_t arg, uint8_t arg2);
void dla_session_end_arm(void);
void dl_request_block_build(void);

#endif
