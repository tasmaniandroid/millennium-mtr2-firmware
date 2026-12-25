/* PCHANQ.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef PCHANQ_H
#define PCHANQ_H

#include "TYPES.H"

/* INBOUND queue, 6 bytes (ROM template bank:500c, RAM A: cb35 + cb2f, B: cb7e + cb78).
 * `id` comes from bank_42:667b (svc6 queue create). `evmask` is the event bit the channel task is
 * woken with when the first item arrives (A: 8 and 0x10, B: 2 and 4). */
typedef struct pchan_inq {
    uint16_t id;          /* +0  svc6 queue id                                                      */
    uint8_t  count;       /* +2  items queued                                                       */
    uint8_t  signalled;   /* +3  task already signalled for this backlog                            */
    uint16_t evmask;      /* +4  event bit for task_signal                                          */
} pchan_inq_t;

/* OUTBOUND queue, 5 bytes (ROM template bank:503e, RAM A: cb2a + cb25, B: cb73 + cb6e).
 * `deliver` is the downstream consumer (a banked bank_42 routine, via thunks at bank:5012/5028). */
typedef struct pchan_outq {
    uint16_t id;          /* +0  svc6 queue id                                                      */
    uint8_t  count;       /* +2  backlog (items that could not be delivered immediately)           */
    uint16_t deliver;     /* +3  callback: uint8_t (*)(bufh_t *inout); nonzero = delivered          */
} pchan_outq_t;

#endif
