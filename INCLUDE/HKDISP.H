/* HKDISP.H -- prototypes of the functions HKDISP.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef HKDISP_H
#define HKDISP_H

#include "TYPES.H"
#include "CALL.H"

uint8_t L_03_5b05(void);   /* hand asm, ASM/HKDISP_3.ASI */
void L_03_5b51(uint16_t a);   /* hand asm, ASM/HKDISP_3.ASI */
void L_03_5e4f(void);   /* hand asm, ASM/HKDISP_5.ASI */
void L_03_5fb4(uint16_t a);   /* hand asm, ASM/HKDISP_7.ASI */
void L_03_5fd8(void);   /* hand asm, ASM/HKDISP_7.ASI */
uint8_t b03_gap_5587(void);   /* hand asm, ASM/HKDISP.ASI */
void hook_table_reset_default(void);
uint8_t reg_hl_high_to_a(uint16_t a);   /* hand asm, ASM/HKDISP_8.ASI */
uint8_t reg_hl_low_to_a(uint16_t a);   /* hand asm, ASM/HKDISP_9.ASI */
uint8_t rx_ring_pop_record(uint16_t *a, uint8_t *b, uint16_t *c);   /* hand asm, ASM/HKDISP_7.ASI */

#endif
