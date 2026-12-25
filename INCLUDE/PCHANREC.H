/* PCHANREC.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef PCHANREC_H
#define PCHANREC_H

#include "TYPES.H"

/* Peripheral-channel session record (6 bytes), one type per channel (same layout, different byte roles).
 * A @ cb5d (bank_45 task / bank_48 session), B @ cb98 (bank_4b task / bank_4e session).
 * [0] = session_state (the handler-table dispatch byte); [1..5] = status header, role-named per channel:
 *   A: close_code_a/close_code_b = event code that closed the session, cmd_status/cmd_state = command progress,
 *      retry_count = bounded by pchan_a_session_limit_a/_b.   B: tx_aux_flag, rx_state, rx_frame_count
 *      (bounded by pchan_b_rx_count_max/_alt); close_code is the last event code. */
typedef struct pchan_a_state {
    uint8_t session_state;   /* +0  cb5d */
    uint8_t close_code_a;    /* +1  cb5e */
    uint8_t cmd_status;      /* +2  cb5f */
    uint8_t close_code_b;    /* +3  cb60 */
    uint8_t cmd_state;       /* +4  cb61 */
    uint8_t retry_count;     /* +5  cb62 */
} pchan_a_state_t;
typedef struct pchan_b_state {
    uint8_t session_state;   /* +0  cb98 */
    uint8_t close_code;      /* +1  cb99 */
    uint8_t tx_aux_flag;     /* +2  cb9a */
    uint8_t raw_3;           /* +3  cb9b (not used by the channel-B code) */
    uint8_t rx_state;        /* +4  cb9c */
    uint8_t rx_frame_count;  /* +5  cb9d */
} pchan_b_state_t;

#endif
