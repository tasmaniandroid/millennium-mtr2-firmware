/* HEAPTONE.H -- prototypes of the functions the resident hand assembly RESIDENT\HEAPTONE.ASM provides (one header per
   resident file).  The types they use come from the subsystem header(s)
   included here. */
#ifndef HEAPTONE_H
#define HEAPTONE_H

#include "TYPES.H"
#include "KERNEL.H"

void tone_dial_post_mode_clear(const uint8_t *buf);   /* hand asm, RESIDENT/HEAPTONE.ASM */
void tone_dial_post_mode_set(const uint8_t *buf);   /* hand asm, RESIDENT/HEAPTONE.ASM */
void tone_seq_stop(void);   /* hand asm, RESIDENT/HEAPTONE.ASM */

#endif
