/* APDUFN.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef APDUFN_H
#define APDUFN_H

#include "TYPES.H"

typedef uint16_t (*apdu_fn)();
/* One protocol-table entry (15 bytes, stride 0x0F); the table lives in ROM at bank_78:5000. */
typedef struct apdu_proto_entry {
    uint8_t  proto_class;  /* +0x00 class matched against cc75 by apdu_cmd_begin_by_class      */
    apdu_fn  open;         /* +0x01 -> apdu_session_ctl_dispatch(arg)                          */
    apdu_fn  cmd;          /* +0x03 -> apdu_session_step_1  (command handler, 0 = unused)      */
    apdu_fn  slot5;        /* +0x05 -> apdu_sess_start_u32_check                            */
    apdu_fn  slot7;        /* +0x07 -> apdu_op_return_sw_ok_stub                                   */
    apdu_fn  slot9;        /* +0x09 -> apdu_session_step_4                                     */
    apdu_fn  slotb;        /* +0x0B -> apdu_session_step_2                                     */
    apdu_fn  slotd;        /* +0x0D -> apdu_session_step_current                               */
} apdu_proto_entry_t;
struct apdu_cmd_buf_s {            /* 0x26 bytes */
    uint8_t raw_0[32];  /* +00 */
    uint8_t apdu_class;  /* +20  class of the command being dispatched */
    uint8_t apdu_open_arg;  /* +21  argument handed to every entry's open handler */
    const uint16_t *apdu_cur_ctx;  /* +22  active session cell (-> handler fn ptr), or 0 */
    const struct apdu_proto_entry *apdu_cur_entry;  /* +24  protocol-table entry currently being driven (apdu_proto_entry_t, apdu_env.h) */
};

#endif
