/* HWP40B3.H -- prototypes of the functions HWP40B3.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef HWP40B3_H
#define HWP40B3_H

#include "TYPES.H"
#include "HW.H"

void speech_phrase_strobe(void);
void msg_table_select_and_expand(uint16_t idx);
void p40_clear_bit3(void);
void ui_msg_request_4_a0(void);

#endif
