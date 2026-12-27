/* CFGEEP.H -- prototypes of the functions CFGEEP.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CFGEEP_H
#define CFGEEP_H

#include "TYPES.H"
#include "EEPROM.H"

uint8_t config_save(const void *src, uint8_t off, uint16_t len);
uint8_t config_validate(void);

#endif
