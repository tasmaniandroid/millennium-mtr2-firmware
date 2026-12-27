/* CRFMSGLN.H -- prototypes of the functions CRFMSGLN.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRFMSGLN_H
#define CRFMSGLN_H

#include "TYPES.H"
#include "CRAFT.H"

void craft_msg_lines_copy(uint8_t lang, uint16_t idx, uint8_t *dst);

#endif
