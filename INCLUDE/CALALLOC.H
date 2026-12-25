/* CALALLOC.H -- prototypes of the functions CALALLOC.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALALLOC_H
#define CALALLOC_H

#include "TYPES.H"
#include "CALL.H"

uint8_t call_alloc_wrapper(uint8_t a);
void call_class_prefix_redecode(void);

#endif
