/* CDRSUM.H -- prototypes of the functions CDRSUM.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CDRSUM_H
#define CDRSUM_H

#include "TYPES.H"
#include "CDR.H"

uint8_t cdr_pending_bank_busy(uint8_t bank);
void cdr_summary_accumulate_b(uint8_t *p, uint8_t flag);
void cdr_post_commit(void);
void cdr_summary_by_req(uint8_t req);
void cdr_summary_tmr_select(void);

#endif
