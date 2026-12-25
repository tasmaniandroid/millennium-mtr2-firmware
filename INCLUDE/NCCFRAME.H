/* NCCFRAME.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef NCCFRAME_H
#define NCCFRAME_H

#include "TYPES.H"

struct ncc_ctl_frame {            /* 0x107 bytes @ 8440: control (ack/nack/disconnect) frame buffer */
    uint8_t raw_0[7];             /* +00 */
    uint8_t ram_8447;             /* +07 (boot value 2) */
    uint8_t ncc_tx_flags;         /* +08 L2 tx flags: seq | ack/nack/disconnect bits */
    uint8_t ram_8449;             /* +09 (boot value 5) */
    uint8_t raw_a[0x107 - 10];    /* +0a */
};
struct ncc_data_frame {           /* 0x107 bytes @ 8547: data frame buffer */
    uint8_t raw_0[7];             /* +00 */
    uint8_t ram_854e;             /* +07 (boot value 2) */
    uint8_t ncc_data_flags;       /* +08 */
    uint8_t ncc_tx_len;           /* +09 bytes already placed in the tx frame | running length of data appended */
    uint8_t raw_a[0x107 - 10];    /* +0a */
};
struct ncc_terminal_id_s {        /* 5 bytes @ 8657: terminal id (BCD) */
    uint8_t ncc_terminal_id_bcd;  /* +00 */
    uint8_t ncc_terminal_id_b1;   /* +01 terminal-id continuation */
    uint8_t ncc_terminal_id_b2;   /* +02 */
    uint8_t ncc_terminal_id_b3;   /* +03 */
    uint8_t terminal_id_cont_byte;/* +04 */
};
union ncc_terminal_id_u { struct ncc_terminal_id_s f; uint8_t raw[0x5]; };   /* .f = typed members, .raw = byte view of the same cell */

#endif
