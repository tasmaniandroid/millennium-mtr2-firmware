/* LINCTL.H -- prototypes of the functions LINCTL.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef LINCTL_H
#define LINCTL_H

#include "TYPES.H"
#include "CALL.H"

uint16_t line_relay_seq_9128_release(uint16_t unused);
uint16_t line_relay_seq_9129_release(uint16_t unused);
uint16_t line_relay_seq_912a_engage(uint16_t unused);
uint8_t line_timeout_200tick_check(uint8_t flags);
void p40_clear_bit0_clear_bit2(void);
void p40_set_bit0_clear_bit2(void);
void p40_set_bits_0_1_2(void);
void port40_set_bits_0_1(void);
void slot_arm(uint8_t a, uint8_t b, uint8_t c);
void slot_disarm(uint8_t idx);
void port40_clear_bits_0_2(void);

#endif
