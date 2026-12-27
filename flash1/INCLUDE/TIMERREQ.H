/* timer_req.h -- request-flag bits of the timer arm call (timer_slot_start / timer_arm, param `fl`, 16-bit).
 * Same values as kernel/timers.c (TIMER_TABLE comment there); shared so call sites need no raw masks.
 * The entry state byte keeps fl's low 6 bits (| TE_IN_USE), so TREQ_RTC_RELATIVE / TREQ_COPY_AUX also
 * name the matching state-byte bits. */
#ifndef TIMER_REQ_H
#define TIMER_REQ_H
#define TREQ_CLASS_MASK    0x0007   /* LOW:  bits 2:0 -> entry class selector */
#define TREQ_RTC_RELATIVE  0x0008   /* LOW:  expiry offset by the wall-clock epoch */
#define TREQ_COPY_AUX      0x0020   /* LOW:  copy *t11p into the entry aux word */
#define TREQ_ABSOLUTE      0x0100   /* HIGH: `arg` IS the 32-bit value, not a pointer to it */
#define TREQ_STORE_EXTRA   0x0400   /* HIGH: store w5 (16-bit) in the entry */
#define TREQ_ALLOC_ONLY    0x1000   /* HIGH: never re-arm an existing match; always take a free slot */
#define TREQ_ANY_CLASS     0xC000   /* HIGH: (bits 15:14 both set) match any class */
/* timer table entry: 15 bytes at TIMER_TABLE_BASE (0xb979..0xba5a, 15 entries); the one definition for every TU. */
#include <STDINT.H>
struct timer_entry {                /* 15 bytes; RE interpretation */
    uint8_t  state;                 /* +00 */
    uint8_t  sum8;                  /* +01 checksum of +02..+0E */
    uint8_t  id;                    /* +02 */
    uint16_t key;                   /* +03 (unaligned) */
    uint16_t extra16;               /* +05 (unaligned) */
    uint32_t expiry;                /* +07 (unaligned) */
    uint32_t aux32;                 /* +0B (unaligned) */
};
#endif
