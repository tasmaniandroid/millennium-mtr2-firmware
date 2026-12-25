/* TMRUPTM.H -- prototypes of the functions TMRUPTM.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef TMRUPTM_H
#define TMRUPTM_H

#include "TYPES.H"
#include "KERNEL.H"

void eeprom_commit_delay(void);   /* hand asm, ASM/TMRUPT_2.ASI */
void uptime_tick_service(void);   /* hand asm, ASM/TMRUPTM.ASI */

#endif
