/* CALTEST.H -- prototypes of the functions CALTEST.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALTEST_H
#define CALTEST_H

#include "TYPES.H"
#include "CALL.H"

uint8_t call_mode_flags_bits4_5_any(void);
uint8_t is_dial_mode_8(void);
uint8_t call_flag_9463_bit0_test(void);
uint8_t check_a8b2_negative(void);

#endif
