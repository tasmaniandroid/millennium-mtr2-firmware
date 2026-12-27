/* PLKFRAME.H -- prototypes of the functions PLKFRAME.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef PLKFRAME_H
#define PLKFRAME_H

#include "TYPES.H"
#include "CALL.H"

uint8_t pchan_b_sess_event_disp(b4e_evt2_t *evt);

#endif
