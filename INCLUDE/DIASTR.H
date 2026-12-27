/* DIASTR.H -- prototypes of the functions DIASTR.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef DIASTR_H
#define DIASTR_H

#include "TYPES.H"
#include "CALL.H"
#include "UI.H"

uint16_t crc16_calc_buf_bank51(const uint8_t *buf, uint16_t len);
void crc16_table_lookup_bank51(uint8_t *out, uint8_t idx);
void dialstr_clear_state(void);
uint8_t dialstr_end_any(void);
uint8_t dialstr_get_state(void);
uint16_t range_clip_distance(uint16_t a_lo, uint16_t b_lo, uint16_t len, uint16_t thr, uint16_t b_len);

#endif
