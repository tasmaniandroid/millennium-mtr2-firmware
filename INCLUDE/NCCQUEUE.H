/* NCCQUEUE.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef NCCQUEUE_H
#define NCCQUEUE_H

#include "TYPES.H"

struct NccQueue {
    uint8_t  id;            /* +0x00 */
    uint8_t  _r1[2];
    uint16_t stride;        /* +0x03 */
    uint8_t *base;          /* +0x05 */
    uint8_t *end;           /* +0x07 */
    uint8_t  err;           /* +0x09 */
    uint16_t unacked;       /* +0x0a */
    uint16_t free_slots;    /* +0x0c */
    uint16_t inflight;      /* +0x0e */
    uint8_t *cur10;         /* +0x10 */
    uint8_t *wr;            /* +0x12 */
    uint8_t *rd;            /* +0x14 */
    void    *rec_desc;      /* +0x16 */
};

#endif
