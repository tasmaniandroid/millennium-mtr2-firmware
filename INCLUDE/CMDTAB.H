/* CMDTAB.H -- prototypes of the functions CMDTAB.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CMDTAB_H
#define CMDTAB_H

#include "TYPES.H"
#include "APDU.H"

void card_slot_report(uint8_t kind, void *data, uint8_t arg);
void cmd_bus_lock_dispatch_hdlr(uint8_t code, void *msg);
void cmd_clear_state_bit2(void);
void cmd_cursor_reset_and_update(void);
void cmd_cursor_state_update(void);
uint16_t cmd_entry_call_handler_4(uint32_t a, uint8_t b, void *c);
void cmd_entry_call_handler_8(void);
void cardslot_idle_event_check(void);
void cmd_entry_forward_56f7(void *a, uint16_t b);
void cmd_finish_by_sel(void *arg1, uint16_t sel);
void cmd_status_9fff_lrec_load(void *buf, uint16_t status);
void cmd_table_reset(void);
void cmd_table_scan_from_start(void);
void cmd_table_step_by_mode(uint8_t mode);
void cmd_walk_by_param(uint16_t param);
uint8_t line_cfg_b1_get(uint8_t idx);
uint8_t line_cfg_b2_get(uint8_t idx);
uint8_t line_cfg_b3_get(uint8_t idx);
void modreg_init_all(uint8_t mode);
void cmd_cursor_rescan_hdlr_0e(void);

#endif
