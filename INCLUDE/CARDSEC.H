/* CARDSEC.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef CARDSEC_H
#define CARDSEC_H

#include "TYPES.H"

struct card_sec_bm_s {            /* 0xa bytes */
    uint8_t raw_0[8];  /* +00 */
    uint8_t card_sec_last_cell_bits;  /* +08  bits selected in the last (weight-1) cell by verify */
    uint8_t raw_9[1];  /* +09 */
};
union card_sec_bm_u { struct card_sec_bm_s f; uint8_t raw[0xa]; };   /* .f = typed members, .raw = byte view of the same cell */
struct card_sec_ref_s {            /* 0xd bytes */
    uint8_t raw_0[8];  /* +00 */
    uint8_t card_sec_ref_cells[0x5];  /* +08  ref cells 0..4 (= card_sec_ref + 8) */
};
union card_sec_ref_u { struct card_sec_ref_s f; uint8_t raw[0xd]; };   /* .f = typed members, .raw = byte view of the same cell */

#endif
