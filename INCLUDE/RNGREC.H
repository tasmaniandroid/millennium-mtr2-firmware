/* RNGREC.H -- prototypes of the functions RNGREC.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef RNGREC_H
#define RNGREC_H

#include "TYPES.H"
#include "BUFPOOL.H"
#include "NVSTORE.H"

void index_image_rebuild_seal(void);
void ring_entry_rec_tail_write(uint8_t *p, uint8_t idx, uint8_t wr);
void ring_entry_guard_write(uint8_t *p, uint8_t wr);
void ring_entry_rec_tbl_write(uint8_t *p, uint8_t idx, uint8_t wr);
uint16_t ring_poll_pending_flush(struct ring *r);
void ring_post_pend_c38_idx_img(uint8_t x);
void dla_warm_jump(uint16_t a);   /* hand asm, ASM/RNGREC.ASI */
void ring_post_pending_class25(uint8_t x);
void ring_rec_commit_and_notify(uint16_t entry, const uint8_t *rec, uint8_t flag);
uint8_t ring_record_validate_read(struct ring *r);
uint8_t ring_rec_write_with_header(struct ring *r);
void ring_reset_desc_state(struct ring *r);
uint8_t ring_audit_slot_range(struct ring *r, uint8_t type, int16_t start, int16_t count);
void ring_rec_addr_calc_copy(struct ring *r);
uint8_t ring_header_init(uint8_t mode);

#endif
