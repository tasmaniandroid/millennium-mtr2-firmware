/* BANK_21_.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef BANK_21__H
#define BANK_21__H

#include "TYPES.H"

/* NCC outgoing-record queue descriptor, field map as seen by the bank_21 queue helpers.
 * Same object as struct NccQueue in queue.c, except that +0x01 is NOT padding: it is a u16
 * (slot capacity, compared against the +0x0a occupancy count by ncc_queue_find_free_slot). */
struct ncc_queue_desc {
    uint8_t   id;            /* +0x00 */
    uint16_t  capacity;      /* +0x01  slot count; ring is full when occupied == capacity   (inferred) */
    uint16_t  stride;        /* +0x03  bytes per slot (incl. 3-byte slot header) */
    uint8_t  *base;          /* +0x05 */
    uint8_t  *end;           /* +0x07  exclusive */
    uint8_t   err;           /* +0x09  ring-inconsistent flag */
    uint16_t  occupied;      /* +0x0a  slots in use / awaiting ack */
    uint16_t  occupied_cpy;  /* +0x0c  second counter (queue.c calls it free_slots; bumped with +0x0a on commit) */
    uint16_t  inflight;      /* +0x0e */
    uint8_t  *cur10;         /* +0x10  free-slot hint (next slot to fill) */
    uint8_t  *wr;            /* +0x12 */
    uint8_t  *rd;            /* +0x14 */
    uint8_t  *rec_desc;      /* +0x16  record descriptor pointer */
};

#endif
