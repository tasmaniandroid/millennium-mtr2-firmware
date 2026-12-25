/* RTCDATE.H -- prototypes of the functions RTCDATE.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef RTCDATE_H
#define RTCDATE_H

#include "TYPES.H"

void dla_warm_jump();   /* hand asm, ASM/RTCDATE.ASI: K&R, its callers pass default-promoted arguments */

#endif
