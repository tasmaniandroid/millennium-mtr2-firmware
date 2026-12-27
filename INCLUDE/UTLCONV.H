/* UTLCONV.H -- prototypes of the functions UTLCONV.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef UTLCONV_H
#define UTLCONV_H

#include "TYPES.H"
#include "KERNEL.H"

uint8_t call_0d_enable_check(void);
void call_0d_periph_code(uint8_t code);
void call_state_0d_handler(void);
void call_state_0d_enter(void);
void config_blk_flush_if_stale(void);
uint8_t nibble_codes_to_chars(uint8_t *dst, const uint8_t *src);
void call_0d_teardown(void);
uint32_t str_translate_strtoul(uint8_t *s, uint8_t n);

#endif
