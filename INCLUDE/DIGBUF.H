/* DIGBUF.H -- prototypes of the functions DIGBUF.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef DIGBUF_H
#define DIGBUF_H

#include "TYPES.H"
#include "CALL.H"

uint8_t digit_buf_populated_check(void);
void digit_quad_copy_by_mode(uint8_t *d8, const uint8_t *s8);

#endif
