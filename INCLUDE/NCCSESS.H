/* NCCSESS.H -- prototypes of the functions NCCSESS.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef NCCSESS_H
#define NCCSESS_H

#include "TYPES.H"
#include "CALL.H"
#include "NCC.H"

void dl_schedule_timer_arm(void);
void dl_timer_cancel_reset(void);
void ncc_session_reset(void);
uint16_t ncc_session_task(void);
void provision_table_write(struct ncc_rec_hdr *rec, uint16_t a, uint16_t b, uint16_t c, uint32_t d);
void ncc_diag_inc(uint16_t *counter);
uint8_t ncc_tx_record_build(void);
void read_b2a3_b2a4_pair_delay(uint8_t *p);
void sched_timer_snapshot_setup(uint16_t *p, uint16_t delta);
uint16_t seq_counter_next_nonzero(void);

#endif
