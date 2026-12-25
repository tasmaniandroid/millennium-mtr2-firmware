/* KSCHED.H -- prototypes of the functions the resident hand assembly RESIDENT\KSCHED.ASM provides (one header per
   resident file).  The types they use come from the subsystem header(s)
   included here. */
#ifndef KSCHED_H
#define KSCHED_H

#include "TYPES.H"
#include "KERNEL.H"

void context_push(uint8_t task, uint16_t events, uint8_t arg);   /* hand asm, RESIDENT/KSCHED.ASM */
void sys_event_word_or_hl(uint16_t bits);   /* hand asm, RESIDENT/KSCHED.ASM */
uint8_t task_id_valid(uint16_t a);   /* hand asm, RESIDENT/KSCHED.ASM */
uint8_t task_swap_byte1(uint8_t task_id, uint8_t new_val);   /* hand asm, RESIDENT/KSCHED.ASM */

#endif
