/* CRDATR.H -- prototypes of the functions CRDATR.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRDATR_H
#define CRDATR_H

#include "TYPES.H"
#include "CARD.H"

void card_op_status_post_event_8(void);
uint16_t card_power_probe_clear_c2(void);
void card_slot1_task_signal(void);
void card_slot_set_handler(struct card_slot *s, uint8_t idx);
void card_slots_init(void);
uint8_t slot_activate(struct card_slot *s);   /* hand asm, ASM/CRDATR.ASI */

#endif
