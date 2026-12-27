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
void ncc_diag_inc(uint16_t *counter);
void ncc_session_reset(void);
void ncc_table5e_code_download(void);
void provision_table_write(struct ncc_rec_hdr *rec, uint16_t a, uint16_t b, uint16_t c, uint32_t d);
uint8_t ncc_tx_record_build(void);
uint8_t ncc_link_event(uint16_t ev, uint8_t code, uint8_t sub);
void read_b2a3_b2a4_pair_delay(uint8_t *p);
void sched_timer_snapshot_setup(uint16_t *p, uint16_t delta);
uint16_t seq_counter_next_nonzero(void);

#endif
