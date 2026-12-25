/* CFGW2DC.H -- prototypes of the functions CFGW2DC.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CFGW2DC_H
#define CFGW2DC_H

#include "TYPES.H"
#include "EEPROM.H"

void config_blk_b2dc_wr_flagged(uint8_t x);
void config_blk_b340_wr_flagged(uint8_t x);

#endif
