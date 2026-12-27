/* DIAVALID.H -- prototypes of the functions DIAVALID.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef DIAVALID_H
#define DIAVALID_H

#include "TYPES.H"
#include "CALL.H"

void dial_class_match_route(const uint8_t *digits, match_result_t *res);   /* hand asm, ASM/DIAVALID.ASI */
uint8_t dialstr_stack_top_check(uint16_t flags, uint16_t arg);
uint8_t dialstr_check_and_flag(uint16_t fl, const uint8_t *str);
uint8_t dialstr_input_event_encode(uint16_t fl, const uint8_t *str);
uint8_t dialstr_input_event_decode(uint16_t fl, const uint8_t *str);

#endif
