/* KIPC.H -- prototypes of the functions the resident hand assembly RESIDENT\KIPC.ASM provides (one header per
   resident file).  The types they use come from the subsystem header(s)
   included here. */
#ifndef KIPC_H
#define KIPC_H

#include "TYPES.H"
#include "KERNEL.H"

void cur_task_clr_ev_bits_exit(uint16_t a);   /* hand asm, RESIDENT/KIPC.ASM */
void cur_tcb_clear_all_flags6(uint8_t task);   /* hand asm, RESIDENT/KIPC.ASM */
void cur_tcb_clear_flags6(uint16_t a);   /* hand asm, RESIDENT/KIPC.ASM */
void cur_tcb_flags4_variant_zero(uint16_t a);   /* hand asm, RESIDENT/KIPC.ASM */
void evt_bcast_pending_set(uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
void task_block(uint16_t);   /* hand asm, RESIDENT/KIPC.ASM */
void task_clear_byte6(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
void task_clear_evt_bits(uint8_t task, uint16_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
void task_clear_flags4_locked(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
void task_clear_flags_lo4(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
void task_clear_flags_lo4_all(uint16_t task);   /* hand asm, RESIDENT/KIPC.ASM */
void task_clr_ev_bits_by_id_exit(uint16_t a, uint16_t b);   /* hand asm, RESIDENT/KIPC.ASM */
void task_evt_clear_locked(uint8_t task);   /* hand asm, RESIDENT/KIPC.ASM */
void task_flags_mask_sig_wrap(uint16_t a);   /* hand asm, RESIDENT/KIPC.ASM */
void task_flags_reset_clr_slots(uint8_t task);   /* hand asm, RESIDENT/KIPC.ASM */
void task_or_byte6(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
void task_or_flags4_locked(uint16_t a, uint16_t b);   /* hand asm, RESIDENT/KIPC.ASM */
void task_set_flag40(uint8_t task);   /* hand asm, RESIDENT/KIPC.ASM */
void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
void task_set_flags_cur(uint8_t timer, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
void task_signal_grp(uint8_t task, uint16_t flags);   /* hand asm, RESIDENT/KIPC.ASM */
void tcb_clear_bits_ix9_by_id(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
void tcb_or_flags4_by_id_locked(uint16_t a, uint16_t b);   /* hand asm, RESIDENT/KIPC.ASM */

#endif
