/* EEPCFGRW.H -- prototypes of the functions EEPCFGRW.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef EEPCFGRW_H
#define EEPCFGRW_H

#include "TYPES.H"
#include "KERNEL.H"

uint8_t config_block_rw(void *src, uint8_t off, uint16_t len);
void eeprom_read_words(void *dst, uint16_t n);   /* hand asm, ASM/EEPCFGRW.ASI */
void eeprom_write_word(uint8_t mode, const uint8_t *src, uint8_t off);   /* hand asm, ASM/EEPCFGRW.ASI */
void eeprom_read_words_rel(void *base, uint8_t off);   /* hand asm, ASM/EEPCFGRW.ASI */

#endif
