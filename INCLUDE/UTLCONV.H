/* UTLCONV.H -- prototypes of the functions UTLCONV.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef UTLCONV_H
#define UTLCONV_H

#include "TYPES.H"
#include "KERNEL.H"

void config_blk_flush_if_stale(void);
uint8_t nibble_codes_to_chars(uint8_t *dst, const uint8_t *src);
uint32_t str_translate_strtoul(uint8_t *s, uint8_t n);

#endif
