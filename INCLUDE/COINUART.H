/* COINUART.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef COINUART_H
#define COINUART_H

#include "TYPES.H"

struct periph_frame_buf_s {            /* 0x20 bytes */
    uint8_t raw_0[1];  /* +00 */
    uint8_t periph_status_aux_byte;  /* +01  status byte from the 'B' frame [inferred] */
    uint8_t periph_status_frame_byte;  /* +02  status byte from the 'B' frame [inferred] */
    uint8_t raw_3[5];  /* +03 */
    uint8_t periph_rx_ringbuf[0x16];  /* +08 */
    uint8_t periph_b8ff1;  /* +1e */
    uint8_t raw_1f[1];  /* +1f */
};
struct coin_uart_soft_state_s {            /* 0x30 bytes */
    uint8_t raw_0[1];  /* +00 */
    uint8_t periph_cur_cmd;  /* +01  command byte being assembled (0 = none; 0xff = init burst) */
    uint8_t periph_frame_cnt;  /* +02  bytes accumulated in the frame buffer */
    struct periph_frame_buf_s periph_frame_buf;  /* +03  frame payload buffer (4 bytes used by the 0xff frame) */
    uint8_t raw_23[10];  /* +23 */
    uint8_t periph_b8ffd;  /* +2d */
    uint8_t raw_2e[2];  /* +2e */
};

#endif
