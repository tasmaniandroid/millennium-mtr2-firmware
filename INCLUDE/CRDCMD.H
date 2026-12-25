/* CRDCMD.H -- prototypes of the functions CRDCMD.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRDCMD_H
#define CRDCMD_H

#include "TYPES.H"
#include "CARD.H"

uint8_t card_cmd_precheck(struct card_slot *s);
void card_reply_status(uint16_t sw);
uint8_t card_slot_ready(struct card_slot *slot);
uint8_t swipe_sensors_read_wrapper(void);

#endif
