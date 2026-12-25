/* CDRREC.H -- prototypes of the functions CDRREC.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CDRREC_H
#define CDRREC_H

#include "TYPES.H"
#include "CDR.H"

void cdr_call_record_build(uint32_t arg);
void cdr_close_record_commit(uint8_t arg);
void cdr_open_record_stage(void);

#endif
