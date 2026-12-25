/* CFGPOLL.H -- prototypes of the functions CFGPOLL.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CFGPOLL_H
#define CFGPOLL_H

#include "TYPES.H"
#include "EEPROM.H"

uint8_t cdr_list_pending_poll(void);
void config_blk_b2dc_init_cksum(void);
void config_blk_b340_init_cksum(void);

#endif
