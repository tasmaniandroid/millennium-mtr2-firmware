/* UIMODE.H -- prototypes of the functions UIMODE.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef UIMODE_H
#define UIMODE_H

#include "TYPES.H"
#include "UI.H"

void ui_call_screen_enter_mode(uint8_t mode);
void ui_key_event_2_handler(uint8_t flags);
void ui_key_event_c00d_18_hdlr(void);
void ui_lang_msg_timer_update();   /* K&R declaration: the ROM code passes promoted arguments */
void ui_mode_select_and_enter(void);
void ui_post_result_to_task10(uint8_t r);
void ui_screen_poll_dispatch(void);
void ui_screen_state_init(void);

#endif
