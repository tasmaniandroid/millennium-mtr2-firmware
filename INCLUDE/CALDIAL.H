/* CALDIAL.H -- prototypes of the functions CALDIAL.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALDIAL_H
#define CALDIAL_H

#include "TYPES.H"
#include "CALL.H"

uint8_t call_alloc_route_code_gate(void);
uint8_t call_cond_line_flg_bit3_clr(void);
uint8_t call_cond_line_flg_bit3_set(void);
void call_dial_complete_route(void);
uint8_t call_gate_by_cls_rate_mode(uint8_t a, uint8_t b);
uint8_t call_rate_not2_or_flag_chk(void);
void call_save_dial_buf_by_type(uint8_t kind);
void call_dial_start_dispatch(void);
void call_dial_compare_step2(void);
void call_dial_set_nibble8_step0(void);
void call_commit_dialed_number(void);
uint8_t call_cfg_flag_by_coinbox(void);
uint8_t call_setup_dialed_number(void);

#endif
