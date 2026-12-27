/* CALTONE.H -- prototypes of the functions CALTONE.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALTONE_H
#define CALTONE_H

#include "TYPES.H"
#include "CALL.H"

void call_dial_buffer_assemble(void);
uint8_t call_dial_marker_build(uint8_t *p);
void call_dial_rec_flags_build(void);
uint8_t call_flag_bit_test(void);
void call_line_slot_select_start(uint16_t flags, uint8_t slot);
void call_state_key_noop(uint16_t key);
uint8_t call_line_rec_plain_test(uint8_t v);
void call_tone_state_select(void);
void event_need_more(void);
uint8_t route_list_find_type(uint8_t *digits, uint8_t hi, uint8_t lo, uint8_t *pos, uint8_t *idx);

#endif
