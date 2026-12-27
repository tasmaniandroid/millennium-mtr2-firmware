/* DIANUM.H -- prototypes of the functions DIANUM.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef DIANUM_H
#define DIANUM_H

#include "TYPES.H"
#include "CALL.H"

uint8_t call_pending_check_mode8(void);
void call_pending_post(void);
void dial_class_entry_load(uint8_t r);
void dial_class_resolve_flags(uint8_t t);
uint8_t dial_class_select(void);
void dial_number_validate(uint16_t arg);
void digit_pairs_pack_nibbles(uint8_t len, uint8_t *src, uint8_t *dst);
void display_write_line_20_chars(uint8_t row, uint8_t *s);

#endif
