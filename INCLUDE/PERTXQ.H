/* PERTXQ.H -- prototypes of the functions PERTXQ.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef PERTXQ_H
#define PERTXQ_H

#include "TYPES.H"
#include "PERIPH.H"

void error_report(uint16_t err);   /* hand asm, ASM/PERTXQ.ASI */
void periph_cmd_disp_large(uint8_t cmd);
void periph_rx_frame_handle(uint8_t flags);
void periph_rxq_drain(void);
uint8_t periph_state_machine(void);
void periph_task_a_start_tmr_4b(void);
uint8_t periph_txq_put_byte_flag10(uint8_t ch);
uint8_t periph_txq_put_bytes(const uint8_t *buf, uint8_t n);
uint8_t periph_txq_put_char(uint8_t ch);
void task10_clear_evt_and_flags(void);

#endif
