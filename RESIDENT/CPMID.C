/* CPMID.C -- CONST pool: const-only object (segment CONST); its tables' far-entry words
 * are function names (each resolves to the function's far-call stub) */
/* const_tables.c -- the resident CONST pool of FW 2.12 NLA1X05 (FLASH0 0x19E1-0x30F2, 5906 B) as typed const definitions.
 *
 * Every object of the pool, in address order: laid down one after another from 0x19E1 they reproduce the pool byte for
 * byte (tools/constpool_gate_212.sh compiles each section with SC180 and links the objects at 0x19E1). The CONST pool is the
 * resident CONST segment of the whole-image link; the split follows the 2.11 model:
 *   CPHEAD  19e1-2bc5   const-only object (NCC audit rows, firmware ident, defaults, NCC record tables, task descriptors)
 *   CPMID   2bc6-2eac   const-only object (key/coin chars, card tables, config selection, menu timers, craft menu)
 *   tails   2ead-30f2   tables defined at the end of their owner modules (one section per owner; @section TAIL <window>)
 * labels/constpool-212.tsv lists every object with its address, size, type, owner and 2.11 address.
 * Words that are far entries (veneers) or pool addresses are written as symbols: a function name resolves to the far-call
 * veneer of that function (every referencing module is outside the function's window), far_bBB_TTTT spells the veneer of
 * BB:TTTT where the owner module itself is in that window, and pool-internal pointers are &object[index]. RAM references
 * inside the NCC record descriptors stay numeric (RAM block addresses, as the 2.12 ROM holds them).
 * Objects with no reader in the code keep an address name (pool_*, *_<addr>). Sections are marked `@section`; each section
 * compiles on its own after the shared part above the first marker. */
#include "TYPES.H"
#include "POOLTIDS.H"
#include "POOLPRMT.H"
#include "CONST_TA.H"
#include "CARDSLOT.H"   /* struct card_slot: parameter type of the card slot callbacks the tables point at */
#include "APDU_FRA.H" /* apdu_frame_t: parameter type of the APDU session procedures the tables point at */
/* first declarations in the reverse of the ROM's far-call stub order (declaration-order step) */
extern uint8_t craft_op_check_cardreader(uint8_t op, uint8_t fl, uint8_t *out);
extern uint8_t craft_op_check_coin_unit(uint8_t a, uint8_t b, uint8_t *out);
extern uint8_t cdr_list_pending_poll(void);
#pragma SEG(DATA,CONST)

/* far entries and objects the tables point at (only their addresses are taken; each function carries its definition's
 * prototype, as the link checks extern against public types with their complete parameter types; the two
 * hand-assembly entries have none) */
