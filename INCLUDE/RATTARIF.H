/* RATTARIF.H -- prototypes of the functions RATTARIF.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef RATTARIF_H
#define RATTARIF_H

#include "TYPES.H"
#include "CALL.H"

uint8_t rate_elt_cur_is_free(void);
void rate_elt_install_type0c(void);
void tariff_amount_to_time_accum(uint32_t amt);
uint8_t tariff_load_by_mode(uint8_t mode, uint16_t arg);
void tariff_period_len_query(uint8_t a, uint8_t b, uint16_t c);
void tariff_period_charge_query(uint8_t a, uint16_t b);
uint8_t tariff_table_fsm_step(uint8_t arg);
uint8_t tariff_table_sum_zero_check(void);

#endif
