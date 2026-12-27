/* CRFMENU.H -- prototypes of the functions CRFMENU.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRFMENU_H
#define CRFMENU_H

#include "TYPES.H"
#include "CRAFT.H"

void call_state_post(uint16_t msg);
uint8_t config_table_find_by_id(uint16_t id, uint8_t flag);
void dispatch_9032_if_c033_bit4(uint8_t a, uint8_t b);
void key_event_disp_by_code(uint8_t code);
void line_event_menu_notify(uint8_t flag);
void maint_state_regs_setup(uint8_t flag);
void menu_access_code_reset(void);
uint16_t menu_cur_item_id_get(void);
unsigned int menu_cur_node_get(void);
uint8_t menu_digit_key_offer(uint8_t code);
void menu_disarm(void);
uint8_t ncc_maint_queue_scan(uint16_t id);
void task11_clear_lo4_flags(uint8_t mask);
void task11_post_state_arm_tmo(int msg);
void task11_reinit_status(uint8_t arg);

#endif
