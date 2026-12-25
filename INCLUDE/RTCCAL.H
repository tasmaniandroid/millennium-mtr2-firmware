/* RTCCAL.H -- prototypes of the functions RTCCAL.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef RTCCAL_H
#define RTCCAL_H

#include "TYPES.H"
#include "KERNEL.H"

uint8_t date_leap_year_offset(uint8_t year);
void duration3_to_seconds(const uint8_t *d3, uint32_t *out);
uint8_t rtc_datetime_to_epoch(const uint8_t *dt, uint32_t *out);
void rtc_epoch_to_field_4(const uint32_t *secs, uint8_t *d3);
void rtc_field_to_epoch_0(const uint8_t *f, uint32_t *out);
void rtc_field_to_epoch_1(const uint8_t *f, uint32_t *out);
void rtc_field_to_epoch_2(const uint8_t *f, uint32_t *out);
void rtc_field_to_epoch_3(const uint8_t *f, uint32_t *out);
void rtc_field_to_epoch_5(const uint8_t *f, uint32_t *out);
void rtc_round_down_to_unit_u32(uint32_t *out, uint32_t *in);
uint32_t rtc_year_leap_bits(uint8_t year);
void seconds_to_duration3(const uint32_t *secs, uint8_t *d3);

#endif
