/* CARDTYPS.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef CARDTYPS_H
#define CARDTYPS_H

#include "TYPES.H"

typedef void (*card_state_fn)(struct card_ctx *ctx, uint8_t byte);   /* ctx+0x14 / ctx+0x16 / ctx+0x18 */

struct card_ctx {
    uint8_t  flags;               /* +00 T1: bit0 more-data chain, bit2 rx overflow, bit3 tx done (T0: bit3) */
    uint8_t  pad1[2];
    uint8_t *cfg;                 /* +03 -> &slot->protocol */
    uint8_t *aux;                 /* +05 ATR: -> slot->atr  */
    uint8_t *cmd;                 /* +07 cmd: [2]=len(T1) [4..8]=T0 header, data at +9 */
    uint8_t *resp;                /* +09 resp: [2..3]=len, data at +4 */
    uint8_t  hdr[5];              /* +0b T0 5-byte header (CLA INS P1 P2 P3) */
    uint8_t *ptr;                 /* +10 */
    uint8_t  count;               /* +12 (ATR: Y-nibble mask / remaining) */
    uint8_t  wait;                /* +13 */
    card_state_fn rx_state;       /* +14 */
    card_state_fn tx_state;       /* +16 (T1) */
    card_state_fn done;           /* +18 (T1 completion) */
    uint8_t  pad1a;
    uint8_t  tx_nad, tx_pcb, tx_len; /* +1b +1c +1d */
    uint8_t  rx_nad, rx_pcb, rx_len; /* +1e +1f +20 */
    uint16_t bwt;                 /* +21 */
    uint8_t  ck[2];               /* +23 running LRC / CRC */
    uint8_t *tx_src;              /* +25 */
    uint8_t *tx_base;             /* +27 */
    uint8_t *rx_dst;              /* +29 */
    uint8_t *rx_base;             /* +2b */
    uint8_t  err_retry;           /* +2d */
    uint8_t  resync_retry;        /* +2e */
    uint8_t  mode;                /* +2f 0 idle/err, 1 tx-then-rx, 2 done */
    uint16_t timeout;             /* +30 */
};

#endif
