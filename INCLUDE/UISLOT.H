/* UISLOT.H -- prototypes of the functions UISLOT.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef UISLOT_H
#define UISLOT_H

#include "TYPES.H"
#include "UI.H"

void periph_task14_clear_notify(void);
int periph_ui_event_handler_task14(uint16_t unused);
void ui_slot_ctl(uint8_t flags, uint8_t id, uint16_t word);
void ui_slot_ctl_post_0x11(uint16_t word);
void speech_prompt_state_reset(void);
void ui_msg_request(uint8_t m, uint16_t word);

#endif
