/* HWBRDRET.H -- prototypes of the functions HWBRDRET.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef HWBRDRET_H
#define HWBRDRET_H

#include "TYPES.H"
#include "HW.H"

void coin_uart_init_16550(void);
void coin_uart_state_init(void);

#endif
