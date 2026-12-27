/* ALMLOG.H -- prototypes of the functions ALMLOG.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef ALMLOG_H
#define ALMLOG_H

#include "TYPES.H"
#include "KERNEL.H"

void alarm_log_add(uint8_t ev);
void alarm_log_status_sync(void);
void alarm_show_entry(uint8_t idx);
uint8_t alarm_log_next(uint8_t idx);
uint8_t alarm_log_prev(uint8_t idx);
uint8_t alarm_log_first(void);
void alarm_list_open(void);
void call_answer_open_by_mode(void);
void call_auto_dial_enter(void);
uint8_t call_dial_confirm_check(void);
uint8_t call_dial_confirm_route_check(void);
void call_dial_confirm_enter(void);
void call_dial_end_codes_post(void);
void call_dial_route_start(uint8_t coin);
void call_msg_display_poll(void);
void call_msg_entry_advance_timed(void);
void call_route_auto_entry_load(uint8_t e);
void call_auto_dial_digits_load(void);
void call_state_auto_dial_hdlr(void);
uint8_t call_route_auto_entry(void);
uint8_t idle_notice_key(uint8_t key);
void idle_notice_start(void);
void idle_notice_stop(void);

#endif
