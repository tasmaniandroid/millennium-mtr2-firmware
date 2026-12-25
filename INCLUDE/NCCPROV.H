/* NCCPROV.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef NCCPROV_H
#define NCCPROV_H

#include "TYPES.H"

struct stats_record {                    /* 0x48 bytes @ 865c */
    uint8_t  sum8;                       /* +00 sum8 of +01..+47 */
    uint8_t  tag;                        /* +01 record tag (0x33) */
    uint8_t  raw_2[8];                   /* +02 */
    uint16_t stats_block_word_flag;      /* +0a (8666) */
    uint8_t  raw_c[0x48 - 12];           /* +0c */
};
union stats_record_block_u { struct stats_record f; uint8_t raw[0x48]; };   /* .f = typed members, .raw = byte view of the same cell */
union ram_86b2_u { uint32_t l; struct { uint16_t lo, hi; } w; };   /* hi == the old stand-alone cell ram_86b4 */
struct provision_table {                 /* 0x3c bytes @ 86a4 (b0 = sum8 of +01..+3b) */
    uint8_t  sum8;                       /* +00 */
    uint8_t  provision_table_data;       /* +01 record id 0x26; the 0x3b-byte data run starts here */
    uint8_t  stats_block_tail_bytes[6];  /* +02 (86a6) */
    uint8_t  periph_validator_status_flags; /* +08 (86ac) bit1 = validator present, bit2 = validator init done [inferred] */
    uint8_t  raw_9[4];                   /* +09 */
    uint8_t  provision_rate_base;        /* +0d (86b1) */
    union ram_86b2_u ram_86b2;           /* +0e (86b2); .w.hi = +10 (86b4) */
    uint8_t  raw_12[0x3a - 0x12];        /* +12 */
    uint16_t provision_rate_scaled_pct;  /* +3a (86de) */
};

#endif
