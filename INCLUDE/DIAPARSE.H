/* DIAPARSE.H -- prototypes of the functions DIAPARSE.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef DIAPARSE_H
#define DIAPARSE_H

#include "TYPES.H"
#include "CALL.H"

uint8_t dialstr_parse_prefix(const uint8_t *cur);
uint8_t dialstr_push_node_state(const uint8_t **cur, uint8_t *res);

#endif