extern const struct prompt_tbl prompt_en_tbl;   /* the window prompt table (its far-entry veneer is the pointer) */
extern const struct prompt_tbl prompt_fr_tbl;   /* the window prompt table (its far-entry veneer is the pointer) */
extern uint16_t idle_task_entry();
extern void uptime_tick_service();
extern int16_t ram_table_audit_step(void);
extern uint16_t startup_state_handler(void);
extern uint16_t ncc_l2_task_step_main(void);
extern uint16_t ncc_session_task(void);
extern uint16_t line_call_step(uint8_t unused);
extern int dla_handoff_check(uint16_t unused);
extern uint16_t call_state_machine(uint16_t key);
extern uint16_t call_input_event_loop(void);
extern int periph_main_task_handler(uint16_t cmd);
extern uint16_t dtmf_sess_poll(uint8_t unused);
extern uint16_t line_relay_seq_9129_release(uint16_t unused);
extern uint16_t line_relay_seq_912a_engage(uint16_t unused);
extern uint16_t line_relay_seq_9128_release(uint16_t unused);
extern uint16_t ui_call_screen_main_handler(uint16_t p);
extern int menu_task_handler(void);
extern int craft_co_answer_test_task(uint16_t arg);
extern int ui_task_handler(int unused);
extern int periph_ui_event_handler_task14(uint16_t unused);
extern int terminal_status_commit(void);
extern uint16_t swipe_state_idle(uint16_t unused);
extern uint16_t dtmf_event_handler(uint8_t unused);
extern uint16_t call_tone_step_event_handler(uint16_t ev);
extern int ui_input_event_handler_large(int unused);
extern int ui_call_screen_event_hdlr(int unused);
extern int periph_poll_main_handler(int unused);
extern uint16_t call_ui_events_disp_substate(void);
extern int ui_call_screen_input_hdlr(int unused);
extern int rate_msg_display_handler_large(uint8_t unused_arg);
extern int call_state_input_flags_dispatch(int unused);
extern uint16_t card_msg_task(void);
extern int peripheral_cmd_result_handler(int unused);
extern uint16_t card_slot1_event_handler(uint16_t unused);
extern uint16_t card_op_return_zero(uint16_t arg);
extern uint16_t card_slot2_event_handler(uint16_t unused);
extern uint16_t call_state_event_handler_large(uint16_t arg);
extern uint16_t card_async_sess_event_hdlr(uint16_t unused);
extern uint16_t dialstr_state_machine(void);
extern uint16_t cdr_summary_event_handler(uint16_t unused);
extern int cardslot_event_handler(uint16_t unused);
extern uint16_t pchan_mgr_stub_ret0(uint16_t param_1);
extern uint16_t desc_pool_expire_sweep(void);
extern uint16_t pchan_a_task_main(void);
extern int uart1_event_handler(int unused);
extern uint16_t pchan_b_task_main(void);
extern uint8_t cdr_list_pending_poll(void);
extern uint8_t menu_node_opcode_number(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t craft_op_run_shared(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t menu_node_access_code(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t menu_node_pin_entry(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t menu_node_keywait(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t menu_node_home(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t craft_op_check_cardreader(uint8_t op, uint8_t fl, uint8_t *out);
extern uint8_t craft_op_check_coin_unit(uint8_t a, uint8_t b, uint8_t *out);
extern uint8_t craft_op_check_co_line(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t craft_op_check_display(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t craft_op_check_dialpad(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t craft_op_make_answer_call(uint8_t op, uint8_t key, uint8_t *out);
extern void craft_tel_number_show(uint8_t a, uint8_t b, uint8_t *c);
extern void craft_ncc_number_show(uint8_t a, uint8_t b, uint8_t *c);
extern uint8_t craft_op_728_check_smartcard(uint8_t op, uint8_t arg, uint8_t *out);
extern uint8_t craft_op_out_of_service(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t craft_op_vfd_brightness(uint8_t op, uint8_t key);
extern uint8_t craft_op_check_memory(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t craft_op_fix_ncc_number(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t craft_op_fix_string(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t craft_op_fix_amp(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t craft_op_output_debug(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t craft_op_fix_tel_number(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t craft_op_answer_detection(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t craft_op_fw_version(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t craft_op_show_alarms(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t craft_op_cash_box_amount(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t craft_tel_number_write(uint8_t a, uint8_t b, uint16_t p);
extern uint8_t craft_serial_number_write(uint8_t a, uint8_t b, uint8_t *c);
extern uint8_t craft_ncc_number_write(uint8_t a, uint8_t b, uint8_t *c);
extern uint8_t craft_install_complete(uint8_t op, uint8_t key, uint8_t *out);
extern uint8_t menu_group_done_hook(uint8_t op, uint8_t key);
extern uint8_t menu_gate_install(void);
extern uint8_t menu_leave_hook_install_maint(void);
extern uint8_t menu_gate_maint_list(void);
extern uint8_t dialstr_check_and_flag(uint16_t fl, const uint8_t *str);
extern uint8_t dialstr_input_event_decode(uint16_t fl, const uint8_t *str);
extern uint8_t dialstr_input_event_encode(uint16_t fl, const uint8_t *str);
extern uint8_t dialstr_stack_top_check(uint16_t flags, uint16_t arg);
extern uint8_t far_card_call_op_cb_27c_c(struct card_slot *s, uint16_t other);
extern uint8_t far_card_call_op_cb_27c_b(struct card_slot *s, uint16_t other);
extern uint8_t far_card_call_op_cb_27c_b_b6f(struct card_slot *s, uint16_t other);
extern uint8_t card_call_op_cb_27c_a(struct card_slot *s, uint16_t other);
extern uint8_t card_slot_activate_a0_13_a(struct card_slot *s, uint16_t mask);
extern uint8_t card_slot_activate_a0_13_b(struct card_slot *s, uint16_t mask);
extern uint16_t far_apdu_session_proc_b(apdu_frame_t *msg, uint8_t *out);
extern uint16_t far_apdu_session_proc_a(apdu_frame_t *msg, uint8_t *out);
extern uint16_t far_apdu_session_clear_ctx(uint16_t a, uint16_t b);
extern uint16_t far_apdu_ok_reply_if_sess4(uint16_t arg);
extern uint16_t craft_task11_flag_arg;   /* 8f81: RAM timer cell of menu group 1000 */

/* ==================================================================================================================
 * @section CPMID  2bc6-2eac  const-only object
 * ================================================================================================================== */
/* 2bc6-2bd6 (17 B) key / glyph chars "D1234567890*#ABC-" (03 put_nibble_glyph / vfd_put_table_char, 54 str_translate_strtoul; 17 chars, no NUL); 2.11 2f1d */
const uint8_t vfd_glyph_tab[17] = { 'D', '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '*', '#', 'A', 'B', 'C', '-' };   /* "D1234567890*#ABC-", no NUL */

/* 2bd7-2be6 (16 B) coin-unit code chars "123456789abcdefg" (1e coin_enable_table_send_next, 54 craft_op_check_coin_unit; no NUL); 2.11 2f2e */
const uint8_t coin_code_chars[16] = { '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f', 'g' };   /* "123456789abcdefg", no NUL */

/* 2be7-2bf6 (16 B) tariff_mode (low nibble) -> call_mode_value_tbl index (2d call_timing_begin, 66 call_mode_9465_select); 2.11 2f3e */
const uint8_t tariff_call_mode_idx[16] = {
    0x00, 0x01, 0x01, 0x00, 0x00, 0x02, 0x03, 0x04, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00    /* 2be7 ................ */
};

/* 2bf7-2bfe (8 B) single-bit masks 1<<0 .. 1<<7 (6f card_read_bit_to_buf / card_write_bits_run); 2.11 2f4e */
const uint8_t card_bit_mask_tbl[8] = {
    0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80    /* 2bf7 ..... @. */
};

/* 2bff-2c08 (10 B) units per card pair/bit {512,128,32,8,1} (72 card_value_decode_4b_table, card_sec_verify_cmp_large; [4] read as a word at 2c07); 2.11 2f56 */
const uint16_t card_unit_weight[5] = {
    0x0200, 0x0080, 0x0020, 0x0008, 0x0001
};

/* 2c09-2c0c (4 B) card value multiplier by 2-bit code {1,5,10,25} (33 card_type_match_nibble_table); 2.11 2f60 */
const uint8_t card_mult_lut[4] = {
    0x01, 0x05, 0x0a, 0x19    /* 2c09 .... */
};

/* 2c0d-2c11 (5 B) bitmap of the event indices 0..39 reported on clear (03 event_code_in_clear_map; new in 2.12) */
const uint8_t event_clear_report_map[5] = {
    0x3f, 0x76, 0xe0, 0xf7, 0x07    /* 2c0d ?v... */
};

/* 2c12-2c14 (3 B) selection slot -> code {1,2,3} (0f config_sel_*; 2.11 had 2 slots); 2.11 2f64 */
const uint8_t config_sel_slot_tbl[3] = {
    0x01, 0x02, 0x03    /* 2c12 ... */
};

/* 2c15-2c18 (4 B) index -> code {1,2,3,4} (0f config_sel_table_lookup / _tbl_self_consist); 2.11 2f66 */
const uint8_t config_sel_code_tbl[4] = {
    0x01, 0x02, 0x03, 0x04    /* 2c15 .... */
};

/* 2c19-2c19 (1 B) number of selection slots (0f config_sel_index_lt_limit / config_sel_count_validate); 2.11 2f6a */
const uint8_t config_sel_slot_count = 0x03;

/* 2c1a-2c29 (16 B) inverse of config_sel_code_tbl (0f); 2.11 2f6b */
const uint8_t config_sel_code_inv[16] = {
    0x00, 0x00, 0x01, 0x02, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00    /* 2c1a ................ */
};

/* 2c2a-2c39 (16 B) inverse of config_sel_slot_tbl (0f, 18); 2.11 2f7b */
const uint8_t config_sel_slot_inv[16] = {
    0x00, 0x00, 0x01, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00    /* 2c2a ................ */
};

/* 2c3a-2c3b (2 B) TASK_MENU group-2 timer value 1800 (09/0c/0f/54 timer_arm / timer_slot_start; menu groups 1/3/4 point here); 2.11 2f8b */
const uint16_t menu_tmo_default = 0x0708;   /* 1800 */

/* 2c3c-2c3d (2 B) TASK_MENU timer value 60 (09 menu_node_opcode_number; menu group 2 points here); 2.11 2f8d */
const uint16_t menu_tmo_short = 0x003c;   /* 60 */

/* 2c3e-2c3f (2 B) TASK_MENU timer value 1800 with no craft session (0c craft_op_make_answer_call); 2.11 2f8f */
const uint16_t menu_session_tmo = 0x0708;   /* 1800 */

/* 2c40-2c41 (2 B) TASK_MENU timer value 180 (09 menu_node_keywait); 2.11 2f91 */
const uint16_t menu_tmo_mid = 0x00b4;   /* 180 */

/* 2c42-2c4e (13 B) craft_op_msg_index -> prompt message number (0c craft_op_run_shared); 2.11 2f93 */
const uint8_t craft_op_msg_tbl[13] = {
    0x00, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x31, 0x31, 0x36, 0x36, 0x36, 0x36    /* 2c42 .!"#$%&116666 */
};

/* 2c4f-2c8f (65 B) 5 x 13-byte craft operation sub-records {11 bytes, poll handler} used by the craft_op_run_shared menu records (+9 pointer); rows 0..2 poll cdr_list_pending_poll; 2.11 2fa0 */
const struct craft_sub_rec craft_op_sub_recs[5] = {
    { { 0x19, 0x42, 0x01, 0x29, 0x01, 0x28, 0x01, 0x00, 0x00, 0x43, 0x01 }, (far_fn)cdr_list_pending_poll },   /* 2c4f */
    { { 0x05, 0x42, 0x01, 0x29, 0x01, 0x28, 0x01, 0x00, 0x00, 0x43, 0x01 }, (far_fn)cdr_list_pending_poll },   /* 2c5c */
    { { 0x19, 0x42, 0x01, 0x29, 0x01, 0x28, 0x01, 0x00, 0x00, 0x43, 0x01 }, (far_fn)cdr_list_pending_poll },   /* 2c69 */
    { { 0x18, 0x00, 0x00, 0x00, 0x00, 0x14, 0x01, 0x16, 0x01, 0x17, 0x01 }, 0 },   /* 2c76 */
    { { 0x2a, 0x00, 0x00, 0x00, 0x00, 0x14, 0x01, 0x16, 0x01, 0x17, 0x01 }, 0 }    /* 2c83 */
};

/* 2c90-2c92 (3 B) three bytes of Z180 code in the CONST pool, `ld a,1 / ret`: the always-true callback of menu groups 0/2/3; 2.11 2fe1 */
const uint8_t menu_cb_ret_true[3] = { 0x3e, 0x01, 0xc9 };   /* ld a,1 ; ret */

/* 2c93-2c9d (11 B) 1 x 11-byte craft menu records {node code, flag, msg, msg2, handler, sub-record} of menu group 1002 (0x3ea); 2.11 2fe4 */
const struct menu_rec menu_recs_grp1002[1] = {
    { 0x03f2, 0x00, 0x0000, 0x0000, (far_fn)menu_node_opcode_number, 0 }    /* 2c93 */
};

/* 2c9e-2ca8 (11 B) 1 x 11-byte craft menu records {node code, flag, msg, msg2, handler, sub-record} of menu group 1004 (0x3ec) */
const struct menu_rec menu_recs_grp1004[1] = {
    { 0x03ff, 0x00, 0x0127, 0x0127, (far_fn)craft_op_run_shared, &craft_op_sub_recs[2] }    /* 2c9e */
};

/* 2ca9-2cdf (55 B) 5 x 11-byte craft menu records {node code, flag, msg, msg2, handler, sub-record} of menu group 1000 (0x3e8) */
const struct menu_rec menu_recs_grp1000[5] = {
    { 0x03ed, 0x04, 0x0000, 0x0000, (far_fn)menu_node_access_code, 0 },   /* 2ca9 */
    { 0x03ee, 0x00, 0x0000, 0x0000, (far_fn)menu_node_pin_entry, 0 },   /* 2cb4 */
    { 0x03ef, 0x00, 0x0000, 0x0000, (far_fn)menu_node_keywait, 0 },   /* 2cbf */
    { 0x03f0, 0x00, 0x0000, 0x0000, (far_fn)craft_op_run_shared, &craft_op_sub_recs[1] },   /* 2cca */
    { 0x03f1, 0x00, 0x0000, 0x0000, (far_fn)menu_node_home, 0 }    /* 2cd5 */
};

/* 2ce0-2de7 (264 B) 24 x 11-byte craft menu records {node code, flag, msg, msg2, handler, sub-record} of menu group 1003 (0x3eb) */
const struct menu_rec menu_recs_grp1003[24] = {
    { 0x02dc, 0x00, 0x0127, 0x0000, (far_fn)craft_op_run_shared, &craft_op_sub_recs[0] },   /* 2ce0 */
    { 0x00e3, 0x00, 0x011d, 0x0000, (far_fn)craft_op_check_cardreader, 0 },   /* 2ceb */
    { 0x0108, 0x00, 0x0136, 0x0000, (far_fn)craft_op_check_coin_unit, 0 },   /* 2cf6 */
    { 0x0222, 0x00, 0x011e, 0x0000, (far_fn)craft_op_check_co_line, 0 },   /* 2d01 */
    { 0x015b, 0x00, 0x011f, 0x0000, (far_fn)craft_op_check_display, 0 },   /* 2d0c */
    { 0x021b, 0x00, 0x0120, 0x0118, (far_fn)craft_op_check_dialpad, 0 },   /* 2d17 */
    { 0x00e1, 0x00, 0x0121, 0x0000, (far_fn)craft_op_make_answer_call, 0 },   /* 2d22 */
    { 0x0343, 0x00, 0x0122, 0x0123, (far_fn)craft_tel_number_show, 0 },   /* 2d2d */
    { 0x026e, 0x00, 0x0124, 0x0123, (far_fn)craft_ncc_number_show, 0 },   /* 2d38 */
    { 0x02a1, 0x00, 0x0125, 0x0000, (far_fn)menu_node_opcode_number, 0 },   /* 2d43 */
    { 0x0171, 0x00, 0x0126, 0x0114, (far_fn)craft_op_run_shared, &craft_op_sub_recs[3] },   /* 2d4e */
    { 0x02d8, 0x00, 0x013d, 0x0000, (far_fn)craft_op_728_check_smartcard, 0 },   /* 2d59 */
    { 0x02b0, 0x00, 0x012a, 0x012b, (far_fn)craft_op_out_of_service, 0 },   /* 2d64 */
    { 0x0112, 0x00, 0x012d, 0x012e, (far_fn)craft_op_vfd_brightness, 0 },   /* 2d6f */
    { 0x027c, 0x00, 0x012f, 0x0000, (far_fn)craft_op_check_memory, 0 },   /* 2d7a */
    { 0x016a, 0x01, 0x013b, 0x013a, (far_fn)craft_op_fix_ncc_number, 0 },   /* 2d85 */
    { 0x02e1, 0x01, 0x0139, 0x013a, (far_fn)craft_op_fix_string, 0 },   /* 2d90 */
    { 0x02e2, 0x01, 0x0146, 0x013a, (far_fn)craft_op_fix_amp, 0 },   /* 2d9b */
    { 0x0144, 0x01, 0x0145, 0x0000, (far_fn)craft_op_output_debug, 0 },   /* 2da6 */
    { 0x015d, 0x01, 0x0132, 0x013a, (far_fn)craft_op_fix_tel_number, 0 },   /* 2db1 */
    { 0x010b, 0x00, 0x0144, 0x0000, (far_fn)craft_op_answer_detection, 0 },   /* 2dbc */
    { 0x018e, 0x00, 0x014a, 0x0123, (far_fn)craft_op_fw_version, 0 },   /* 2dc7 */
    { 0x00fc, 0x00, 0x014b, 0x0000, (far_fn)craft_op_show_alarms, 0 },   /* 2dd2 */
    { 0x00de, 0x00, 0x014c, 0x0000, (far_fn)craft_op_cash_box_amount, 0 }    /* 2ddd */
};

/* 2de8-2e60 (121 B) 11 x 11-byte craft menu records {node code, flag, msg, msg2, handler, sub-record} of menu group 1001 (0x3e9) */
const struct menu_rec menu_recs_grp1001[11] = {
    { 0x03f3, 0x02, 0x0000, 0x0000, (far_fn)craft_op_check_co_line, 0 },   /* 2de8 */
    { 0x03f4, 0x02, 0x0000, 0x0000, (far_fn)craft_tel_number_write, 0 },   /* 2df3 */
    { 0x03f5, 0x02, 0x0000, 0x0000, (far_fn)craft_serial_number_write, 0 },   /* 2dfe */
    { 0x03f6, 0x02, 0x0000, 0x0000, (far_fn)craft_ncc_number_write, 0 },   /* 2e09 */
    { 0x03f7, 0x02, 0x0000, 0x0000, (far_fn)craft_op_answer_detection, 0 },   /* 2e14 */
    { 0x03f8, 0x02, 0x0000, 0x0114, (far_fn)craft_op_run_shared, &craft_op_sub_recs[4] },   /* 2e1f */
    { 0x03f9, 0x02, 0x0000, 0x0118, (far_fn)craft_op_check_dialpad, 0 },   /* 2e2a */
    { 0x03fa, 0x02, 0x0000, 0x0000, (far_fn)craft_op_check_cardreader, 0 },   /* 2e35 */
    { 0x03fe, 0x00, 0x0000, 0x0000, (far_fn)craft_op_728_check_smartcard, 0 },   /* 2e40 */
    { 0x03fb, 0x02, 0x0000, 0x0000, (far_fn)craft_op_check_coin_unit, 0 },   /* 2e4b */
    { 0x03fc, 0x02, 0x0000, 0x0000, (far_fn)craft_install_complete, 0 }    /* 2e56 */
};

/* 2e61-2eab (75 B) 5 x 15-byte craft menu groups {group code, flags, timer cell, records, count, enter gate, done hook, leave hook} (09 config_table_find_by_id parses it bytewise); 2.11 319c */
const struct menu_group menu_groups_raw[5] = {
    { 0x03e8, 0x02, 0x00, &craft_task11_flag_arg, menu_recs_grp1000, 5, (menu_fn)menu_cb_ret_true, (menu_fn)menu_group_done_hook, (menu_fn)menu_cb_ret_true },   /* 2e61 */
    { 0x03e9, 0x02, 0x01, &menu_tmo_default, menu_recs_grp1001, 11, (menu_fn)menu_gate_install, (menu_fn)menu_group_done_hook, (menu_fn)menu_leave_hook_install_maint },   /* 2e70 */
    { 0x03ea, 0x02, 0x01, &menu_tmo_short, menu_recs_grp1002, 1, (menu_fn)menu_cb_ret_true, (menu_fn)menu_group_done_hook, (menu_fn)menu_cb_ret_true },   /* 2e7f */
    { 0x03ec, 0x02, 0x01, &menu_tmo_default, menu_recs_grp1004, 1, (menu_fn)menu_cb_ret_true, (menu_fn)menu_group_done_hook, (menu_fn)menu_cb_ret_true },   /* 2e8e */
    { 0x03eb, 0x01, 0x01, &menu_tmo_default, menu_recs_grp1003, 24, (menu_fn)menu_gate_maint_list, (menu_fn)menu_group_done_hook, (menu_fn)menu_leave_hook_install_maint }    /* 2e9d */
};

/* 2eac-2eac (1 B) number of menu groups (09 config_table_find_by_id loop bound); 2.11 31e7 */
const uint8_t menu_group_count = 5;

