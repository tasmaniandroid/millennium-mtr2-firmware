/* SVCMODE.H -- prototypes of the functions SVCMODE.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef SVCMODE_H
#define SVCMODE_H

#include "TYPES.H"
#include "BUFPOOL.H"

void all_clear_event_post(void);
void all_clear_pending_clear(void);
void eeprom_wr_done_stat_refresh(void);
void service_msg_display(uint16_t a);
void service_msg_language_cycle(void);

#endif
