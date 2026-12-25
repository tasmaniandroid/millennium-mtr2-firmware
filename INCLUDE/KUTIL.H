/* KUTIL.H -- prototypes of the functions the resident hand assembly RESIDENT\KUTIL.ASM provides (one header per
   resident file).  The types they use come from the subsystem header(s)
   included here. */
#ifndef KUTIL_H
#define KUTIL_H

#include "TYPES.H"
#include "KERNEL.H"

void delay_loop(uint16_t v);   /* hand asm, RESIDENT/KUTIL.ASM */
void delay_then_store_byte(uint8_t *a, uint8_t *b, uint16_t c);   /* hand asm, RESIDENT/KUTIL.ASM */
void inc_u16_at(uint16_t *counter, uint16_t sum);   /* hand asm, RESIDENT/KUTIL.ASM */
void sched_locked_copy4_inc_u32(uint8_t *dst, uint8_t *src);   /* hand asm, RESIDENT/KUTIL.ASM */
void sched_locked_delta_update();   /* K&R declaration: the ROM code passes promoted arguments */   /* hand asm, RESIDENT/KUTIL.ASM */
void sched_locked_snapshot2(uint16_t *src, uint16_t arg);   /* hand asm, RESIDENT/KUTIL.ASM */
void sched_locked_snapshot4(void *dst, void *src);   /* hand asm, RESIDENT/KUTIL.ASM */
void sched_locked_store8_clear_u16(uint8_t *dst, uint8_t val, uint16_t *clr);   /* hand asm, RESIDENT/KUTIL.ASM */
uint8_t sum8_buf(void *buf, uint16_t len);   /* hand asm, RESIDENT/KUTIL.ASM */

#endif
