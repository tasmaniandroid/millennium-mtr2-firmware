/* CALCLTBL.H -- prototypes of the functions CALCLTBL.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALCLTBL_H
#define CALCLTBL_H

#include "TYPES.H"
#include "CALL.H"

uint16_t call_class_table_lookup(uint8_t code);
uint8_t call_class_table_scan(uint16_t code);
void call_evcodes_29_2a_28_arg(uint8_t a);
void call_record_build(uint8_t *digits);
void call_record_publish(void);
void call_record_setup(void);
void call_state_enter_11(void);
void call_wait_in_substate_23(void);
uint8_t term_check_a(void);
uint8_t term_check_b(void);

#endif
