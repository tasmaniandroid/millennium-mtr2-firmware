/* CRT0.H -- prototypes of the functions the resident hand assembly RESIDENT\CRT0.ASM provides (one header per
   resident file).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRT0_H
#define CRT0_H

#include "TYPES.H"
#include "KERNEL.H"

void itc_enable_int1(void);   /* hand asm, RESIDENT/CRT0.ASM */
void sram_magic_init_c033_bit1(uint8_t);   /* hand asm, RESIDENT/CRT0.ASM */

#endif
