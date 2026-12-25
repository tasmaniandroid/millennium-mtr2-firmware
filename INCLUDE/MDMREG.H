/* MDMREG.H -- prototypes of the functions MDMREG.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef MDMREG_H
#define MDMREG_H

#include "TYPES.H"
#include "NCC.H"

void b03_gap_64af(uint8_t reg, uint8_t val);   /* hand asm, ASM/MDMRE_19.ASI */
void modem_opt_write(void);   /* hand asm, ASM/MDMREG_3.ASI */
void modem_probe_variant(void);   /* hand asm, ASM/MDMRE_21.ASI */
void modem_pulse_reg1(void);   /* hand asm, ASM/MDMREG.ASI */
void modem_regs_init_full(uint8_t a);   /* hand asm, ASM/MDMREG_2.ASI */
void modem_set_mode_5b(uint8_t a);   /* hand asm, ASM/MDMRE_12.ASI */
void modem_set_receive(void);   /* hand asm, ASM/MDMREG_5.ASI */
void modem_set_transmit(void);   /* hand asm, ASM/MDMREG_7.ASI */
void modem_set_tx_var_b(void);   /* hand asm, ASM/MDMREG_8.ASI */
void modem_set_tx_var_c(uint8_t a);   /* hand asm, ASM/MDMREG_9.ASI */
void modem_write_cr0_1b(void);   /* hand asm, ASM/MDMREG_4.ASI */
void modem_write_cr1_08_cr0_1b(void);   /* hand asm, ASM/MDMREG_6.ASI */
void modem_write_cr1_08_cr0_5b(uint8_t a);   /* hand asm, ASM/MDMRE_13.ASI */
void modem_write_cr3_00(uint8_t a);   /* hand asm, ASM/MDMRE_14.ASI */
void modem_write_cr3_80(void);   /* hand asm, ASM/MDMRE_15.ASI */
void modem_write_cr4_05(uint8_t a);   /* hand asm, ASM/MDMRE_10.ASI */
void modem_write_cr4_0d(uint8_t a);   /* hand asm, ASM/MDMRE_11.ASI */

#endif
