/* DSCPOOL.H -- prototypes of the functions DSCPOOL.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef DSCPOOL_H
#define DSCPOOL_H

#include "TYPES.H"
#include "BUFPOOL.H"
#include "CDR.H"

void desc_free_slot(uint8_t id, uint8_t cascade);
uint8_t desc_index_valid_check(uint8_t cls, uint32_t h, uint8_t *dst, uint8_t len);
uint8_t desc_lookup_valid_restamp(uint8_t cls, struct desc_handle *h);
uint32_t desc_pool_acquire(uint8_t cls);
void desc_pool_free_by_owner(uint8_t owner, uint8_t do_free);
uint8_t desc_pool_gate(uint8_t kind, uint8_t cls);
void desc_pool_init_all(void);
uint8_t *desc_pool_lookup_valid32(uint8_t kind, uint8_t cls, uint32_t h, uint8_t *tmp, uint8_t flags);
void desc_pool_release(uint8_t cls, uint32_t *p);
uint16_t desc_slot_get_field_0a(uint8_t cls, uint32_t h);
uint8_t desc_lookup_set_deadline(uint8_t cls, uint32_t h, uint8_t mode, int16_t delta);
uint8_t desc_set_payload(uint8_t cls, uint32_t h, const uint8_t *src, uint8_t len);
uint16_t desc_slot_get_field_0c(uint8_t cls, uint32_t h);
void desc_slot_mark_used(uint8_t idx);
void desc_slot_table_clear(void);
void desc_tag_counter_incr(void);
struct desc *find_slot_by_id(uint8_t id, uint8_t *out_idx);

#endif
