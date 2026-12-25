/* UIEVT.H -- prototypes of the functions UIEVT.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef UIEVT_H
#define UIEVT_H

#include "TYPES.H"
#include "UI.H"

void ui_call_charge_disp_update(uint8_t key);
int ui_input_event_handler_large(int unused);
void ui_show_msg_0f_2(void);
void ui_idle_status_refresh();   /* K&R declaration: the ROM code passes promoted arguments */
void ui_show_msg_1b_or_32_by_thr(void);

#endif
