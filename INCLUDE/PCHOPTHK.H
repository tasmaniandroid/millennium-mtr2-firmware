/* PCHOPTHK.H -- prototypes of the functions PCHOPTHK.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef PCHOPTHK_H
#define PCHOPTHK_H

#include "TYPES.H"
#include "PCHAN.H"

uint8_t pchan_mgr_close_link_finish(void);
void pchan_mgr_cmd_state_step(uint8_t cmd);
uint16_t pchan_mgr_endpoint_handler(uint8_t *m, uint16_t reply);
void pchan_mgr_init_mode0(void);
void pchan_mgr_init_mode1(void);
void pchan_mgr_init_mode2(void);
void pchan_mgr_rd_chain_cmd_hdlr(uint16_t h);   /* hand asm, ASM/PCHOPTHK.ASI */
void pchan_mgr_rx_chan_or_drop(uint32_t *h);
void pchan_mgr_status_evt_hdlr(uint8_t ev);
uint8_t pchan_mgr_tx_line_or_drop(uint8_t *arg1);

#endif
