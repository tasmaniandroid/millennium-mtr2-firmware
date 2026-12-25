/* CRDREPLY.H -- prototypes of the functions CRDREPLY.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRDREPLY_H
#define CRDREPLY_H

#include "TYPES.H"
#include "CARD.H"

void card_line_release(void);
void card_op_reply_clear_post(uint16_t sw);
void card_cursor_reset(void);
void card_power_prepare(void);
void card_seek(uint16_t target);
void card_slot_reply_build(const uint8_t *msg, uint16_t sw);

#endif
