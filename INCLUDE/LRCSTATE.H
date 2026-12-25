/* LRCSTATE.H -- prototypes of the functions LRCSTATE.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef LRCSTATE_H
#define LRCSTATE_H

#include "TYPES.H"
#include "CALL.H"

void cardslot_ack_or_clear(void *entry);
uint16_t cardslot_copy_result_on_ok(void *buf, uint16_t result);
int cardslot_event_handler(uint16_t unused);
uint32_t cardslot_time_ref_get(void);
uint8_t cardslot_tstamp_validate(uint32_t ts, uint8_t k);
uint8_t lrc_latch_b_exceeds_limit(void);
void lrec_clear(void);
uint8_t lrec_cur_id_if_source_is_1(void);
uint8_t lrec_current_equals_prev(void);
uint8_t lrec_current_differs_prev(void);
uint8_t lrec_get(void);
void cardslot_enter_waitcard(void);
uint8_t latch_both_below_limits(void);
void lrec_load_current(void *src16);
void lrec_noop_stub(void);
void lrec_save_current_to_prev(void);
void cardslot_clear_tsvalid_call(void);
void lrec_mark_valid(void);
void lrec_state_reset(uint8_t unused);
uint8_t slot_find_first_active(uint8_t unused);

#endif
