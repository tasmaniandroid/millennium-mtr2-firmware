/* DIGPACK.H -- prototypes of the functions DIGPACK.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef DIGPACK_H
#define DIGPACK_H

#include "TYPES.H"
#include "CALL.H"

void ctrl_code_translate_copy(uint8_t *dst, uint8_t *src, char count);
uint8_t nibble_append_bounded(uint8_t *dst, uint8_t dmax, uint8_t *src, uint8_t smax, uint8_t term);
uint8_t nibble_insert_bounded(uint8_t *dst, uint8_t dmax, uint8_t *src, uint8_t smax, uint8_t at, uint8_t term);
uint8_t nibble_unpack(const uint8_t *src, uint8_t *dst, uint8_t n);
uint8_t nibbles_unpack_count(uint8_t *src, uint8_t *dst, uint8_t a, uint8_t b);
uint8_t packed_digits_append_bcd(uint8_t *d, uint8_t *s, uint8_t n);
void packed_digits_append_keyed(uint8_t *d, uint8_t *s, uint8_t n, uint8_t key);

#endif
