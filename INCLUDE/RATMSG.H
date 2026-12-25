/* RATMSG.H -- prototypes of the functions RATMSG.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef RATMSG_H
#define RATMSG_H

#include "TYPES.H"
#include "CALL.H"

void msgq_init_buf_set_cursor(uint8_t col);
int rate_msg_display_handler_large(uint8_t unused_arg);
void rate_msg_start(uint8_t flag);
void rate_msg_stop(void);

#endif
