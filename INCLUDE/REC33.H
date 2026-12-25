/* REC33.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef REC33_H
#define REC33_H

#include "TYPES.H"

struct rec33 {                 /* 0x21 bytes: code@0, w[2]@1, b3..b6@3..6, then: */
    uint8_t hdr[7];            /* +0x00 class code, word, 4 bytes (read through the per-TU views) */
    uint8_t msg[0x14];         /* +0x07 20-char display line (display_msg_table, stride 0x21, index = call_mode_arg_942b) */
    uint8_t flags;             /* +0x1b coin class flags: bit0 coin route, bit1/bit2 variant masks (coin_class_tbl, stride 0x21) */
    uint8_t tail[5];           /* +0x1c flags2 (0x40 -> dial_class_flags_942c), +0x1d word ticks, +0x1f byte, +0x20 entry index */
};
/* ---- module-private view types of RAM cells (views_apply4): arms of the cell unions in globals_ram.h ---- */
struct rec33_v {              /* word view of a call-class record: +0x1c flags2, +0x1d word ticks, +0x20 entry index (bank_39) */
    uint8_t pad[0x1c]; uint8_t flags2; uint16_t ticks; uint8_t b1f; uint8_t entry;
};

#endif
