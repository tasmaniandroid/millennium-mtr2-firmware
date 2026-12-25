/* SIOCSIO.H -- prototypes of the functions SIOCSIO.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef SIOCSIO_H
#define SIOCSIO_H

#include "TYPES.H"
#include "NCC.H"

void call_input_pending_dec(void);   /* hand asm, ASM/SIOCSI_4.ASI */
void csio_abort_reset(void);
void csio_release_bus(void);
void csio_state_reset(void);
void periph_txq_empty_flag_inc(void);   /* hand asm, ASM/SIOCSI_4.ASI */
void sig929d_clear_bits(uint16_t, uint16_t);   /* hand asm, ASM/SIOCSIO.ASI */
void sig929d_set_bits(uint8_t a, uint8_t b);   /* hand asm, ASM/SIOCSIO.ASI */

#endif
