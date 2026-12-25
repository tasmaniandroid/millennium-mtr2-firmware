/* SVCHDL.H -- prototypes of the functions SVCHDL.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef SVCHDL_H
#define SVCHDL_H

#include "TYPES.H"
#include "BUFPOOL.H"

uint16_t svc_slot_find_free(uint8_t cls, uint8_t maxid, uint8_t mod, uint8_t errbase);

#endif
