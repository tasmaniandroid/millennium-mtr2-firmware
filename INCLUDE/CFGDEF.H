/* CFGDEF.H -- prototypes of the functions CFGDEF.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CFGDEF_H
#define CFGDEF_H

#include "TYPES.H"
#include "EEPROM.H"

int16_t config_load(void);
void write_pair_21_43_stub(uint8_t *p);

#endif
