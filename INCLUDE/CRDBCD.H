/* CRDBCD.H -- prototypes of the functions CRDBCD.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRDBCD_H
#define CRDBCD_H

#include "TYPES.H"
#include "CARD.H"

uint8_t card_rec_build_match_type(const uint8_t *ctx);
void card_record_build_bcd_9x(const uint8_t *ctx, uint8_t *out);
uint8_t card_sec_bitmap_apply_cmp(const uint8_t *data13);
uint8_t card_sec_bitmap_build(const uint8_t *ctx);
uint8_t card_sec_bm_even_inv_out(uint8_t *out);
uint8_t card_sec_bm_odd_inv_out(uint8_t *out);
void card_sec_verify_cmp_large(const uint8_t *ctx, long units);
uint16_t card_security_next_set_idx(void);
int16_t card_value_decode_4b_table(const uint8_t *cells);
int32_t card_value_decode_times(const uint8_t *ctx);

#endif
