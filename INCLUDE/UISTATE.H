/* UISTATE.H -- prototypes of the functions UISTATE.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef UISTATE_H
#define UISTATE_H

#include "TYPES.H"
#include "UI.H"

void ui_event_handler(uint8_t flags, uint8_t cause);
void ui_mode_start_dispatch(uint8_t flags);
void ui_noop_stub(void);
void ui_screen_enter_idle_by_sel(uint8_t sel);
void ui_screen_reset_to_1(void);
void ui_swipe_stat_screen_sel(void);

#endif
