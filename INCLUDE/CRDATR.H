/* CRDATR.H -- prototypes of the functions CRDATR.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRDATR_H
#define CRDATR_H

#include "TYPES.H"
#include "CARD.H"

uint16_t card_op_return_zero(uint16_t arg);
void card_op_status_post_event_8(void);
uint16_t card_power_probe_clear_c2(void);
void card_set_rate_table_ptr(struct card_slot *s, uint8_t idx);
void card_slots_init(void);
void card_task_signal_0x23(void);
uint8_t slot_activate(struct card_slot *s);   /* hand asm, ASM/CRDATR.ASI */

#endif
