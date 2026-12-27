/* ERRCTR.H -- prototypes of the functions ERRCTR.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef ERRCTR_H
#define ERRCTR_H

#include "TYPES.H"
#include "KERNEL.H"

void error_counters_clear(uint8_t force);
void error_report(uint16_t err);   /* hand asm, ASM/ERRCTR.ASI */

#endif
