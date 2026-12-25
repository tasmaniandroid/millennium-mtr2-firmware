/* RATADJ.H -- prototypes of the functions RATADJ.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef RATADJ_H
#define RATADJ_H

#include "TYPES.H"
#include "CALL.H"

void coin_acct_update_if_enabled(void);
void rate_adj_card_or_cls_apply(void);
void rate_adjust_recalc_midcall(void);
uint8_t rate_time_limit_gate(uint32_t t);

#endif
