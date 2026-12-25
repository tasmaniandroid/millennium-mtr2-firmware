/* BYTECVT.H -- prototypes of the functions BYTECVT.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef BYTECVT_H
#define BYTECVT_H

#include "TYPES.H"
#include "KERNEL.H"

uint8_t bcd_luhn_check_digit(const uint8_t *digits, uint8_t n, uint8_t kind);

#endif
