/* APDTAB.H -- prototypes of the functions APDTAB.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef APDTAB_H
#define APDTAB_H

#include "TYPES.H"
#include "APDU.H"

uint16_t apdu_cmd_dispatch_by_type(apdu_frame_t *msg, void *arg);
uint16_t apdu_cmd_forward_to_ctx(void **msgp, const uint16_t *cell);
const uint16_t *apdu_cur_handler_get(void);
void apdu_handler_check(uint16_t arg);
uint16_t apdu_proto_open_dispatch(uint8_t arg);
uint16_t apdu_cmd_begin_by_class(uint8_t cls, const uint8_t *buf, uint8_t len, void *ctx);
uint16_t apdu_proto_drive_slot5(uint32_t p1, uint8_t p2, uint16_t p3);
uint16_t apdu_proto_drive_slot7(uint16_t arg1);
uint16_t apdu_proto_drive_slot9(void);
uint16_t apdu_proto_drive_slotb(void);
void apdu_proto_reset(uint16_t unused);
uint16_t apdu_resp_send_wrap(void *buf, uint16_t status);
void apdu_route_sel_token_by_sw(uint16_t arg1, uint16_t arg2);
void apdu_slotd_handler_call(void);

#endif
