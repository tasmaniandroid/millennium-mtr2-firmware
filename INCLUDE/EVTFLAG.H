/* EVTFLAG.H -- prototypes of the functions EVTFLAG.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef EVTFLAG_H
#define EVTFLAG_H

#include "TYPES.H"
#include "KERNEL.H"

void event_flag_clear(uint16_t code, uint8_t flag);
uint8_t event_flag_set_counted(uint16_t code, uint8_t flag);
void event_flag_update(uint16_t code, uint8_t set, uint8_t extra);
void ncc_status_flags_merge(const uint8_t *rec);
uint8_t provision_flags_sync(uint8_t mode);
void rtc_time_sync_apply(uint16_t key, uint32_t *base);
void startup_alarm_tmr_rearm(void);

#endif
