/* APDTPL.H -- prototypes of the functions APDTPL.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef APDTPL_H
#define APDTPL_H

#include "TYPES.H"
#include "HW.H"

uint16_t apdu_session_step_1(uint16_t arg);
uint16_t apdu_session_step_4(void);
uint16_t apdu_session_step_2(void);
uint16_t apdu_session_step_current(void);
uint16_t apdu_session_clear_ctx(uint16_t a, uint16_t b);
uint16_t apdu_ok_reply_if_sess4(uint16_t arg);

#endif
