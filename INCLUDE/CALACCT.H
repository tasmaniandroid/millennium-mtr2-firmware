/* CALACCT.H -- prototypes of the functions CALACCT.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALACCT_H
#define CALACCT_H

#include "TYPES.H"
#include "CALL.H"

void call_accounting_reset_full(void);
void call_acct_reset_partial(void);
void call_tick_1s_countdown(void);
void prompt_en_record_copy(uint8_t *dst, uint16_t idx);

#endif
