/* SLE4406.H -- prototypes of the functions the resident hand assembly RESIDENT\SLE4406.ASM provides (one header per
   resident file).  The types they use come from the subsystem header(s)
   included here. */
#ifndef SLE4406_H
#define SLE4406_H

#include "TYPES.H"
#include "CARD.H"

uint8_t ReadSle4406Byte(void);   /* hand asm, RESIDENT/SLE4406.ASM */
uint8_t ReadSle4406CardPresentBit(void);   /* hand asm, RESIDENT/SLE4406.ASM */
void ResetSle4406Card(void);   /* hand asm, RESIDENT/SLE4406.ASM */
void SetSle4406ClockLow(void);   /* hand asm, RESIDENT/SLE4406.ASM */
uint8_t __bitmask_n(uint8_t n, uint8_t e);   /* hand asm, RESIDENT/SLE4406.ASM */
void card_bus_c1_clear_bit2(void);   /* hand asm, RESIDENT/SLE4406.ASM */
void card_c2_clear_bit2(void);   /* hand asm, RESIDENT/SLE4406.ASM */
void card_c2_clear_bit3(void);   /* hand asm, RESIDENT/SLE4406.ASM */
void card_c2_set_bit2(void);   /* hand asm, RESIDENT/SLE4406.ASM */
void card_clock_bit(void);   /* hand asm, RESIDENT/SLE4406.ASM */
void card_line_arm(void);   /* hand asm, RESIDENT/SLE4406.ASM */
void card_line_reset(void);   /* hand asm, RESIDENT/SLE4406.ASM */
void card_pin_prep_clk_low(void);   /* hand asm, RESIDENT/SLE4406.ASM */
void card_pin_prep_rst_high(void);   /* hand asm, RESIDENT/SLE4406.ASM */
void card_pin_prep_rst_low(void);   /* hand asm, RESIDENT/SLE4406.ASM */
uint8_t card_read_byte_adv(void);   /* hand asm, RESIDENT/SLE4406.ASM */
void card_reset(void);   /* hand asm, RESIDENT/SLE4406.ASM */
void card_rst_high(void);   /* hand asm, RESIDENT/SLE4406.ASM */
void card_write_byte(uint8_t b);   /* hand asm, RESIDENT/SLE4406.ASM */
uint8_t popcount8(uint8_t x);   /* hand asm, RESIDENT/SLE4406.ASM */

#endif
