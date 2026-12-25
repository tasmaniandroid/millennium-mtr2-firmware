/* PCHBMAIN.H -- prototypes of the functions PCHBMAIN.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef PCHBMAIN_H
#define PCHBMAIN_H

#include "TYPES.H"
#include "PCHAN.H"

void b4b_gap_5062(uint16_t qid, uint8_t kind, uint16_t off);
void card_msg_0f09_send_wait_b(uint16_t code);
void pchan_b_clear_wait_flags(void);
void pchan_b_close_link(void);
uint8_t pchan_b_open_request(uint8_t arg1, uint8_t arg2);
uint8_t pchan_b_close_request(uint8_t arg1);
void pchan_b_flush_request(uint8_t arg1);
void pchan_b_send_queue3(bufh_t *h);
void pchan_b_send_queue4(bufh_t *h);
void pchan_b_state_init(uint8_t mode);
void pchan_b_submit_outq3(bufh_t *h);
void pchan_b_submit_outq4(bufh_t *h);
uint16_t pchan_b_task_main(void);

#endif
