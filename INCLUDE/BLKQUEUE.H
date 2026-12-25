/* BLKQUEUE.H -- prototypes of the functions BLKQUEUE.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef BLKQUEUE_H
#define BLKQUEUE_H

#include "TYPES.H"
#include "BUFPOOL.H"

void blkq_push_tail(uint8_t *ctl, uint8_t *tbl, uint8_t none, uint8_t id);
uint8_t blkq_pop_head(uint8_t *ctl, uint8_t *tbl, uint8_t none);
uint32_t svc6_dequeue_head(uint8_t cls, uint16_t qid);
void svc6_drain_queue(uint8_t cls, uint16_t qid);
uint8_t svc6_enqueue_head(uint8_t cls, uint16_t qid, uint32_t h);
uint8_t svc6_enqueue_tail(uint8_t cls, uint16_t qid, uint32_t h);
uint16_t svc6_queue_create(uint8_t cls);

#endif
