/* BMPBUS.H -- prototypes of the functions BMPBUS.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef BMPBUS_H
#define BMPBUS_H

#include "TYPES.H"
#include "KERNEL.H"

uint8_t bitmap_b4c1_test_bit(uint16_t x);
void bitmap_cc4c_clear_checked(uint8_t mode);
uint8_t cmd_bus_lock_acquire(uint8_t a);

#endif
