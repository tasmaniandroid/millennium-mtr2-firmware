/* HKINIT.H -- prototypes of the functions HKINIT.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef HKINIT_H
#define HKINIT_H

#include "TYPES.H"
#include "CALL.H"

void asci_hook_table_init(uint16_t a, uint16_t b);   /* hand asm, ASM/HKINIT.ASI */

#endif
