/* PERLINK.H -- prototypes of the functions PERLINK.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef PERLINK_H
#define PERLINK_H

#include "TYPES.H"
#include "PERIPH.H"

uint8_t coin_enable_table_send_next(uint8_t c);
void periph_cmd_arg_dispatch(uint8_t arg);
void periph_link_reset(void);
uint8_t periph_phase_request_push(uint8_t arg);
uint8_t periph_cmd_start_by_bits(uint8_t bits);
int periph_poll_main_handler(int unused);
void periph_state_clear3(void);
uint8_t periph_tx_bytes(const uint8_t *p, uint8_t n);

#endif
