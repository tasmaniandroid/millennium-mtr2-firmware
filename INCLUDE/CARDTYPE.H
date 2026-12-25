/* CARDTYPE.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef CARDTYPE_H
#define CARDTYPE_H

#include "TYPES.H"

typedef struct card_type {   /* byte offsets recovered from the address arithmetic (ae1f + i*0x24 + k)   */
    uint8_t bin_lo[3];      /* +0x00 lowest 3-byte BCD prefix (6 digits) of the range            (ae1f..21) */
    uint8_t bin_hi[3];      /* +0x03 highest 3-byte BCD prefix of the range                      (ae22..24) */
    uint8_t type;           /* +0x06 issuer class -> line_sub                              (ae25) */
    uint8_t flags;          /* +0x07 bit1 = expiry present, bit3 = needs card-present, ...       (ae26) */
    uint8_t exp_off;        /* +0x08 offset (from the field separator) of the expiry YYMM, 0=none (ae27) */
    uint8_t exp2_off;       /* +0x09 offset of a second date field, 0 = none                     (ae28) */
    uint8_t extra_off;      /* +0x0a offset of the extra/trailing digit field, 0 = none          (ae29) */
    uint8_t svc[0x14];      /* +0x0b..0x1e up to ten 2-byte service-code patterns, 0-terminated  (ae2a/ae2b) */
    uint8_t unk_1f;     /* +0x1f copied to card_slot_aux_byte (ae3e) */
    uint8_t call_class; /* +0x20 -> call_mode_sel_code, arg of call_class_table_lookup_942c (ae3f) */
    uint8_t flags2;     /* +0x21 bit4 tested with dial_pack_flags_9586&8 (ae40) */
    uint8_t unk_22[2];
} card_type_t;

#endif
