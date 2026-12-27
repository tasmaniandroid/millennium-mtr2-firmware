/* SIONCC1.H -- prototypes of the functions SIONCC1.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef SIONCC1_H
#define SIONCC1_H

#include "TYPES.H"
#include "NCC.H"

void asci1_set_rate_cfg(uint8_t on);   /* hand asm, ASM/SIONCC_6.ASI */
void asci1_tx_int_enable(void);
uint8_t crc16_table_calc(uint16_t len, const uint8_t *data, uint8_t *out2);   /* hand asm, ASM/SIONCC_8.ASI */
uint8_t crc16_table_calc_accum(uint16_t n, uint8_t *buf, uint16_t *crc);   /* hand asm, ASM/SIONCC_8.ASI */
void modem_asci1_tx_next_byte(void);   /* hand asm, ASM/SIONCC_2.ASI */

#endif
