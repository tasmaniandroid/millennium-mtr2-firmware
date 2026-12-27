/* ASCI1IO.H -- prototypes of the functions ASCI1IO.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef ASCI1IO_H
#define ASCI1IO_H

#include "TYPES.H"
#include "KERNEL.H"

void asci1_configure(uint8_t cfg);   /* hand asm, ASM/ASCI1I_6.ASI */
uint8_t uart1_tx_start(const uint8_t *buf, uint8_t len);   /* hand asm, ASM/ASCI1IO.ASI */

#endif
