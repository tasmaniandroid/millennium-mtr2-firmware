/* CALPHNRM.H -- prototypes of the functions CALPHNRM.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALPHNRM_H
#define CALPHNRM_H

#include "TYPES.H"
#include "CALL.H"

void call_charge_load_record(void);
void call_phase_update_by_event(uint8_t *p, uint8_t *q, uint8_t fl);
void call_slot_busy_check(void);
void call_sub_state_demote_34_35(void);
void call_sub_state_norm_group(void);
uint8_t call_tariff_prime_remaining(uint8_t flag);
void call_timers_sub_rec_seconds(void);
uint8_t call_wait_event_retry_3x(void);
void cdr_active_rec_ts_capture(void);
void snapshot_save_or_restore(void);

#endif
