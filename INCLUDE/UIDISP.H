/* UIDISP.H -- prototypes of the functions UIDISP.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef UIDISP_H
#define UIDISP_H

#include "TYPES.H"
#include "UI.H"

void display_put_packed_nibbles(const uint8_t *s);
void display_text_line_ab08_tbl();
void display_text_line_from_tbl(uint8_t row, uint16_t v);
void ui_primary_slot_set(uint16_t st, uint8_t b);
void ui_secondary_slot_set(uint16_t st, uint8_t bits, uint8_t b);
void ui_slots_reset_task13(void);
void ui_state_post_notify(uint16_t st, uint8_t b, uint16_t ticks);
void ui_secondary_state_set(uint16_t st, uint8_t bits, uint8_t b);
void display_class_text_line20(void);
void ui_state_set(uint16_t st);
void ui_state_set_clear_aux(uint8_t arg);
void ui_state_set_ex(uint16_t st, uint8_t b);
int ui_task_handler(int unused);
void ui_task_start_reset(void);

#endif
