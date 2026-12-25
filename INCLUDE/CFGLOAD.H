/* CFGLOAD.H -- prototypes of the functions CFGLOAD.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CFGLOAD_H
#define CFGLOAD_H

#include "TYPES.H"
#include "EEPROM.H"

int16_t config_load(void);

#endif
