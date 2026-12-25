/* SIOISR1.H -- prototypes of the functions SIOISR1.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef SIOISR1_H
#define SIOISR1_H

#include "TYPES.H"
#include "NCC.H"

void asci1_rx_idle_handler(void);
void b00_gap_6ec0(void);
void uart1_install_active_handlers(void);   /* hand asm, ASM/SIOISR_6.ASI */
void uart1_install_idle_handlers(void);

#endif
