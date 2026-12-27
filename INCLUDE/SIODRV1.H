/* SIODRV1.H -- prototypes of the functions SIODRV1.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef SIODRV1_H
#define SIODRV1_H

#include "TYPES.H"
#include "NCC.H"

uint8_t reset_clear_pending(uint16_t param_1);
uint8_t uart1_open(uint8_t mode, uint8_t *p6, uint8_t fmt, uint8_t *p4, uint8_t opt, uint16_t lim);
void uart1_reset_state(uint8_t mode);
uint8_t uart1_write(uint32_t *pp);

#endif
