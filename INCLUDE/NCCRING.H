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
/* ring_big_buf (2.12 9ab8..9c25; 2.11 9b48, there a 0x3c9-B container): the eighth 0x18-B ring descriptor
 * (cdr_list_ring + 7 * 0x18; ncc_session_task's descriptor walk ends at +0x18), the NCC alarm-slot table and the
 * tariff time-of-day tables. 2.12 gives the tariff time-window table that followed (2.11 +362) its own place
 * (tariff_time_window_tbl) and places other cells between. */
struct ring_big_buf_s {
    struct ring ring_desc_last;             /* +000 eighth ring descriptor */
    uint8_t  raw_018[0x98];                 /* +018 */
    uint8_t  ncc_alarm_slot_tbl[8][11];     /* +0b0 8 x 11-B alarm queue slots: flags, 2 B, 8 B date/time + event index at +10 */
    uint8_t  raw_108[4];                    /* +108 */
    uint8_t  tod_holiday_tbl[10][2];        /* +10c 10 holiday {month, day} pairs */
    uint8_t  tod_period_tbl[4][16];         /* +120 time-of-day period tables: [0] weekday, [1] day 6, [2] day 0, [3] holiday */
    uint8_t  raw_160[0x0e];                 /* +160 */
};

#endif
