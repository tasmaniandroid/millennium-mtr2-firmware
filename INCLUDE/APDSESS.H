/* APDSESS.H -- prototypes of the functions APDSESS.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef APDSESS_H
#define APDSESS_H

#include "TYPES.H"
#include "APDU.H"
#include "HW.H"

uint16_t apdu_op_ret_0_stub_a(uint16_t arg);
uint8_t apdu_op_ret_0_stub_c(void);
uint16_t apdu_session_ctl_dispatch(uint8_t ctl);
uint16_t apdu_op_return_sw_ok_stub(uint16_t arg);
void periph_ep4_init_mode0_noop(void);
void periph_ep4_init_mode1_noop(void);
void periph_ep4_init_mode2_noop(void);

#endif
