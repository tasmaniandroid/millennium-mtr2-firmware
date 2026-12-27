/* CNUART16.H -- prototypes of the functions CNUART16.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CNUART16_H
#define CNUART16_H

#include "TYPES.H"
#include "PERIPH.H"

void coin_uart_init_16550(void);
void coin_uart_state_init(void);

#endif
