/* HKSTATE.H -- prototypes of the functions HKSTATE.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef HKSTATE_H
#define HKSTATE_H

#include "TYPES.H"
#include "CALL.H"

void dl_settings_commit(void);
void dl_settings_load_defaults(void);

#endif
