/* CFGSEL.H -- prototypes of the functions CFGSEL.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CFGSEL_H
#define CFGSEL_H

#include "TYPES.H"
#include "EEPROM.H"

uint8_t config_sel_aabd_validate(void);
uint8_t config_sel_count_validate(void);
void config_sel_cycle_next_b(void);
void config_sel_cycle_next_sel0(void);
uint8_t config_sel_index_lt4(uint8_t index);
void config_sel_init_b(void);
void config_sel_init_default(void);
void config_apply_default_sel(void);
void config_sel_load_default(void);
uint8_t config_sel_needs_advance(void);
uint8_t config_sel_pick_effective(uint8_t code, uint16_t sel);
uint8_t config_sel_pick_first_b(void);
void config_sel_refresh_state(void);
void config_sel_table_rebuild(void);

#endif
