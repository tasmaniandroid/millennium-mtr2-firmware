/* UICLINPT.H -- prototypes of the functions UICLINPT.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef UICLINPT_H
#define UICLINPT_H

#include "TYPES.H"
#include "UI.H"

int ui_call_screen_event_hdlr(int unused);
int ui_call_screen_input_hdlr(int unused);

#endif
