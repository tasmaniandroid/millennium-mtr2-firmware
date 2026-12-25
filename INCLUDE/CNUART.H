/* CNUART.H -- prototypes of the functions CNUART.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CNUART_H
#define CNUART_H

#include "TYPES.H"
#include "PERIPH.H"

void coin_uart_tx_irq_enable(void);   /* hand asm, ASM/CNUART_2.ASI */

#endif
