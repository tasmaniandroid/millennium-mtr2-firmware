/* CARDSLOT.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef CARDSLOT_H
#define CARDSLOT_H

#include "TYPES.H"

struct card_slot;
typedef uint16_t (*card_op_cb_fn)(struct card_slot *, uint8_t);
union card_op_cb_u { uint16_t w; card_op_cb_fn fn; };   /* +27c: stored as a near address (w) or called (fn) */
#pragma pack(push, 1)
/* The card configuration/ATR record; ctx->cfg points at &slot->protocol (slot+2). */
struct card_slot {
    uint8_t  res0;                /* +00 */
    uint8_t  state;               /* +01 bit3 = activating, bit4 = activated */
    uint8_t  protocol;            /* +02 T (0 or 1) -- cfg+0 */
    uint8_t  ts;                  /* +03 TS convention byte (3b direct / 3f inverse) -- cfg+1 */
    uint16_t rate;                /* +04 baud divisor from TA1 (card_calc_rate) */
    uint8_t  tc1;                 /* +06 copy of TC1 (extra guard) */
    uint16_t wwt;                 /* +07 work waiting time (T=0) / T=1 timer */
    uint8_t  flags;               /* +09 bit1 = CRC epilogue, bit2 = IFS request, bit0 = ? -- cfg+7 */
    uint8_t  ifsc;                /* +0a card IFSC (default 0x20) -- cfg+8 */
    uint8_t  ifsd;                /* +0b */
    uint16_t bwt;                 /* +0c T=1: 0x0500 default; later guard time from TB */
    uint16_t rxlen;               /* +0e T=1: 0x0014 */
    uint8_t  ns;                  /* +10 N(S) -- cfg+0xe */
    uint8_t  nr;                  /* +11 N(R) -- cfg+0xf */
    uint16_t card_slot2_buf_ptr;  /* +12 (slot A: buffer ptr; slot B cell card_slot2_ctx_ptr) */
    uint8_t  atr[0x52];           /* +14 TS,T0,TA1,TB1,TC1,TD1,... (4-byte groups); historical bytes at atr+0x42; TCK at atr+0x51 */
    uint8_t  pad66[0x274 - 0x66]; /* +66 */
    uint16_t card_slot2_vec_a;    /* +274 (slot B cell card_slot2_vec_d) */
    uint16_t card_slot2_vec_b;    /* +276 (slot B cell card_slot2_handler_ptr) */
    uint16_t card_slot2_vec_c;    /* +278 (slot B cell card_slot2_init_const) */
    uint16_t handler;             /* +27a ptr into card_handler_table */
    union card_op_cb_u op_cb;               /* +27c optional op callback (called by card_call_op_cb_*) */
};

#endif
