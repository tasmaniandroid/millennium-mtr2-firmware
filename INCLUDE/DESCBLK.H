/* DESCBLK.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef DESCBLK_H
#define DESCBLK_H

#include "TYPES.H"

typedef struct { uint8_t b[0x14]; } o3f_s20;
typedef struct { uint8_t b[2]; } o3f_s2;
typedef o3f_s2 rec2_blk_t;   /* 2-byte struct so a copy compiles to ldir bc=2 */
typedef struct { uint8_t b[4]; } o3f_s4;
typedef o3f_s4 rec4_blk_t;   /* 4-byte struct so a copy compiles to ldir bc=4 */
struct desc_pool_table_s {            /* 0x192 bytes */
    uint8_t raw_0[2];  /* +00 */
    uint8_t desc_cache[0x2c];  /* +02  struct desc_cache_entry[2] (stride 0x16) at c972/c988; typed view: DESC_CACHE in descpool_full_env.h */
    uint8_t desc_free_ids[0x64];  /* +2e  shared next-link table for desc-id queues */
    union desc_acct_u { uint16_t blk_free_low; struct { uint8_t raw_0; uint16_t blk_free_bytes; } v1; struct { uint8_t raw_0[2]; uint16_t desc_node_acc; } v2; } blk_acct;  /* +92 */
    uint8_t desc_node_ctl[2];  /* +96  free-block ring head/tail (init 0xfa) */
    uint8_t desc_node_next[0xfa];  /* +98  next-pointer per block / ring link */
};

#endif
