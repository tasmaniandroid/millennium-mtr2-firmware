/* NCCRING.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef NCCRING_H
#define NCCRING_H

#include "TYPES.H"

#pragma pack(push, 1)
union ring_cnt { uint16_t u; int16_t s; };      /* slot counters: u = counting/indexing, s = the signed compares (cdr_list_ring) */
union ring_pos { uint16_t w; uint8_t *p; };     /* slot position: word or the slot pointer */
struct ring {
    uint8_t  type;       /* +00 record-class tag (0x35 '5', 0x38, 0x25, 0x47 ...); 5 = "index table" ring */
    union ring_cnt capacity;   /* +01 number of slots; poll compares it with .stored */
    uint16_t stride;     /* +03 slot size in bytes = 3-byte slot header + payload */
    uint16_t base;       /* +05 first slot address (ring storage address, +phys_ring_base) */
    uint16_t end;        /* +07 one past the last slot */
    uint8_t  err;        /* +09 nonzero = ring inconsistent (scan found nothing where the counts said there is one) */
    union ring_cnt stored;     /* +0a slots holding a committed record (commit ++, retire --) */
    uint16_t unsent;     /* +0c committed records not yet emitted (commit ++, emit --) */
    uint16_t unacked;    /* +0e emitted records awaiting the NCC ack (emit ++, retire --) */
    uint16_t alloc_pos;  /* +10 next slot to try for allocation / where commit advances */
    uint16_t send_pos;   /* +12 next slot to emit */
    union ring_pos ack_pos;    /* +14 oldest emitted slot = next to retire */
    uint16_t hdr;        /* +16 pointer to the record-class header (byte0 = tag, byte2 = id) */
};

#endif
