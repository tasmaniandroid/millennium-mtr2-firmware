/* MSGREQ.H -- prototypes of the functions MSGREQ.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef MSGREQ_H
#define MSGREQ_H

#include "TYPES.H"
#include "UI.H"

void msg_table_select_and_expand(uint16_t idx);
void ui_msg_request_4_a0(void);

#endif
