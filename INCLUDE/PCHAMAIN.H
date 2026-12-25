/* PCHAMAIN.H -- prototypes of the functions PCHAMAIN.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef PCHAMAIN_H
#define PCHAMAIN_H

#include "TYPES.H"
#include "PCHAN.H"

uint16_t b45_thunk_5028(uint16_t a, uint16_t b);
void card_msg_0f09_send_wait(uint16_t code);
void pchan_a_build_data_frame(uint8_t mode, uint8_t end_char, uint8_t want_xon, bufh_t *payload);
void pchan_a_clear_wait_flags(void);
void pchan_a_close_link(void);
void pchan_a_cmd_03_4args(const uint8_t a[4]);
void pchan_a_cmd_04_and_data(bufh_t *file_info);
void pchan_a_cmd_08_no_args(void);
void pchan_a_cmd_0a_4args(const uint8_t a[4]);
void pchan_a_cmd_0b_4args(const uint8_t a[4]);
void pchan_a_cmd_10_no_args(void);
void pchan_a_cmd_send_tmpl_259(void);
void pchan_a_cmd_send_tmpl_25c(void);
uint8_t pchan_a_open_request(uint8_t a, uint8_t a2);
uint8_t pchan_a_get_params(uint8_t chan, uint8_t out[3]);
uint8_t pchan_a_close_request(uint8_t arg1);
void pchan_a_flush_request(uint8_t arg1);
void pchan_a_purge_outq4(void);
void pchan_a_send_queue3(bufh_t *h);
void pchan_a_send_queue4(bufh_t *h);
void pchan_a_send_zrqinit_hex(void);
void pchan_a_state_init(uint8_t mode);
uint16_t pchan_a_task_main(void);

#endif
