/* DIGBPACK.H -- prototypes of the functions DIGBPACK.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef DIGBPACK_H
#define DIGBPACK_H

#include "TYPES.H"
#include "CALL.H"

void call_enter_alt_dial_digits(void);
void digit_buf_pack_if_ready(void);

#endif
