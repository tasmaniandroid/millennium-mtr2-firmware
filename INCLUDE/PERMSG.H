/* PERMSG.H -- prototypes of the functions PERMSG.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef PERMSG_H
#define PERMSG_H

#include "TYPES.H"
#include "PERIPH.H"

void periph_msg_slot_release(void *msg);
uint16_t periph_msg_transmit(void **msgp);
void *periph_reply_alloc(uint8_t endpoint);
void periph_subsys_init_mode0(void);
void periph_subsys_init_mode1(void);
void periph_subsys_init_mode2(void);
int peripheral_cmd_result_handler(int unused);
uint16_t swap_byte_pair(struct byte_pair v);

#endif
