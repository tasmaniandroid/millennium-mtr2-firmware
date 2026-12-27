/* STABLOCK.H -- prototypes of the functions STABLOCK.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef STABLOCK_H
#define STABLOCK_H

#include "TYPES.H"
#include "CDR.H"

void stats_alarm_leds_update(void);
void stats_blk_accum_and_commit(void);
void stats_block_commit_to_backup(void);
void stats_block_flush_if_dirty(uint16_t *p);
void stats_counter_add_by_index(uint8_t i);
void stats_blk_scratch_clear(void);
void stats_blk86a4_set_adj_sum(uint8_t *p, uint8_t v);
void stats_record_clear_and_seal(void);
void stats_report_block_rebuild(uint8_t *extra);

#endif
