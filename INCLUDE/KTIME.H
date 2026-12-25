/* KTIME.H -- prototypes of the functions the resident hand assembly RESIDENT\KTIME.ASM provides (one header per
   resident file).  The types they use come from the subsystem header(s)
   included here. */
#ifndef KTIME_H
#define KTIME_H

#include "TYPES.H"
#include "KERNEL.H"

void crit_exit_keep_ix(void);   /* hand asm, RESIDENT/KTIME.ASM */
void desc_stamp_now(void *u32dst);   /* hand asm, RESIDENT/KTIME.ASM */
void irq_disable(void);   /* hand asm, RESIDENT/KTIME.ASM */
void sched_lock(void);   /* hand asm, RESIDENT/KTIME.ASM */
void sched_unlock(void);   /* hand asm, RESIDENT/KTIME.ASM */
uint16_t tick_elapsed(uint16_t since);   /* hand asm, RESIDENT/KTIME.ASM */
uint16_t tick_get(void);   /* hand asm, RESIDENT/KTIME.ASM */
void wdog_strobe(void);   /* hand asm, RESIDENT/KTIME.ASM */

#endif
