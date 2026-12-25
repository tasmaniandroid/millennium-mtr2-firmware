/* HEAPTONE.H -- prototypes of the functions the resident hand assembly RESIDENT\HEAPTONE.ASM provides (one header per
   resident file).  The types they use come from the subsystem header(s)
   included here. */
#ifndef HEAPTONE_H
#define HEAPTONE_H

#include "TYPES.H"
#include "KERNEL.H"

void call_tone_state_b_set_flag(const uint8_t *buf);   /* hand asm, RESIDENT/HEAPTONE.ASM */
void tone_seq_stop(void);   /* hand asm, RESIDENT/HEAPTONE.ASM */

#endif
