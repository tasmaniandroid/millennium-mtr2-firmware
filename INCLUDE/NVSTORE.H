/* NVSTORE.H -- battery-RAM record rings and NV store */
#ifndef NVSTORE_H
#define NVSTORE_H

#include "TYPES.H"
#include "NCCRING.H"

/* slot marker byte (slot+0), observed values */
#define SLOT_FREE       0x00   /* free / retired */
#define SLOT_COMMITTED  0x80   /* written by ring_commit_slot, waiting to be sent */
#define SLOT_SENT       0x81   /* emitted into the tx frame, waiting for the ack */
#define RING_T_INDEX    0x05   /* the special ring type whose emit path is ring_index_table_update */
extern uint32_t phys_ring_base;        /* 01b5  added to a ring slot address */

/* ---- cross-bank callees ---- */

/* ---- functions defined in bank_72.c ---- */

/* ---- names as the C modules call them ---- */
#ifdef BANK72_SRC_ALIASES
/* cdr.c: cdr_list_alloc(count): the real routine takes the ring descriptor (the `count` in the
 * src extern is a mis-recovered argument); returns the slot address or 0 when the ring is full. */
#define cdr_list_alloc(count) ((void *)(uintptr_t)ring_poll_pending_flush(&cdr_list_ring.f))
#define cdr_post_record(entry, rec, flag)  ring_rec_commit_and_notify((uint16_t)(uintptr_t)(entry), (rec), (flag))
/* 2-arg callers leave the third stack word undefined in the original; assumed 0 here */
#define record_copy_to_slot(entry, rec)    ring_rec_commit_and_notify((uint16_t)(uintptr_t)(entry), (rec), 0)
#define ncc_ring_emit(ring)                ring_rec_write_with_header((struct ring *)(ring))
#define ncc_ring_retire(ring)              ring_record_validate_read((struct ring *)(ring))
#define bcd_cmp_3a48(p, n, k)              bcd_luhn_check_digit((p), (n), (k))
#endif
extern uint32_t far_phys_base;     /* 01ad..01b0: physical base of the far (NVRAM / table) side of a far copy */
extern uint16_t nv_store_size;        /* 323a: upper bound for NV addresses (same global as dma.c) */

/* ---- functions: one prototype each, as defined ---- */
int16_t dma_post_check(uint8_t *hdr, uint16_t addr, uint8_t type, uint16_t exp_len);
uint16_t nv_cmd_dispatch(const uint8_t *msg, uint8_t *reply);
uint16_t nv_record_append(uint8_t a, int16_t n, const uint8_t *data, uint16_t *out5, uint16_t *out3);
uint16_t nv_record_read(uint8_t a, uint16_t addr, uint16_t n, uint8_t *out7, uint8_t *out5, uint8_t *out3);
uint16_t nv_record_write(uint8_t a, uint16_t addr, int16_t n, const uint8_t *data);
void nv_store_init_far(void);
void nv_store_init_recover(void);

#endif
