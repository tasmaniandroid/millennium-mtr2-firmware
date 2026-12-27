/* HWBRDINI.H -- prototypes of the functions HWBRDINI.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef HWBRDINI_H
#define HWBRDINI_H

#include "TYPES.H"
#include "HW.H"

void ret_stub_b06_7c4f(void);
void ret_stub_b06_7c50(void);
void board_io_latches_init(void);
void coin_uart_state_init(void);
void modem_regs_init_defaults(void);
void state_vars_init(void);

#endif
