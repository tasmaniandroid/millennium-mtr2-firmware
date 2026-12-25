/* HWBOOT.H -- prototypes of the functions HWBOOT.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef HWBOOT_H
#define HWBOOT_H

#include "TYPES.H"
#include "HW.H"

void boot_nvram_restore_q_init(uint8_t warm);
void boot_warm_init(void);
void event_flag_tables_update(uint8_t idx, uint8_t mask, uint8_t set);
unsigned char get_install_mode(void);
uint8_t hw_input_sense(uint8_t sel);
void nibble_array_put_next(uint8_t *buf, uint8_t *idx, uint8_t nib);
void nvram_time_window_adjust(uint8_t mode);
uint8_t sram_integrity_check_flags(void);
uint16_t sram_integrity_chk_repair(uint8_t quiet);
void stat_flags_update_by_op(uint8_t op, uint16_t val);
uint8_t *tbl_entry_find_by_key(uint8_t k);

#endif
