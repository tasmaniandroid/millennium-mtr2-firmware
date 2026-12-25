/* CRDT1.H -- prototypes of the functions CRDT1.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRDT1_H
#define CRDT1_H

#include "TYPES.H"
#include "CARD.H"

void card_atr_rx_ts_byte(uint8_t b);
void card_t1_rx_i_block_handler(uint8_t n);
void card_t1_send_i_block(void);
void card_t1_send_r_block(uint8_t nr, uint8_t err);
void card_t1_xchg_done_clr_ctx30(void);
void card_t0_ctx_set_send_header();   /* hand asm, ASM/CRDT1.ASI: K&R, its callers pass default-promoted arguments */
void b5d_t0_tx_done_cb_5c76();   /* hand asm, ASM/CRDT1.ASI: K&R, its callers pass default-promoted arguments */

#endif
