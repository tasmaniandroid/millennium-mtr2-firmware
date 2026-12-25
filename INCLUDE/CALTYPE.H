/* CALTYPE.H -- prototypes of the functions CALTYPE.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALTYPE_H
#define CALTYPE_H

#include "TYPES.H"
#include "CALL.H"

uint8_t call_dial_digit_append(uint16_t flags, uint8_t *s);
void call_setup_type_cls_resolve(void);
void call_type_code_resolve_pub(void);
uint8_t call_dial_driver(uint8_t arg);
void coin_accept(uint8_t arg);

#endif
