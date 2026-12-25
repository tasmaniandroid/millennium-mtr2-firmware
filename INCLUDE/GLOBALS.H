/* GLOBALS.H -- shared RAM cells */
#ifndef GLOBALS_H
#define GLOBALS_H

#include "TYPES.H"
#include "TCB.H"
#include "SLOTTAB.H"
#include "RAMBLKS.H"
#include "DESCBLK.H"
#include "CARDTYPS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "PMSG.H"
#include "PCHANQ.H"
#include "NVHDR.H"
#include "NCCRECS.H"
#include "NCCPROV.H"
#include "NCCFRAME.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "NCC.H"

/* Every other moved cell is declared by STRUCT TAG (incomplete type): the full types live in config.h,
 * dialtype.h, card_types.h -- a TU that DEREFERENCES them includes those headers itself (keeps SC180's symbol
 * table small for modules that include GLOBALS.H plus every subsystem header).
 * SC180 CAVEATS (1.60d, verified): (a) an OBJECT declared `extern struct T x;` before T is defined keeps size 0
 * for the whole TU (struct assignment -> ld bc,0; sizeof -> 0), member access is still fine -- so an object cell
 * that is used WHOLE needs a complete type here (hence pchan_rec.h); (b) a pointer cell `struct T *p` first seen
 * here and a later `const struct T *` parameter are different types (Error 328) -- keep `const` off T pointers.
 * USE-SITE FORMS (views_apply2): a container that is accessed as bytes is `union X_u { struct X_s f; uint8_t raw[N]; }`
 * -> X.raw[i] / X.raw (never `(uint8_t *)&X`), typed members as X.f.<member>; a word whose bytes have roles is
 * `union { uint16_t w; struct { uint8_t lo, <role>; } b; }` -> X.b.<role>; pchan_a / pchan_b carry role-named
 * header bytes (pchan_rec.h). A few leaf names used across many modules are VIEW MACROS next to their type
 * (`#define NAME (container.path.NAME)`, tagged `view macro` on its line, in nccrecs.h / callbufs.h) -- the exception.
 * NO POINTER PUNS at use sites (`(*(T *)&X...)`): the container defines each typed view ONCE as a member and the use site
 * names it -- byte blocks are real structs (a_session_blk.stream_window_size), a slot read at two types is a union member
 * (cdr_list_ring.stored.s / .u, a_session_blk.h4b.l / .sl / .h, card_op_status_slot.op_cb.fn), a volatile view is a volatile arm
 * (event_grp0.v.ctl_events, event_grp0.vw). The remaining puns are the volatile views of single cells, listed by root in the README.
 * PER-MODULE TYPED VIEWS (views_apply4): one name per address. A cell that modules used to re-declare under a second, typed name
 * (card_type_tbl_rows, rec33_table_raw, pchan_b_b4e_b6, tar9_97c5_m54_s9 ...) is a `union <cell>_view`: the canonical type is the
 * arm f (struct/typedef object), p (pointer), t (table), b / raw (bytes), the old views are the other arms, named like the old
 * suffix (card_type_tbl.rows, rec33_table.raw, pchan_b.b4e_b6, tariff_blk2.m54_s9); the arm types live in the type-only headers
 * (ramblks.h, rec33.h). Asm spells interior addresses _cell+offset. Every RAM address has exactly one name. */

struct card_ctx;
struct l0c_grp;
struct rent;
struct cmd_entry;
struct q5a_cs;
struct rs_rec;
struct l0c_item;
struct menu_item;
struct route_ent_s;
struct stats_blk;
struct sm_rec;
/* ===== 0x8000-0x8FFF  low RAM: boot/NCC L2, kernel vars, card/APDU session ===== */
extern uint8_t port40_out_shadow;  /* 8002 */  /* shadow of output port 0x40 (hardware-ports.md) | output latches for 0x40 / 0x41 */
extern uint16_t dl_block_check;  /* 8003 */  /* dl status block, naming-fidelity */
extern uint8_t dl_status_block[0x11];  /* 8005 */  /* dl status block, naming-fidelity */
extern uint8_t ram_u8_8020;  /* 8020 */
extern uint8_t ram_u8_8021;  /* 8021 */
extern uint8_t ram_u8_8022;  /* 8022 */
extern uint8_t ram_u8_8023;  /* 8023 */
extern uint8_t ram_u8_8024;  /* 8024 */
extern uint8_t ram_u8_8025;  /* 8025 */
extern uint8_t dl_settings_block_image[];  /* 8026 */
extern uint8_t hook_count_nv_image;  /* 8027 */
extern uint8_t config_hook_count;  /* 8044 */
extern uint8_t dl_misc_block_image[];  /* 8066 */
extern uint8_t boot_stage;  /* 807c */  /* stage byte tested against 0x10 */
extern uint8_t dl_settings_tail_image[];  /* 807e */
extern uint16_t sram_magic_marker_a;  /* 80fe */
extern uint8_t line_call_step_counter;  /* 8100 */
extern uint16_t ncc_l2_timeouts;  /* 8101 */  /* three timeouts (ticks) */
extern uint16_t ncc_connect_tmo;  /* 8103 */  /* three timeouts (ticks) */
extern uint16_t ncc_tx_kick_arg;  /* 8105 */  /* three timeouts (ticks) */
extern uint8_t ncc_conn_cfg_copy;  /* 8107 */
extern uint8_t ncc_conn_seen;  /* 8108 */
extern uint8_t *ncc_rx_record_desc_ptr;  /* 8109 */  /* current record descriptor */
extern uint8_t *ncc_rx_frame_accepted_ptr;  /* 810b */  /* frame accepted for dispatch */
extern uint8_t *ncc_rx_frame_ptr;  /* 810d */  /* frame just received (asm _ncc_rx_frame_ptr) */
extern int16_t ncc_rx_record_len;  /* 810f */  /* / 8111 (signed: ROM uses __icmp) */
extern int16_t ncc_rx_bytes_left;  /* 8111 */  /* 810f / 8111 (signed: ROM uses __icmp) */
extern uint8_t ncc_rx_seq_cur;  /* 8113 */
extern uint8_t ncc_rx_next_seq;  /* 8114 */
extern uint8_t ncc_rx_error_code;  /* 8115 */
extern uint16_t ncc_rx_remaining;  /* 8116 */
extern uint8_t *ncc_rx_data_ptr;  /* 8118 */
extern uint8_t *ncc_slot_ptr;  /* 811a */  /* current slot pointer; base = ram:8124 */
extern uint8_t ram_811c;  /* 811c */
extern uint8_t ram_811d;  /* 811d */
extern uint8_t rx_ctrl_class;  /* 811e */
extern uint8_t ncc_slot_index;  /* 811f */  /* loop counter */
extern uint8_t ncc_rx_ack_flags;  /* 8120 */  /* (written by the parser, read by the L2 task) */
extern uint8_t ncc_rx_state;  /* 8121 */
extern uint8_t ncc_rx_retry_count;  /* 8122 */
extern uint8_t ncc_nack_count;  /* 8123 */
extern uint8_t ncc_slots_8124[3][0x107];  /* 8124 */  /* , byte +6 = slot index */
extern union asci1_b03_tx_len_u { uint16_t w; struct { uint8_t lo, hi; } b; } asci1_b03_tx_len;  /* 8439 */
extern uint8_t asci1_b03_tx_param;  /* 843b */
extern uint8_t asci1_b03_tx_cur;  /* 843c */
extern uint8_t asci1_b03_tx_abort;  /* 843d */  /* ram:???? [low inferred] - ADDRESS UNRESOLVED (set in ncc_l2_reset); place via linker/unknown */
extern uint8_t *ncc_tx_frame;  /* 843e */  /* the frame currently being built */
extern struct ncc_ctl_frame ncc_ctl_frame_buf;  /* 8440 */
extern struct ncc_data_frame ncc_data_frame_buf;  /* 8547 */
extern union msg_record_buf_ptr_u { uint16_t w; uint8_t *p; } msg_record_buf_ptr;  /* 864e */  /* NCC tx frame write cursor (near address) | tx buffer write cursor (RE: msg_out_ptr) */
extern union asci1_b03_tx_count_u { uint16_t w; int16_t sw; struct { uint8_t lo, hi; } b; } asci1_b03_tx_count;  /* 8650 */  /* (signed: ROM uses __icmp) */
extern uint8_t line_event_notify_enable;  /* 8652 */
extern uint8_t ncc_tx_seq;  /* 8653 */
extern uint8_t ncc_l2_ctrl;  /* 8654 */
extern union ncc_l2_flags_u { uint16_t w; struct { uint8_t lo, ncc_l2_status; } b; } ncc_l2_flags;  /* 8655 */  /* (8655/8656 also written as one word) */
extern union ncc_terminal_id_u ncc_terminal_id;  /* 8657 */
extern union stats_record_block_u stats_record_block;  /* 865c */
extern struct provision_table provision_table_checksum;  /* 86a4 */  /* 0x3c block (b0 = sum8) */
extern uint16_t sram_magic_marker_c;  /* 86e2 */
extern uint16_t sram_magic_marker_d;  /* 86e4 */
extern uint16_t sram_magic_marker_b;  /* 8766 */
extern uint16_t stats_counter_tbl_a[3];  /* 8768 */  /* 3 words */
extern uint16_t stats_counter_tbl_b[3];  /* 876e */  /* 3 words */
extern uint16_t nv_rec_cnt_by_class[3];  /* 8774 */  /* 3 words */
extern uint16_t nv_rec_cnt_total;  /* 877a */
extern uint16_t nv_rec_cnt_peak;  /* 877c */
extern uint16_t stats_weighted_tbl[3];  /* 877e */  /* 3 words */
extern uint16_t stats_weighted_total;  /* 8784 */
extern nv_hdr_t nv_hdr;  /* 8786 */  /* NV-store format header (include/nvhdr.h) */
extern uint8_t desc_pool_nodes[];  /* 87d0 */
extern uint16_t card_type_match_word;  /* 8803 */
extern uint8_t apdu_retry;  /* 8805 */  /* verify retry counter */
extern uint8_t card_sec_idx;  /* 8806 */  /* scan cursor for card_security_next_set_idx */
extern union card_sec_bm_u card_sec_bm;  /* 8807 */  /* 5 x {diff mask, diff-bit values} pairs (8807+2i / 8808+2i) */
extern union card_sec_ref_u card_sec_ref;  /* 8811 */  /* copy of the 13-byte card context (cells at +8..+12) */
extern uint8_t apdu_sess_ctx[0xd];  /* 881e */  /* 13-byte session/card context */
extern uint8_t apdu_last_kind;  /* 882b */  /* last status kind */
extern uint8_t apdu_sess_state;  /* 882c */  /* 0 idle 1/2/4 see apdu_session_state_machine */
extern apdu_fn apdu_step;  /* 882d */  /* current template step (0 = fresh) */
extern uint8_t cardslot_block_flag;  /* 882f */  /* cleared by modreg_state_reset */
extern uint16_t aux_dev_state_flags;  /* 8830 */  /* Batch2 roled, naming-fidelity */
extern uint8_t call_acct_poll_count;  /* 8832 */  /* Batch2 roled, naming-fidelity */
extern uint16_t call_aux_stage;  /* 8833 */  /* set to 3 on coin path */
extern uint16_t ui_dial_flags;  /* 8835 */  /* option word: bit4 0x10, bit9 0x200, bit10 0x400, bit12 0x1000 | option word; bit0 -> ui_dial_flag0_test, bit1 (505d), bit13 */
extern uint8_t call_dial_stage_flags;  /* 8837 */  /* bit0/bit1 = "stage done" bookkeeping | bit2 set when a key was pending */
extern uint8_t card_prog_ticks;  /* 8964 */  /* program-pulse length in kernel ticks */
extern union card_op_word_u { uint16_t w; uint8_t *card_op_data_8965; } card_write_bit_index;  /* 8965 */
extern uint8_t *card_wr_src_ptr;  /* 8967 */
extern uint16_t card_bit_end;  /* 8969 */
extern uint16_t card_bit_pos;  /* 896b */  /* SLE4406 bit cursor (16-bit in this bank; sle4406.c says u32) | current bit position in the sync transfer; 0xffff = idle */
extern uint8_t *card_op_reply_buf;  /* 896d */  /* reply frame under construction (0 = none) | reply record of the async op */
extern uint16_t card_op_cont;  /* 896f */  /* continuation stored into card_op_pending when an op goes async */
extern uint16_t card_op_pending;  /* 8971 */  /* completion routine of the card op in progress (code address) | completion routine of the card op in progress; 0 = idle */
extern uint8_t card_slot_select_index;  /* 8973 */
extern uint16_t card_proto_handler_vector;  /* 8a07 */  /* card protocol handler vector (set by bank_5a card_proto_h1) */
extern void (*card_rx_cb)(struct card_ctx *, uint8_t);  /* 8a0b */
extern uint16_t (*card_tx_cb)(struct card_ctx *);  /* 8a0d */  /* int-return => cleanup pop de (preserves HL) + ld a,l for out0 */
extern void (*card_err_cb)(struct card_ctx *, uint8_t, uint8_t);  /* 8a0f */  /* (ctx, stat&0x70, byte) */
extern void (*card_ctx)(struct card_ctx *);  /* 8a11 */
extern union card_cb_ctx_view card_cb_ctx;  /* 8a13 */  /* argument handed to the ASCI0 callbacks */
extern uint16_t card_timeout_ticks;  /* 8a43 */
extern union card_cur_slot_view card_cur_slot;  /* 8a45 */
extern struct card_slot card_slot_a;  /* 8a47 */  /* the "current" (cached) slot object */
extern uint8_t card_slot2_init_byte_b;  /* 8cc7 */
extern uint8_t card_slot2_init_byte_c;  /* 8cc8 */
extern union card_op_status_slot_view card_op_status_slot;  /* 8cc9 */  /* the "status word" slot object (endpoint 2) */
extern uint8_t card_slot2_init_byte_23;  /* 8f49 */
extern uint8_t card_slot2_init_flag;  /* 8f4a */
extern uint8_t card_slot_sel;  /* 8f4b */
extern uint8_t card_slot_scan_state;  /* 8f4c */
extern union card_slot_table_view card_slot_table;  /* 8f4d */  /* 5 x 5-byte slot entries (slots.c); only its first byte is named: the uses take its address */
extern uint8_t dialstr_start_flag;  /* 8f66 */
extern uint8_t call_charge_timer_state;  /* 8f67 */
extern uint16_t call_charge_tick;  /* 8f68 */
extern uint32_t ui_tariff_period_charge_tmp;  /* 8f6a */
extern uint16_t ui_prompt_mode_flags;  /* 8f6e */  /* bit1/bit2 coin-mode flags, bit4/bit5 (0x3000), 0x20, 0x80 */
extern union ui_prompt_elapsed_u { uint32_t l; int32_t sl; struct { uint16_t lo, hi; } w; } ui_prompt_elapsed;  /* 8f70 */  /* Batch2 roled, naming-fidelity */
extern uint16_t call_acct_countdown_secs;  /* 8f74 */  /* Batch2 roled, naming-fidelity */
extern int16_t call_msg_remaining_i16;  /* 8f76 */
extern uint16_t call_msg_pending_w;  /* 8f78 */
extern uint32_t call_charge_pending;  /* 8f7a */
extern union call_charge_step_acc_u { uint32_t l; int32_t sl; struct { uint8_t b0, b1, b2, b3; } b; } call_charge_step_acc;  /* 8f7e */
extern uint32_t call_charge_work;  /* 8f82 */  /* Batch1 roled singleton (naming-fidelity) */
extern uint32_t call_credit_remaining;  /* 8f86 */  /* Batch1 roled singleton (naming-fidelity) */
extern uint32_t call_charge_accum_a;  /* 8f8a */
extern uint32_t call_charge_accum_b;  /* 8f8e */
extern uint8_t coin_link_ack_flag;  /* 8f92 */
extern uint8_t coin_task_flag;  /* 8f93 */  /* 0x02 = coin task needs servicing */
extern uint8_t periph_escrow_retry_count;  /* 8f9e */
extern uint8_t stats_blk_scratch[1];  /* 8f9f */
extern int16_t charge_delta;  /* 8fa0 */  /* Batch1 roled singleton (naming-fidelity) */
extern uint16_t stats_counter_tab[0x10];  /* 8fa2 */
extern uint16_t stats_counter_total;  /* 8fc2 */
extern uint8_t periph_mode_flag;  /* 8fc4 */  /* 0 = 'z' last sent, 1 = 'a' last sent */
extern uint8_t periph_status_bits;  /* 8fc5 */  /* |=0x02 'D', |=0x40 'I', |=0x80 'J' (validator fault latches) | |=0x02 on 'D', |=0x40 on 'I', |=0x80 on 'J' */
extern uint8_t periph_fault_debounced_bits;  /* 8fc6 */  /* debounced fault bits (see coin_fault_debounce) */
extern uint8_t periph_fault_changed_bits;  /* 8fc7 */  /* bits that just changed state in the last status build */
extern uint8_t periph_fault_debounce_cnt[8];  /* 8fc8 */  /* per-bit debounce counters */
extern struct coin_uart_soft_state_s coin_uart_soft_state;  /* 8fd0 */  /* coin-uart soft state block (indexed by addr-0x8fd0) */  /* views: coin_uart_soft_state_raw (uint8_t) */

/* ===== 0x9000-0x9FFF  UI/menu, call/dialplan, card-swipe state, NCC queues ===== */
extern uint8_t ram_u8_9000[];  /* 9000 */
extern uint8_t periph_escrow_step_count;  /* 9027 */
extern uint8_t periph_link_phase;  /* 9028 */  /* link phase (3 / 5 / 10 meaningful) */
extern uint8_t periph_cmd_substep;  /* 9029 */
extern uint8_t startup_state_flags;  /* 902a */
extern union l_902b_u { uint32_t l; int32_t sl; struct { uint8_t b0, b1, b2, b3; } b; } timer_now_adjust;  /* 902b */
extern union pm_902f_u { uint16_t w; struct { uint8_t lo, hi; } b; } pm_902f;  /* 902f */
extern uint8_t menu_flags;  /* 9031 */  /* bit0 = menu engine armed (gates key dispatch) */
extern uint8_t menu_group_mode;  /* 9032 */  /* copy of group.mode (1 = list) */
extern uint8_t menu_list_cursor;  /* 9033 */
extern uint8_t menu_list_prev_cursor;  /* 9034 */
extern uint16_t craft_op_state_code;  /* 9035 */  /* current node (group id on entry, then item id) */
extern uint16_t craft_ncc_number_msg_code;  /* 9037 */  /* current item id */
extern uint16_t menu_list_item_id;  /* 9039 */
extern uint8_t menu_list_count;  /* 903b */
extern uint8_t menu_item_active;  /* 903c */  /* 1 while an item's handler is running */
extern uint8_t menu_list_flags;  /* 903d */
extern union menu_aux_raw_view menu_aux_raw;  /* 903e */
extern uint8_t craft_install_pending[8];  /* 9040 */  /* default per-item scratch */
extern union menu_list_items_base_view menu_list_items_base;  /* 9048 */  /* views: menu_list_items_base_menu_item (menu_item *) */
extern union menu_cur_raw_view menu_cur_raw;  /* 904a */
extern struct l0c_grp *menu_cur_group_l0c_grp;  /* 904c */  /* current menu group */
extern uint8_t craft_cardreader_check_flag;  /* 904e */
extern uint16_t craft_task11_flag_arg;  /* 904f */
extern uint16_t craft_op_out_of_service_msg;  /* 9051 */
extern uint8_t access_digit_buf[4];  /* 9053 */  /* digits typed so far (packed BCD) */
extern uint8_t menu_pin_nibbles[3];  /* 9057 */
extern uint16_t menu_list_key_entry;  /* 905a */
extern uint16_t craft_display_copy;  /* 905d */  /* last message id shown with timeout */
extern uint16_t craft_display_src;  /* 905f */  /* current display state / message id */
extern uint8_t craft_install_done_flag;  /* 9061 */
extern uint8_t craft_display_index;  /* 9062 */  /* digits typed so far */
extern uint8_t craft_test_phase;  /* 9063 */
extern uint8_t craft_test_mode;  /* 9064 */
extern uint8_t call_dial_number_buf[0xa];  /* 9065 */
extern uint8_t install_wizard_digit_flag;  /* 906f */
extern uint8_t config_sel_mask_hi;  /* 9070 */
extern uint8_t config_sel_mask_lo;  /* 9071 */
extern uint8_t config_sel_index;  /* 9072 */
extern union craft_op_answer_flags_u { uint16_t w; struct { uint8_t lo, craft_op_status_flags; } b; } craft_op_answer_flags;  /* 9073 */  /* bit3 = hook state, bit0, bit6, bit7 used by nodes | 16-bit; bit0/3/6/9 used here */
extern union craft_install_param_u { uint16_t w; struct { uint8_t lo, hi; } b; } craft_install_param;  /* 9075 */  /* a working RAM copy staged before a block write */
extern uint8_t craft_vfd_brightness_level;  /* 9077 */
extern uint8_t craft_op_step;  /* 9078 */  /* per-handler sub-state | craft state */
extern uint8_t cmd_table_mode;  /* 9079 */
extern uint8_t config_sel_tbl_index;  /* 907a */
extern int16_t ui_tariff_period_len_a;  /* 907b */
extern int16_t ui_tariff_period_len_b;  /* 907d */
extern uint16_t call_timing_msg_w;  /* 907f */
extern uint32_t ui_template_value_u32;  /* 9081 */
extern union call_credit_snapshot_u { uint32_t l; struct { uint8_t b0, b1, b2, b3; } b; } call_credit_snapshot;  /* 9085 */
extern union ui_prompt_elapsed_snapshot_u { uint32_t l; int32_t sl; struct { uint8_t b0, b1, b2, b3; } b; } ui_prompt_elapsed_snapshot;  /* 9089 */
extern uint8_t ui_task_phase_counter;  /* 908d */
extern uint8_t ui_task_aux_state;  /* 908e */
extern uint8_t rate_msg_busy_flag;  /* 908f */
extern uint8_t vfd_last_cmd;  /* 9090 */  /* last char/ctrl sent to the VFD (0xff = none) | last control code sent (de-dup) */
extern uint8_t msgq_cursor_col;  /* 9091 */  /* display cursor column saved at init */
extern uint8_t vfd_col_saved;  /* 9092 */
extern uint8_t vfd_column;  /* 9093 */  /* current cursor column */
extern uint8_t rate_msg_cur_char;  /* 9094 */
extern uint8_t *rate_msg_line_start_ptr;  /* 9095 */
extern uint8_t *rate_msg_read_ptr;  /* 9097 */
extern uint8_t rate_msg_display_state;  /* 9099 */
extern uint8_t rate_msg_active_flag;  /* 909a */
extern uint8_t rate_msg_char_count;  /* 909b */
extern uint8_t rate_msg_entry_index;  /* 909c */
extern uint8_t ui_slot_status_flags;  /* 909d */  /* bit0: slot A live, bit1: slot B live */
extern union ui_slot_ctl_state_a_view ui_slot_ctl_state_a;  /* 909e */  /* slot control state A (first byte of a 0x14-byte slot record; the rest are separate cells) */
extern uint8_t ram_u8_90a1;  /* 90a1 */
extern uint8_t ram_u8_90a2;  /* 90a2 */
extern uint8_t ram_u8_90a6;  /* 90a6 */
extern uint8_t ram_u8_90aa;  /* 90aa */
extern uint8_t ram_u8_90ae;  /* 90ae */
extern union slot_b_p24_b_view slot_b_p24_b;  /* 90b2 */  /* slot control state B (first byte of a 0x14-byte slot record) */
extern uint8_t ui_slot_b_default_id;  /* 90b5 */  /* Batch2 roled, naming-fidelity */
extern uint8_t ui_slot_b_field_clear;  /* 90b6 */  /* Batch2 roled, naming-fidelity */
extern uint8_t ui_slot_b_flag_clear;  /* 90ba */  /* Batch2 roled, naming-fidelity */
extern uint8_t msgq_buf[0x1e];  /* 90c6 */
extern uint8_t *dial_digits_merge_out_ptr;  /* 90e4 */  /* current write pointer into the buffer */
extern uint8_t dial_digits_merge_flags;  /* 90e6 */  /* state bits (bit7 = reset pending) */
extern uint8_t dial_digits_merge_tab_index;  /* 90e7 */  /* cleared at init; role unknown */
extern struct mnode *ram_90e8;  /* 90e8 */
extern uint8_t ui_cursor_offset;  /* 90ea */  /* DAT_ram_9438 / DAT_ram_90ea */
extern uint8_t ui_screen_prev;  /* 90eb */
extern uint16_t ui_task_flag_arg;  /* 90ec */
extern uint8_t ui_call_fail_state;  /* 90ee */  /* call-fail UI sub-state 0..4 */
extern uint8_t cardslot_waitcard_timer;  /* 90ef */
extern uint8_t ui_input_mode;  /* 90f0 */
extern uint8_t ui_screen_id;  /* 90f1 */  /* bit3 gates the clear+short timer path | current UI screen id (9, 0xc seen) */
extern uint8_t ui_key_result_code;  /* 90f2 */
extern uint8_t ui_input_sub_a;  /* 90f3 */
extern uint8_t ui_input_count;  /* 90f4 */
extern uint16_t call_event_hold_flag;  /* 90f5 */
extern int16_t call_event_phase;  /* 90f7 */
extern uint8_t *call_key_buf_wr_ptr;  /* 90f9 */
extern uint8_t call_key_buf[0x1f];  /* 90fb */
extern uint16_t call_tone_gap_tick;  /* 911a */
extern uint8_t call_tone_gap_count_c;  /* 911c */
extern uint8_t call_tone_gap_count_b;  /* 911d */
extern uint8_t call_tone_gap_count_a;  /* 911e */
extern uint8_t call_tone_pending_flag;  /* 911f */  /* cleared at the end */
extern uint8_t call_tone_step;  /* 9120 */  /* progress marker 2..6 */
extern uint8_t call_tone_state;  /* 9121 */  /* 1 or 2 selects the event-handler branch */
extern uint8_t call_tone_state_b;  /* 9123 */
extern uint16_t line_timeout_tick_ref;  /* 9126 */  /* tick reference for the 200-tick check */
extern uint8_t line_relay_seq_state_9128;  /* 9128 */
extern uint8_t line_relay_seq_state_9129;  /* 9129 */
extern uint8_t line_relay_seq_state_912a;  /* 912a */
extern uint8_t sess_reply_task;  /* 912b */  /* task id that receives the done/abort group-signal */
extern uint8_t line_slot_arm_tick;  /* 912c */
extern uint16_t msg_table_base_ptr;  /* 912d */
extern int32_t msg_table_default_entry;  /* 912f */
extern uint8_t ui_state2_step_counter;  /* 9133 */  /* step counter in state 2 */
extern uint16_t ui_msg_word_current;  /* 9134 */
extern uint16_t ui_msg_table_select;  /* 9136 */
extern uint16_t ui_msg_word_pending;  /* 9138 */
extern uint8_t ui_msg_id;  /* 913a */
extern uint8_t periph_ui_task14_busy;  /* 913b */
extern uint8_t ui_msg_flags;  /* 913c */
extern uint8_t ui_msg_state;  /* 913d */
extern int32_t *msg_table_expand_ptr;  /* 913e */
extern union msg_table_out_ptr_u { uint16_t w; uint8_t *p; } msg_table_out_ptr;  /* 9140 */  /* Batch2 roled, naming-fidelity */
extern uint8_t speech_port40_latch_lo;  /* 9142 */  /* Batch2 roled, naming-fidelity */
extern uint8_t speech_port40_latch_b;  /* 9143 */  /* Batch2 roled, naming-fidelity */
extern uint8_t aux_dev_vote_bit2_clear;  /* 9162 */
extern uint8_t aux_dev_vote_samples;  /* 9163 */
extern uint8_t dtmf_poll_a_pending;  /* 9164 */
extern uint16_t aux_dev_capture_threshold_a;  /* 9165 */
extern uint16_t aux_dev_capture_threshold_b;  /* 9167 */
extern uint16_t aux_dev_number_len_a;  /* 9169 */
extern uint16_t aux_dev_number_len_b;  /* 916b */  /* Batch2 roled, naming-fidelity */
extern uint16_t aux_dev_number_len_c;  /* 916d */
extern uint8_t aux_dev_capture_phase;  /* 916f */  /* Batch2 roled, naming-fidelity */
extern uint8_t *aux_dev_dtmf_wr_ptr_a;  /* 9170 */
extern uint8_t aux_dev_dtmf_buf_a[0x16];  /* 9172 */
extern uint8_t *aux_dev_dtmf_wr_ptr_b;  /* 9188 */
extern uint8_t aux_dev_dtmf_buf_b[0x16];  /* 918a */
extern union aux_dev_91a0_u { uint16_t w; uint8_t *p; } aux_dev_91a0;  /* 91a0 */  /* Batch2 roled, naming-fidelity */
extern uint8_t aux_dev_dtmf_buf_c[0x16];  /* 91a2 */
extern uint8_t *aux_dev_dtmf_wr_ptr_c;  /* 91b8 */
extern uint8_t aux_dev_dtmf_buf_d[1];  /* 91ba */
extern uint8_t aux_dev_digit_count;  /* 91d8 */  /* Batch2 roled, naming-fidelity */
extern uint16_t aux_dev_capture_tick_count;  /* 91d9 */  /* Batch2 roled, naming-fidelity */
extern uint8_t aux_dev_capture_armed_flag;  /* 91db */  /* Batch2 roled, naming-fidelity */
extern uint8_t aux_dev_capture_active_flag;  /* 91dc */  /* Batch2 roled, naming-fidelity */
extern uint8_t dtmf_poll_signal_grp_arg;  /* 91dd */
extern uint8_t *dtmf_poll_expect_cursor;  /* 91de */
extern uint8_t dtmf_poll_expect_buf[0x18];  /* 91e0 */
extern uint8_t dtmf_poll_tick_limit;  /* 91f8 */
extern uint8_t dtmf_poll_b_pending;  /* 91f9 */
extern uint16_t dtmf_poll_timeout_limit;  /* 91fb */
extern uint8_t *dtmf_poll_digit_wr_cursor;  /* 91fd */
extern uint8_t dtmf_poll_digit_buf[0xc];  /* 91ff */
extern uint8_t dtmf_poll_pending_flag;  /* 920b */
extern uint8_t dtmf_poll_tick_cnt;  /* 920c */
extern uint16_t dtmf_poll_timeout_cnt;  /* 920d */
extern uint8_t line_poll_p41_2c_latch;  /* 920f */
extern uint8_t call_dial_restart_flag;  /* 9210 */
extern uint8_t line_poll_bit7_tick_cnt;  /* 9211 */
extern uint8_t dtmf_event_line_poll_cnt;  /* 9212 */
extern uint8_t dtmf_event_flags;  /* 9213 */
extern uint8_t dtmf_event_code;  /* 9214 */
extern uint8_t dtmf_event_line_state;  /* 9215 */
extern uint8_t dtmf_sess_active_flag;  /* 9216 */
extern uint8_t sess_result;  /* 9217 */  /* 1 = completed, 2 = aborted/error */
extern uint8_t sess_state;  /* 9218 */  /* poll state 0..5 (see dtmf_sess_poll) */
extern uint8_t dla_handoff_status;  /* 9219 */  /* 3 = line seized by this session */
extern uint8_t line_event_flag;  /* 921a */
extern uint8_t line_event_suppress_flag;  /* 921b */
extern uint16_t line_event_tick_a;  /* 921c */
extern uint16_t line_event_tick_b;  /* 921e */
extern uint16_t line_call_step_tick;  /* 9220 */  /* tick stamp of last tone activity */
extern uint8_t line_call_retry_count;  /* 9222 */  /* retry counter */
extern uint8_t dial_session_string_buf[0x15];  /* 9223 */  /* 21-byte working string for a session */
extern uint8_t line_call_state;  /* 9238 */  /* nonzero while a call/hook cycle is active (RE) */
extern uint8_t modem_signal_sample;  /* 9239 */  /* modem_signal_debounce_tick: result of the signal read X645b(2), ANDed with each slot entry mask byte */
extern uint8_t slot_armed_mask;  /* 923a */  /* bit i = slot i armed */
extern uint8_t slot_any_armed_flag;  /* 923b */  /* 1 while any slot armed */
extern struct slot_ent slot_tab[6];  /* 923c */  /* 6 x 8-byte timer/tone slot entries (struct slot_ent, call/slottab.h); entries 4/5 cfg6/cfg7 = the dial-string state-machine tx/seq bytes */
extern uint8_t ram_927a;  /* 927a */
extern uint8_t line_retry_count;  /* 927c */  /* retry counter for refused/hung-up results (0..2) [inferred] */
extern uint8_t craft_op_msg_index;  /* 927d */  /* call outcome 1..6 (dialplan_env.h) | call outcome 1..6 */
extern union ncc_call_req_cur_u { uint16_t w; struct { uint8_t lo, hi; } b; } ncc_call_req_cur;  /* 927e */  /* call-reason bit currently being served (0 = none) */
extern uint16_t ncc_call_req_pend;  /* 9280 */  /* pending call-reason bitmap (0x2000 = force-download call, ...) */
extern uint16_t sram_integrity_magic_9282;  /* 9282 */
extern uint8_t dla_handoff_block_flag;  /* 9284 */
extern uint8_t dla_handoff_retry_limit;  /* 9285 */
extern uint8_t dla_handoff_idle_flag;  /* 9286 */
extern uint8_t dla_handoff_pending_flag;  /* 9287 */
extern uint8_t stream_guard;  /* 9288 */
extern uint8_t ncc_call_reason_code;  /* 9289 */  /* NCC call reason code derived from 927e/9280 (0x24 = force download) */
extern uint8_t periph_rx_frame_cnt;  /* 928d */
extern uint8_t periph_cmd_read_byte;  /* 928e */
extern uint8_t periph_cmd_type;  /* 928f */
extern uint8_t periph_cmd_retry_count;  /* 9290 */
extern uint8_t periph_cmd_timeout_count;  /* 9291 */
extern uint8_t periph_cmd_flag_9292;  /* 9292 */
extern uint8_t periph_main_event_flags;  /* 9293 */
extern uint8_t periph_sm_retry_cnt;  /* 9294 */
extern uint8_t periph_sm_state;  /* 9295 */
extern uint8_t periph_main_phase;  /* 9296 */
extern union pm_9297_u { uint16_t w; struct { uint8_t lo, hi; } b; } pm_9297;  /* 9297 */
extern uint16_t periph_main_value_u16;  /* 9299 */
extern uint8_t call_state_mode_flags;  /* 929b */
extern uint8_t periph_main_cmd_flags;  /* 929d */
extern uint8_t call_input_ringbuf[3];  /* 929e */
extern uint8_t periph_txq_count;  /* 92a1 */
extern uint8_t ram_u8_92c2;  /* 92c2 */
extern uint8_t ram_u8_92c3;  /* 92c3 */
extern uint8_t periph_txq_used_count;  /* 92c4 */
extern uint8_t periph_txq_capacity;  /* 92c5 */
extern uint8_t ram_u8_9366;  /* 9366 */
extern uint8_t periph_txq_empty_flag;  /* 9368 */
extern uint8_t call_input_pending_cnt;  /* 9369 */
extern uint8_t ram_u8_936c;  /* 936c */
extern uint8_t ram_u8_936d;  /* 936d */
extern uint8_t ram_u8_936f;  /* 936f */
extern uint8_t ram_u8_9370;  /* 9370 */
extern uint8_t dial_class_entry_buf[0x34];  /* 9371 */  /* the dial string, NUL-terminated key codes (1..9,10=0) | outpulse dial string (call/routing.c) */
extern uint8_t dial_class_resolved_flag;  /* 93a5 */
extern uint8_t call_msg_len_posted_latch;  /* 93a6 */  /* latch (set when the message length has been posted) */
extern uint8_t call_msg_entry_idx;  /* 93a7 */  /* current line / entry index (0..7 used, step on key 4) */
extern uint8_t call_msg_display_state;  /* 93a8 */  /* display state machine 0..5 */
extern struct call_msg_digit_buf_s call_msg_digit_buf;  /* 93a9 */  /* collected digit string (NUL-terminated) */
extern uint8_t dial_class_entry_copy[0x34];  /* 93ed */
extern uint8_t call_dial_record_type_flag;  /* 9421 */
extern uint8_t dialstr_parse_done_flag;  /* 9422 */  /* 1 = a complete match was found, stop scanning */
extern uint8_t call_dial_rec_byte;  /* 9423 */
extern uint8_t dial_class_enable_flag;  /* 9424 */
extern uint8_t call_route_index_sel;  /* 9425 */
extern union carrier_code_nibbles_u { uint16_t w; struct { uint8_t lo, call_dial_marker_byte; } b; } carrier_code_nibbles;  /* 9426 */
extern uint8_t dial_class_variant;  /* 9428 */  /* rate-mode override (0 = by call type) */
extern uint8_t card_slot_idx;  /* 9429 */
extern uint8_t card_type_idx;  /* 942a */  /* card-type / issuer table index */
extern uint8_t call_mode_arg_942b;  /* 942b */  /* index of the matched class record */
extern uint8_t dial_class_flags_942c;  /* 942c */  /* class flags (class record +0x1c) */
extern uint8_t call_mode_sel_src;  /* 942d */
extern uint8_t call_mode_sel_code;  /* 942e */  /* route code (0xff = none yet) */
extern uint16_t ram_u16_942f;  /* 942f */
extern uint8_t call_state_m_9431_clear;  /* 9431 */
extern uint8_t ram_9432;  /* 9432 */
extern uint8_t pin_buf[4];  /* 9433 */  /* collected PIN keys */
extern uint8_t call_hold_pending_flag;  /* 9437 */  /* nonzero = hold/transfer pending [inferred] */
extern uint8_t call_pin_digits_remaining;  /* 9438 */  /* DAT_ram_9438 / DAT_ram_90ea */
extern uint8_t call_state_next_code;  /* 9439 */
extern uint8_t call_digits_fed_count;  /* 943a */  /* number of digits fed so far */
extern struct match_result call_class_a;  /* 943b */  /* dial-plan match record: .status 0 none / 1 full / 2 partial, .flags, .type, .b3, .w4, .mode, .idx (call/dialtype.h) */
extern struct call_route_hdr_s call_route_hdr;  /* 9443 */
extern uint8_t dial_match_flags;  /* 944b */  /* bit0 skip-optional, bit1 accept, bit2 pending-op, bit3 alt-accept, bit4 conflict */
extern uint8_t dial_match_pos;  /* 944c */  /* position inside the current entry's class bytes */
extern union line_rec_cur_ptr_view line_rec_cur_ptr;  /* 944d */
extern uint8_t route_list_count;  /* 944f */  /* number of route-list items | match-stack depth, max 8 */
extern union route_list_u { uint8_t raw[0x10]; uint8_t a0[8][2]; } route_list;  /* 9450 */  /* 8 frames of [entry_index, flags] | [entry_index, list_flags] pairs */
extern uint8_t dial_match_entry_idx;  /* 9460 */  /* current entry index */
extern uint8_t dial_parse_result;  /* 9461 */  /* last dialstr_parse_prefix() verdict (1..4) */
extern uint8_t call_sub_state;  /* 9462 */  /* (asm alias) | (alias) */
extern uint8_t call_flags_a;  /* 9463 */  /* bit2 = [inferred] message display enabled | multi-alias canonical (naming-fidelity) */
extern uint8_t call_mode_flags_9464;  /* 9464 */  /* bit0 stage dial buf, bit4/bit5 call-mode bits */
extern uint8_t call_mode_9465;  /* 9465 */  /* payment/call-type byte of the call being closed */
extern uint8_t call_flags_9466;  /* 9466 */  /* bit2 = alt line table, bit6 = alt route/progress */
extern uint8_t call_msg_flags;  /* 9467 */  /* bit6 = supervision seen */
extern uint8_t cdr_flags_9468;  /* 9468 */
extern uint8_t cdr_field_ptr_946c[2];  /* 946c */
extern uint8_t cdr_field_946e[2];  /* 946e */
extern uint8_t ui_call_screen_state;  /* 9470 */  /* supervision sub-state 0..3 */
extern uint8_t ui_call_screen_tab_index;  /* 9471 */
extern uint8_t call_phase_valid_flags;  /* 9472 */
extern uint8_t cnt_9473;  /* 9473 */  /* per-call counter incremented at call open */
extern uint8_t call_open_count_a;  /* 9474 */  /* per-call counter incremented at call open */
extern uint8_t call_mode_busy_flag;  /* 9475 */  /* sub-state of the call-progress driver (0..5) | 1 = alt route committed */
extern uint8_t dial_valid_flag_9476;  /* 9476 */  /* alt-dial sub-state 0..9 */
extern uint8_t ram_947b;  /* 947b */
extern uint8_t dial_matched_entry_idx;  /* 947c */  /* pool index of the matched entry */
extern uint8_t call_dial_buf_saved_flag;  /* 947d */
extern uint8_t route_triple_a[3];  /* 947e */  /* 3-byte copy target for sub-type 1 */
extern uint8_t route_triple_b[3];  /* 9481 */  /* 3-byte copy target for sub-type 2 */
extern union route_scratch_a_u route_scratch_a;  /* 9486 */  /* second output buffer (memset by _parse) */
extern uint8_t dial_digit_buf[0x34];  /* 94ba */  /* typed digits (key codes), NUL terminated */
extern uint8_t *dial_digit_cursor;  /* 94ee */  /* write cursor into the typed-digit buffer 94ba */
extern uint8_t coin_class_idx;  /* 94f0 */
extern uint8_t call_dial_digit_flag;  /* 94f1 */
extern uint8_t call_coin_route_pending;  /* 94f2 */  /* nonzero = a coin-class route is waiting to be dialed */
extern uint8_t call_digit_appended_flag;  /* 94f3 */
extern uint16_t dial_digit_save_head_ptr;  /* 94f4 */
extern uint8_t dial_digit_save_buf[0x34];  /* 94f6 */  /* saved copy of the digit buffer | dialed-number string */
extern uint8_t call_state;  /* 952a */  /* call-state byte; 0x0D compared in service_display_select | call-processing state (0 = idle) */
extern uint8_t call_line_rec_in_use;  /* 952b */  /* line-record table is in use */
extern uint8_t call_flags_952c;  /* 952c */  /* Batch2 roled, naming-fidelity */
extern uint8_t call_period_timer_armed;  /* 952d */  /* Batch2 roled, naming-fidelity */
extern uint8_t call_alt_digit_src[1];  /* 952e */
extern uint8_t card_digit_field_11[0xc];  /* 9533 */  /* 11-digit field (type 9) */
extern uint8_t dial_pack_flag_953f;  /* 953f */
extern uint8_t call_flags_9540;  /* 9540 */  /* bit6 = pending supervision [inferred] | bit0 = coin-box flag */
extern uint8_t card_slot_aux_byte;  /* 9541 */
extern uint8_t call_card_digits_out[0x18];  /* 9542 */  /* unpacked digits for the call layer */
extern uint8_t card_swipe_field_buf[0x14];  /* 955a */
extern uint8_t card_status_record_buf[0xa];  /* 956e */  /* 10-byte record built by card_rec_build_match_type */
extern uint8_t card_digits[0xa];  /* 9578 */  /* card number (RE) */
extern uint8_t dial_pack_state_9582;  /* 9582 */  /* 1 = bad swipe, 2 = good swipe (mode2 flag) | 2 = coin/line "type 2" condition */
extern uint8_t line_sub;  /* 9583 */  /* 9 = special line sub-type (coin refused path) | issuer/type class of the swiped card */
extern uint16_t swipe_track2_pack_word;  /* 9584 */
extern uint8_t dial_pack_flags_9586;  /* 9586 */  /* per-type flag byte (copied from table +7) | bit2/bit3 gate rating & route paths */
extern uint8_t call_input_wait_flag;  /* 9587 */
extern uint8_t swipe_active_flag;  /* 9588 */
extern uint8_t call_card_charge_substate;  /* 9589 */
extern union swipe_dma_phys_addr_acc_u { uint32_t v; struct { uint8_t raw_0[1]; uint8_t swipe_dma_cbr_lo_shifted; uint8_t swipe_dma_cbr_hi_shifted; uint8_t raw_3[1]; } m; } swipe_dma_phys_addr_acc;  /* 958a */  /* physical-address accumulator for the DMA setup */
extern union swipe_expiry_u { uint16_t w; struct { uint8_t lo, swipe_session_rec_byte_a; } b; } swipe_expiry_word;  /* 958e */  /* 9590 / 958e decoded expiry words (yy<<8|mm) */
extern union card_bin_9590_u { uint16_t w; struct { uint8_t lo, swipe_session_rec_byte_b; } b; uint8_t raw[2]; } card_bin_9590;  /* 9590 */  /* / 958e decoded expiry words (yy<<8|mm) */
extern uint8_t card_trailing_digits_4[4];  /* 9592 */  /* 4 trailing digits (e.g. last-4 / PIN offset) */
extern uint8_t ram_u8_9596;  /* 9596 */
extern union rx_9597_state_u { uint16_t w; struct { uint8_t lo, hi; } b; } rx_9597_state;  /* 9597 */  /* 0 / 0x11 / 0x19 capture-profile selector */
extern uint8_t swipe_rx_enable;  /* 959a */  /* 1 = receiver armed */
extern uint8_t swipe_rx_status_code;  /* 959b */
extern uint8_t swipe_char_buf[0x28];  /* 959c */  /* decoded 5-bit chars (4 data + parity) */
extern uint8_t swipe_sample_buf[0xff];  /* 95ec */  /* DMA destination: 1 sample per byte (bit0) */
extern uint8_t *swipe_char_wr_ptr;  /* 96eb */  /* cursor into swipe_char_buf */
extern uint8_t *swipe_sample_rd_ptr;  /* 96ed */  /* cursor into swipe_sample_buf */
extern uint8_t swipe_same_count_agree;  /* 96ef */  /* consecutive "same count" counter (max 4) */
extern uint8_t swipe_char_buf_fresh_flag;  /* 96f0 */  /* 1 = char buffer was cleared (nothing decoded yet) */
extern uint8_t swipe_rx_event_class;  /* 96f1 */  /* last classified event code (1,2,3,4,5,6,0x10) */
extern uint8_t swipe_dma_prev_count;  /* 96f2 */  /* previous DMA remaining-count reading */
extern uint8_t swipe_rx_dir_mode;  /* 96f3 */  /* 1 = forward capture, 3 = reverse/read-out mode */
extern uint8_t swipe_validate_flag_a;  /* 96f4 */  /* 96f5 ES retry count, 96f4, 96f8 validate flags */
extern uint8_t swipe_es_retry_count;  /* 96f5 */  /* ES retry count, 96f4, 96f8 validate flags */
extern uint8_t swipe_rx_es_idx;  /* 96f6 */  /* 1-based index of end sentinel (0x1F) */
extern uint8_t swipe_rx_fs_idx;  /* 96f7 */  /* 1-based index of field separator (0x0D) / end */
extern uint8_t swipe_rx_validate_flags;  /* 96f8 */  /* 96f5 ES retry count, 96f4, 96f8 validate flags */
extern uint8_t swipe_event_count;  /* 96f9 */  /* event counter */
extern uint8_t swipe_rx_err_bits;  /* 96fa */  /* decode error bits: 1 parity,2 LRC,4 bad SS/char,8 length,0x10 latched,0x20 field */
extern uint8_t card_cmd_enable_flag;  /* 96fb */  /* decoded port-0x40 status bits (see swipe_sensors_read) | periph status bit2 (decoded by far_b30_60ea) */
extern uint8_t swipe_sensor_p40b1;  /* 96fc */  /* decoded port-0x40 status bits (see swipe_sensors_read) */
extern uint8_t swipe_sensor_any;  /* 96fd */  /* decoded port-0x40 status bits (see swipe_sensors_read) */
extern uint8_t ram_96fe;  /* 96fe */
extern uint8_t swipe_rx_enable_alt;  /* 96ff */
extern union line_current_loss_cnt_u { uint16_t w; struct { uint8_t lo, hi; } b; } line_current_loss_cnt;  /* 9701 */
extern uint8_t line_current_loss_tick_count;  /* 9703 */
extern uint8_t card_async_event_flag;  /* 9704 */
extern uint8_t svc_fault_clear_due;  /* 9705 */  /* zeroed when event 0x198 clears (meaning unknown) */
extern uint8_t service_msg_code;  /* 9706 */
extern uint8_t service_msg_prev_code;  /* 9707 */
extern uint8_t service_limited_flag;  /* 9708 */
extern uint8_t terminal_status_phase;  /* 9709 */
extern uint8_t boot_stage_flags;  /* 970a */
extern uint8_t ncc_busy_flag_970b;  /* 970b */
extern struct config_rec config_image;  /* 970c */  /* the 156-byte provisioning image (include/config_type.h) */
extern uint8_t ncc_tx_pending_flag;  /* 97a8 */
extern union tariff_blk1_view tariff_blk1;  /* 97a9 */
extern uint8_t rate_last_adj_a;  /* 97c2 */
extern uint8_t rate_last_adj_b;  /* 97c3 */
extern uint8_t rate_last_adj_mode;  /* 97c4 */
extern union tariff_blk2_view tariff_blk2;  /* 97c5 */  /* tariff block 2 (19 B); bank_54 views it as m54_s19 / m54_s9, bank_1b as tar_blk / tar9_wtail */
extern uint8_t rate_adjust_flags;  /* 97d8 */
extern union rate_elt_cur_view rate_elt_cur;  /* 97d9 */
extern union b_97e2_u { uint16_t w; struct { uint8_t lo, tariff_cmd_flags_byte; } b; } tariff_cmd_code_cur;  /* 97e2 */
extern uint8_t tariff_flag_bits_97e4[1];  /* 97e4 */
extern struct rec9 tariff_rec_cur;  /* 97e5 */
extern union tariff_rec_read_view tariff_rec_read;  /* 97ee */
extern struct tariff_step_work_blk_s tariff_step_work_blk;  /* 97f7 */
extern uint8_t call_timing_block[1];  /* 9805 */
extern uint16_t call_timing_word_a;  /* 9806 */
extern uint16_t call_timing_word_b;  /* 9808 */
extern uint16_t rate_midcall_word_a;  /* 980a */
extern uint16_t rate_midcall_work_word;  /* 9811 */
extern struct tar_ctx tariff_ctx;  /* 9813 */  /* tariff context (12 B) */
extern uint16_t rate_midcall_word_981f;  /* 981f */
extern uint8_t tariff_mode;  /* 9821 */
extern uint16_t rate_midcall_word_9822;  /* 9822 */
extern uint16_t call_tariff_rate_amount;  /* 9824 */
extern uint16_t rate_midcall_word_9826;  /* 9826 */
extern uint8_t call_tariff_prime_flag;  /* 9828 */
extern uint16_t call_msg_offset_unaligned;  /* 9829 */  /* (unaligned word) */
extern uint16_t msg_w_982b;  /* 982b */
extern uint16_t rate_midcall_word_982d;  /* 982d */
extern uint8_t tariff_load_state;  /* 982f */
extern uint8_t stats_block_tail_7b[7];  /* 9830 */
extern union stats_blk_ptr_view stats_blk_ptr;  /* 9837 */
extern uint16_t stats_backup_commit_seq;  /* 9839 */
extern uint8_t stats_block_dirty_flags;  /* 983b */
extern uint8_t cdr_pending_flags_983c;  /* 983c */
extern uint8_t craft_session_active;  /* 983d */  /* call/mode selector (1 = card?) [unresolved] | =1 enables the "latch" block in update */
extern uint8_t config_sel_changed_flag;  /* 983e */
extern uint8_t config_sel_msg_current;  /* 983f */
extern uint8_t dla_handoff_flags;  /* 9840 */  /* bit1 = dial session active */
extern union craft_status_bytes_u craft_status_bytes;  /* 9841 */  /* per-priority pending request bytes (bit7 = in progress, low 7 = id) */
extern uint8_t timer_hw_input_sense_level;  /* 9849 */
extern uint8_t hw_input3_sense_level;  /* 984a */
extern uint8_t call_charge_commit_state;  /* 984b */
extern uint8_t stats_commit_state;  /* 984c */  /* cleared when > 4 */
extern uint8_t ncc_retry_index;  /* 984d */
extern uint16_t cdr_seq_counter;  /* 984e */  /* last TCDR sequence number */
extern union term_fault_word_a_u { uint16_t w; struct { uint8_t lo, craft_oos_flags; } b; } term_fault_word_a;  /* 9850 */
extern union term_fault_word_b_u { uint16_t w; struct { uint8_t lo, craft_change_flags; } b; } term_fault_word_b;  /* 9852 */  /* maintenance/status latches | low byte */
extern union ui_cardslot_flags_u { uint16_t w; struct { uint8_t lo, ncc_call_req_flags; } b; } ui_cardslot_flags;  /* 9854 */  /* low byte (declared u16 in boot.c; only the low byte is tested here) | bank_3c accesses it 8-bit (ld a,(9854); and 0dfh); matches bank_3c.c */
extern uint8_t terminal_status_shadow;  /* 9856 */
extern uint8_t terminal_status;  /* 9857 */  /* bit7: fault event 23 (RAM defective) sticky latch; guards the non-config branches | 0x80 = fault event 23 (RAM defective, public Nortel alarm table) */
extern union ncc_dla_state_flags_u { uint16_t w; struct { uint8_t lo, craft_call_mode_flags; } b; uint8_t term_aux_a; } ncc_dla_state_flags;  /* 9858 */  /* status bits: 1 = reset-cause seen, 2 = record fault noted | bit2 cleared by type 0x33; bits5/6 = alarm/maint hold */
extern uint8_t call_phase;  /* 985a */  /* 1/3/0x10 line/link kind (0x10 = coin-seen marker) | 2 or 3 = a mode in which keys go to task 0x1a */
extern uint8_t ui_mode_phase_request;  /* 985b */
extern uint8_t call_mode_flags_985c;  /* 985c */
extern uint8_t table_entry_scratch_20[0x14];  /* 985d */
extern uint8_t ncc_provision_flags;  /* 9871 */
extern union ram_9872_u { uint32_t l; struct { uint16_t lo, hi; } w; } prov_checksum_shadow;  /* 9872 */
extern uint8_t ram_u8_9876;  /* 9876 */
extern uint8_t ram_u8_9877;  /* 9877 */
extern uint8_t tone_param_9878;  /* 9878 */
extern uint8_t provision_param_9879;  /* 9879 */
extern uint16_t craft_install_clear_987a;  /* 987a */
extern uint8_t ncc_rec_tab_b_cursor;  /* 987c */
extern uint8_t call_input_flag_987d;  /* 987d */
extern uint8_t call_input_mode;  /* 987e */  /* 1 or 2 suppresses a leading 'a' */
extern int32_t cardslot_time_rounded;  /* 987f */
extern uint8_t call_card_digits_snapshot[0xb];  /* 9883 */
extern uint8_t cdr_record_snapshot[2];  /* 988e */
extern uint8_t call_dial_digits_snapshot[0xb];  /* 9890 */
extern uint8_t call_card_digits_backup[0x14];  /* 989b */
extern uint8_t call_snapshot_aux_buf[0x19];  /* 98af */
extern uint8_t cdr_flags_98c8;  /* 98c8 */
extern uint8_t cdr_pending_flag_991f;  /* 991f */
extern uint8_t ncc_slot_table[];  /* 9920 */
extern union cdr_list_ring_view cdr_list_ring;  /* 9aa0 */  /* CDR list ring (id 0x35) */
extern uint8_t ring_rec_pending_class38[0x18];  /* 9ab8 */
extern uint8_t ring_rec_pending_class25[0x18];  /* 9ad0 */
extern union ncc_alarm_queue_view ncc_alarm_queue;  /* 9ae8 */
extern union ncc_maint_queue_view ncc_maint_queue;  /* 9b00 */
extern uint8_t ring_rec_index_image[0x18];  /* 9b18 */
extern union table_ack_ring_view table_ack_ring;  /* 9b30 */  /* table-update-ack ring */
extern uint8_t ring_big_buf[0x3c9];  /* 9b48 */
extern uint8_t tariff_cmd_table_buf[0x198];  /* 9f11 */

/* ===== 0xA000-0xAFFF  rate/config tables, ledger, line records ===== */
extern uint8_t call_input_mode_src;  /* a0a9 */
extern uint8_t ram_u8_a0c3[];  /* a0c3 */
extern uint8_t ram_u8_a0c5[];  /* a0c5 */
extern uint8_t msg_record_bytes_a0c6[1];  /* a0c6 */
extern union rate_triple_0_u rate_triple_0;  /* a0cf */
extern uint8_t rate_triple_1[3];  /* a0d2 */
extern uint8_t rate_triple_2[3];  /* a0d5 */
extern union rec33_table_view rec33_table;  /* a0d8 */  /* 33 call-class records of 0x21 bytes (i < 0x21 loops; ends a519, next cell a527) */
extern int16_t charge_increment_table[0x10];  /* a527 */
extern uint16_t stats_count_increment_table[0x10];  /* a547 */
extern uint8_t coin_unit_flags_tab[0x10];  /* a567 */
extern uint16_t provision_percent_a577;  /* a577 */
extern uint16_t stats_counter_limit;  /* a579 */
extern uint16_t stats_blk_count_limit;  /* a57b */
extern int32_t stats_blk_total_limit;  /* a57d */
extern uint16_t call_rate_threshold;  /* a583 */
extern uint8_t call_dial_match_flags;  /* a593 */
extern uint8_t dial_send_key_code;  /* a594 */
extern uint8_t call_state_fill_byte;  /* a595 */
extern uint16_t dialstr_task_timeout;  /* a596 */
extern uint16_t dial_length_limit_a598;  /* a598 */
extern uint8_t call_mode_value_tbl[6];  /* a59a */
extern uint8_t call_commit_flag;  /* a5a0 */
extern uint8_t call_type_gate_flag;  /* a5a1 */
extern uint8_t call_mode_flag_a5a2;  /* a5a2 */  /* distinguishes call type 6 variants */
extern uint8_t tariff_load_flags;  /* a5b2 */
extern union route_entry_pool_u route_entry_pool;  /* a5b3 */  /* entry = pool + index (index is a BYTE OFFSET) | route-entry pool (see layout above) */
extern uint8_t access_code_stored[4];  /* a85f */  /* 4-byte packed-BCD craft access code (default "2727378" = official INSTSV default, used when no assigned code in memory / */
extern uint8_t dial_select_flags;  /* a868 */  /* option bits 0x10/0x20/0x40 = which prefix to prepend | option bits (bit0 selects the prefix variant) */
extern uint8_t ncc_cfg_asci1_tx_param;  /* a869 */
extern uint8_t ncc_cfg_param;  /* a86a */
extern uint8_t dla_handoff_limit_a86b;  /* a86b */
extern uint16_t hw_input2_timer_ticks;  /* a86d */
extern uint8_t dial_prefix_a_packed[4];  /* a86f */  /* ram tables of packed prefix digits */
extern uint8_t dial_prefix_b_packed[4];  /* a873 */  /* ram tables of packed prefix digits */
extern uint8_t dial_prefix_c_packed[4];  /* a877 */  /* ram tables of packed prefix digits */
extern uint16_t ui_msg_0f_timeout;  /* a887 */
extern uint16_t ui_secondary_slot_timeout;  /* a889 */
extern uint16_t ui_menu_timeout_ticks;  /* a88b */  /* configured menu timeout (ticks), floor 200 | timeout (ticks) used in states 3/4 */
extern uint16_t ui_slot_task_arg_a88d;  /* a88d */
extern uint16_t ui_task14_arg_a88f;  /* a88f */
extern uint16_t ui_menu_timeout_b_ticks;  /* a891 */  /* timeout (ticks) for the CF_EV_TMO_B timer */
extern uint16_t call_setup_timeout;  /* a893 */
extern uint16_t aux_dev_threshold_a_cfg;  /* a895 */
extern uint16_t ui_input_timeout_ticks;  /* a899 */
extern uint16_t service_msg_language_timeout;  /* a89b */
extern uint16_t ui_task_flags_arg;  /* a89d */
extern uint16_t ui_call_screen_task_flags_a;  /* a89f */
extern uint8_t ui_tick_step_limit;  /* a8a1 */  /* step limit */
extern uint16_t ui_call_screen_task_flags_b;  /* a8a2 */
extern uint16_t call_alt_dial_ticks_a;  /* a8a6 */
extern uint16_t ui_call_screen_task_flags_c;  /* a8a8 */
extern uint16_t call_setup_task9_timeout_a;  /* a8aa */
extern uint16_t task1c_flags_arg;  /* a8ac */
extern uint16_t ui_call_screen_word_src_a;  /* a8ae */
extern uint16_t ui_call_screen_word_src_b;  /* a8b0 */
extern int16_t prompt_threshold_hi_a8b2;  /* a8b2 */
extern int16_t prompt_threshold_a8b4;  /* a8b4 */
extern uint16_t call_alt_dial_ticks_b;  /* a8b6 */
extern uint16_t call_task9_timeout_b;  /* a8b8 */  /* a8c0 / a8ba / a8b8: timeouts passed to task_set_flags(9,..) */
extern uint16_t call_task9_timeout_c;  /* a8ba */  /* a8c0 / a8ba / a8b8: timeouts passed to task_set_flags(9,..) */
extern uint16_t rate_msg_task_arg_a8bc;  /* a8bc */
extern uint16_t call_task9_timeout_d;  /* a8c0 */  /* / a8ba / a8b8: timeouts passed to task_set_flags(9,..) */
extern uint16_t call_task9_default_timeout;  /* a8c2 */  /* default timer value */
extern uint16_t call_aux_task10_arg;  /* a8c4 */
extern uint16_t aux_dev_threshold_b_cfg;  /* a8c6 */
extern uint16_t call_tone_step_delay_c8;  /* a8c8 */
extern uint8_t rate_msg_entries[];  /* a8ce */
extern uint8_t rate_msg_start_cond_a8d2;  /* a8d2 */
extern uint8_t rate_msg_start_cond_a9c2;  /* a9c2 */
extern uint8_t menu_gate_crc_in_b;  /* aaaf */
extern uint8_t menu_gate_crc_in_a;  /* aab1 */
extern uint8_t menu_gate_cfg_block_cmd;  /* aab2 */
extern uint8_t call_event_seq_limit;  /* aab4 */
extern uint8_t dial_pack_flags_aab5;  /* aab5 */
extern uint8_t dial_option_flags_aab6;  /* aab6 */  /* bit5 = free/special-rate override */
extern uint8_t aab7_mode;  /* aab7 */  /* 0..3 selector read by dtmf_sess_reset_state */
extern uint8_t call_cfg_flag_aab8;  /* aab8 */
extern uint8_t call_dial_flags_aab9;  /* aab9 */  /* bit6 selects the UI-vs-rating end action | (bit0 gates one hard-fault input) */
extern uint8_t call_task26_timer_units;  /* aaba */
extern uint8_t config_sel_byte_lo_aabb;  /* aabb */
extern uint8_t config_sel_byte_hi_aabc;  /* aabc */
extern uint8_t config_sel_aabd;  /* aabd */
extern uint8_t call_mode_flags_aabe;  /* aabe */
extern uint8_t call_charge_tick_limit;  /* aabf */
extern uint8_t dial_class_entry_type3;  /* aac1 */
extern uint8_t dial_class_entry_type4;  /* aac2 */
extern uint8_t rate_msg_option_flags;  /* aac7 */
extern uint8_t coin_escrow_cfg_bits;  /* aac8 */
extern uint8_t ui_call_screen_flags;  /* aac9 */
extern union ledger_aaca_u { uint16_t w; struct { uint8_t lo, hi; } b; struct { uint8_t raw_0; union ledger_aacb_u { uint16_t w; struct { uint8_t lo, hi; } b; } ledger_aacb; } v1; } ledger_aaca;  /* aaca */
extern uint8_t prompt_option_flags_aacd;  /* aacd */
extern uint16_t call_prompt_timer_value;  /* aace */
extern uint16_t periph_txq_frame_checksum_word;  /* aad0 */
extern uint8_t call_phase_flags_aad3;  /* aad3 */
extern uint8_t call_event_cnt_limit;  /* aad4 */
extern uint8_t call_tone_step_arg_aad5;  /* aad5 */
extern uint16_t call_dispatch_timer_ticks_a;  /* aad6 */
extern uint16_t call_dispatch_timer_ticks_b;  /* aad8 */
extern uint8_t ncc_tx_gate_enable_cfg;  /* aada */  /* flags gating the append (meaning unknown) */
extern uint8_t line_call_step_retry_limit;  /* aadb */  /* configured failure limit (0 = off) */
extern uint8_t dial_flag_interval_cfg;  /* aadc */
extern uint8_t ncc_call_event_limit_a;  /* aadd */
extern uint8_t ncc_call_event_limit_b;  /* aade */
extern uint8_t call_event_flags;  /* aadf */
extern uint8_t dial_number_len_param_b;  /* aae0 */
extern uint8_t dial_class_entry_type2;  /* aae1 */
extern uint8_t call_alloc_suppress_flags;  /* aae2 */
extern uint8_t dial_number_len_param_a;  /* aae3 */
extern uint8_t latch_limit_aae4;  /* aae4 */
extern uint8_t latch_limit_aae5;  /* aae5 */
extern uint8_t dial_class_entry_default;  /* aae6 */
extern uint8_t periph_txq_option_flags;  /* aae7 */
extern uint16_t card_task27_arg_a;  /* aae8 */
extern uint16_t card_task27_arg_b;  /* aaea */
extern uint16_t card_async_timeout_c;  /* aaec */
extern uint16_t card_async_timeout_d;  /* aaee */
extern uint16_t card_async_timeout_e;  /* aaf0 */
extern uint16_t line_current_loss_limit;  /* aaf2 */
extern uint8_t call_tone_step_hold_a;  /* aaf4 */
extern uint8_t call_tone_step_delay_f5;  /* aaf5 */
extern uint8_t call_tone_step_offset_f6;  /* aaf6 */
extern uint8_t call_tone_step_delay_f7;  /* aaf7 */
extern uint8_t call_tone_step_hold_b;  /* aaf8 */
extern union line_records_view line_records;  /* aafd */  /* line record table, rows of 0x39 up to node_acc2_unused at acc2 (typed views per TU: line_records_rows / _aafd / _rec39 ...) */
extern uint16_t node_acc2_unused;  /* acc2 */
extern uint8_t key_tab_ad3b[][8];  /* ad3b */  /* 8-byte key slots */
extern uint8_t rate_class_bitfield_tbl[0x10];  /* ad7b */
extern m54_s8 rate_tbl_ad8b[10];  /* ad8b */  /* rate table rows (8 B), indexed by class-1 */
extern uint16_t card_type_nibble_tbl[0x22];  /* addb */  /* 2-byte entries */

/* ===== 0xB000-0xBFFF  records, CDR/call staging, stats, task table ===== */
extern union card_type_tbl_view card_type_tbl;  /* ae1f */  /* RAM issuer table (NCC-provisioned), 0x24-byte entries */
extern uint8_t plk_tail_flags;  /* b29f */
extern uint8_t ram_u8_b2a0[];  /* b2a0 */
extern uint8_t ram_u8_b2a2[];  /* b2a2 */
extern union craft_tel_number_rec_u craft_tel_number_rec;  /* b2a3 */
extern uint8_t craft_ncc_num1_head[];  /* b2a8 */
extern uint8_t craft_ncc_num1_tail[];  /* b2ae */
extern uint8_t craft_ncc_num2_head[];  /* b2b2 */
extern uint8_t craft_ncc_num2_tail[];  /* b2b8 */
extern uint32_t plk_tail_result_dword;  /* b2bc */
extern union rec_b2d2_hdr_u { uint16_t w; uint8_t *p; } rec_b2d2_hdr;  /* b2d2 */  /* diag-counter checksum byte pointer; 0 = diagnostics off [inferred] */
extern union call_stats_record_ptr_u { uint16_t w; uint8_t *p; } call_stats_record_ptr;  /* b2d4 */  /* scheduler-snapshot enable/arg; 0 = off */
extern union rec_b2d6_hdr_u { uint16_t w; uint8_t *p; } rec_b2d6_hdr;  /* b2d6 */
extern union rec_b2d8_hdr_u { uint16_t w; uint8_t *p; } rec_b2d8_hdr;  /* b2d8 */
extern uint8_t index_image_valid;  /* b2da */
extern uint8_t startup_rec_b2db_buf[0x64];  /* b2db */
extern union call_stats_record_buf_u call_stats_record_buf;  /* b33f */
extern struct cdr_open_record_buf_s cdr_open_record_buf;  /* b391 */
extern union cdr_call_record_buf_u cdr_call_record_buf;  /* b3cc */  /* checksum + 0x36 TCDR + 4 spare bytes */
extern uint8_t periph_crc16_result[2];  /* b408 */  /* /b409: crc16 result */
extern union ncc_record_b40a_base_u ncc_record_b40a_base;  /* b40a */  /* data CRC'd by the init handshake */
extern uint16_t cfg_ram_init_magic;  /* b426 */  /* 0xa55a = config RAM initialised */
extern uint8_t ncc_session_tx_flag;  /* b428 */
extern uint8_t cfg_ram_block[0x60];  /* b429 */
extern uint8_t call_rec_pub_const_3f;  /* b489 */
extern uint8_t call_rec_pub_tmp_byte;  /* b48a */
extern uint8_t call_rec_pub_flag_bit1;  /* b48b */
extern union call_rec_dial_digits_u call_rec_dial_digits;  /* b48c */
extern uint8_t call_rec_pub_date6[6];  /* b496 */
extern uint8_t call_rec_pub_route_index;  /* b49c */
extern uint8_t call_mode_param_b49d[1];  /* b49d */  /* current mode/phase high-nibble image */
extern uint8_t opt0_latched_flag;  /* b49e */  /* latched when the provisioning option flag0 test passes (set by opt0_latched_set_if_on) */
extern uint8_t call_rec_pub_flags;  /* b49f */
extern uint8_t ncc_session_flag_b4a2;  /* b4a2 */
extern uint8_t ncc_req11_timestamp[];  /* b4a3 */
extern uint8_t ncc_call_reason_code_copy;  /* b4a7 */
extern uint8_t ncc_tx_slot_sel;  /* b4a8 */
extern uint8_t ncc_session_flag_b4a9;  /* b4a9 */
extern uint8_t ncc_req10_timestamp[];  /* b4aa */
extern struct boot_state_tab_copy_b_s boot_state_tab_copy_b;  /* b4b0 */
extern union ncc_input_status_rec_u ncc_input_status_rec;  /* b4bb */
extern struct boot_state_tab_copy_c_s boot_state_tab_copy_c;  /* b4c6 */
extern struct boot_state_tab_master_s boot_state_tab_master;  /* b4d1 */
extern uint8_t ncc_call_req_pending_flag;  /* b4df */
extern uint8_t call_setup_sel_index;  /* b4e0 */
extern uint8_t auth_stage[8];  /* b4e1 */  /* auth code staging (RE) */
extern uint8_t ram_u8_b4f7;  /* b4f7 */
extern uint8_t cdr_accum_state_flags;  /* b4f8 */
extern union dial_digits_u dial_digits;  /* b4f9 */  /* dialed number, packed BCD, 0xEE-filled when unused */
extern uint8_t cdr_call_record_byte;  /* b503 */
extern uint8_t cdr_card_digits_rec[0xa];  /* b504 */
extern uint8_t cdr_card_const_rec[2];  /* b50e */
extern union cdr_card_bin_rec_u cdr_card_bin_rec;  /* b510 */
extern union cdr_card_digits2_rec_u cdr_card_digits2_rec;  /* b514 */
extern union cdr_pin_digits_rec_u cdr_pin_digits_rec;  /* b518 */
extern uint8_t cdr_call_mode_code;  /* b51a */
extern uint8_t cdr_card_slot_aux_byte;  /* b51b */
extern uint16_t call_charge_seq_counter;  /* b51c */
extern uint8_t call_record_snapshot_buf[0x17];  /* b52b */
extern uint8_t timer_event_flags;  /* b542 */  /* bit7 = suppress deadline timer */
extern uint32_t provision_table_value_b543;  /* b543 */
extern struct rent *audit_rec_cursor;  /* b547 */
extern uint8_t dl_settings_byte_b54d;  /* b54d */
extern uint8_t dl_schedule_base_time[];  /* b54e */
extern uint8_t dl_misc_fields_buf[];  /* b554 */
extern uint8_t dl_misc_byte_b55e;  /* b55e */
extern uint8_t dl_settings_field_b55f[7];  /* b55f */
extern uint8_t dl_settings_field_b566[6];  /* b566 */
extern uint8_t hook_count_limit_b56c;  /* b56c */
extern uint8_t dl_misc_pair_buf[];  /* b56d */
extern uint8_t dl_misc_word_b56f;  /* b56f */
extern uint8_t dl_settings_field_b570[0x20];  /* b570 */
extern uint8_t dl_settings_field_b590[0x20];  /* b590 */
extern uint8_t desc_sweep_enable;  /* b5b0 */  /* bit 7 gates the sweep [inferred] */
extern uint32_t trn_amount_a;  /* b5b7 */  /* amount added by the mode-1 ("TRN") accumulate */
extern uint16_t stat_counter_tab[0xe];  /* b5ff */  /* 14 u16 counters */
extern uint16_t desc_sweep_period;  /* b63b */  /* re-arm argument for task 0x32 */
extern uint32_t desc_expire_ticks;  /* b63d */  /* /b63f expiry threshold [inferred] */
extern uint8_t desc_sweep_batch;  /* b641 */  /* slots examined per sweep run */
extern uint8_t uart1_asci_hook_arg_a;  /* b642 */
extern uint8_t uart1_asci_hook_arg_b;  /* b643 */
extern uint8_t pchan_endpoint_cmd_ctx_p1[0x24];  /* b644 */
extern uint16_t pchan_endpoint_cmd_ctx_p2;  /* b668 */
extern struct t3_b42 g_b66a;  /* b66a */
extern struct t3_b42 g_b66d;  /* b66d */
extern uint8_t pchan_a_session_limit_a;  /* b670 */
extern uint8_t pchan_a_session_limit_b;  /* b671 */
extern uint16_t pchan_a_window_max;  /* b672 */
extern uint8_t pchan_a_window_divisor_a;  /* b674 */
extern uint8_t pchan_a_window_divisor_b;  /* b675 */
extern uint16_t pchan_a_task_evt_flags_1;  /* b676 */
extern uint16_t pchan_a_task_evt_flags_2;  /* b678 */
extern uint16_t pchan_a_task_evt_flags_3;  /* b67a */
extern uint16_t pchan_a_task_evt_flags_4;  /* b67c */
extern uint8_t pchan_b_rx_count_max;  /* b67e */
extern uint8_t pchan_b_rx_count_max_alt;  /* b67f */
extern uint8_t b_data_timeout;  /* b680 */  /* deadline constant used by pchan_b_open_request */
extern uint16_t pchan_b_tx_evt_flags;  /* b682 */
extern uint16_t pchan_b_rx_evt_flags_2;  /* b684 */
extern uint16_t pchan_b_rx_limit;  /* b686 */
extern uint16_t pchan_b_rx_evt_flags_4;  /* b688 */
extern uint16_t pchan_b_tx_threshold_a;  /* b68a */
extern uint16_t pchan_b_tx_threshold_b;  /* b68c */
extern uint16_t pchan_b_rx_threshold;  /* b68e */
extern uint8_t ncc_speed_flag;  /* b9a0 */  /* selects the timing set */
extern uint16_t cfg_task_evt_flags_1;  /* b9a1 */  /* / b9a3 config timer values (ticks) */
extern uint16_t cfg_task_evt_flags_2;  /* b9a3 */  /* b9a1 / b9a3 config timer values (ticks) */
extern uint16_t cfg_line_dial_evt_flags_a;  /* b9a5 */
extern uint16_t cfg_line_dial_evt_flags_b;  /* b9a7 */
extern uint16_t cfg_dtmf_evt_flags;  /* b9a9 */  /* config word, non-zero enables the 2-stage send */
extern uint16_t cfg_line_dial_evt_flags_c;  /* b9ad */
extern uint8_t slot_cfg_b9b1[][3];  /* b9b1 */  /* 3-byte config records indexed by c */
extern uint8_t line_call_status_flags_b9c0;  /* b9c0 */
extern uint8_t line_call_status_flags_2;  /* b9c1 */
extern uint8_t cfg_call_retry_limit;  /* b9c2 */  /* max retries */
extern uint16_t config_checksum_stored_1;  /* b9c3 */
extern uint16_t config_checksum_stored_2;  /* b9c5 */
extern uint8_t hook_count_flags_b9c7;  /* b9c7 */  /* bit0/2 = scheduled DL pending, bit1 = go acknowledged, bit3 = see x1-download-agent.md */
extern uint8_t ncc_record_b9c8_base;  /* b9c8 */
extern uint16_t ncc_queue_slot_match_word;  /* b9ca */  /* b9cf/b9ca: match keys for ncc_queue_slot_matches modes 0 and 4 */
extern uint8_t ncc_queue_slot_match_byte;  /* b9cd */  /* match key for mode 3 */
extern uint16_t ncc_queue_slot_match_word2;  /* b9cf */  /* /b9ca: match keys for ncc_queue_slot_matches modes 0 and 4 */
extern uint8_t ncc_msg_record_flag_buf[5];  /* b9d1 */  /* 5-byte field copied in for type 0x0a (RE) */
extern uint8_t ncc_cdr_pending_bits;  /* b9dc */
extern uint8_t ncc_ring_record_index;  /* b9dd */  /* round-robin index into the 12-entry index table (0..11) */
extern uint8_t ncc_call_idle_counter_b;  /* b9de */
extern uint8_t ncc_call_event_counter;  /* b9df */
extern uint8_t ncc_call_req_active_flag;  /* b9e0 */  /* Batch2 roled, naming-fidelity */
extern uint8_t ncc_tx_suppress_flag;  /* b9e1 */  /* flags gating the append (meaning unknown) | Batch2 roled, naming-fidelity */
extern uint16_t ncc_session_timeout_ticks;  /* b9e2 */
extern uint16_t ncc_provision_rec_len;  /* b9e4 */  /* running write cursor for the opcode-class record copy (0 = idle) */
extern uint8_t ncc_tx_build_flags;  /* b9e6 */  /* (session.c: ncc_ack_flags) */
extern uint8_t ncc_next_tx_type;  /* b9e7 */
extern uint8_t dla_handoff_pending_a;  /* b9e8 */  /* b? current tx record type (session.c) | see session.c */
extern uint8_t ncc_tx_record_loop_counter;  /* b9e9 */
extern uint8_t ncc_link_event_code;  /* b9ea */
extern uint16_t ncc_link_event_flags;  /* b9eb */
extern union dla_handoff_pending_b_u { uint16_t w; struct { uint8_t lo, modem_variant_flags; } b; } dla_handoff_pending_b;  /* b9ed */  /* (byte store here) */
extern uint8_t card_c3_shadow;  /* b9f1 */  /* port 0xc3 shadow */
extern uint8_t card_power_status_flags;  /* b9f2 */  /* card line output shadow (bit3 = RST/power line) | port 0xc2 shadow */
extern uint8_t card_bus_c1_shadow;  /* b9f3 */
extern uint8_t card_c0_shadow;  /* b9f4 */  /* port 0xc0 shadow */
extern uint8_t port63_out_shadow;  /* b9f5 */
extern uint8_t ctrl43_out_shadow;  /* b9f6 */  /* port 0x43 output shadow */
extern uint8_t eeprom_ctrl_shadow;  /* b9f7 */  /* port 0x42 control latch shadow | the 0x42 control-latch shadow */
extern uint8_t port41_out_shadow;  /* b9f8 */  /* shadow of the shared port 0x41 output latch (modem.c calls it port41_out_shadow) | output latches for 0x40 / 0x41 */
extern uint16_t terminal_cond_msg_id;  /* b9f9 */  /* Batch2 roled, naming-fidelity */
extern uint8_t craft_install_check_code;  /* b9fb */
extern uint8_t event_error_count;  /* b9fc */  /* (event.c: error_count) */
extern Tcb *cur_tcb;  /* b9fd */  /* the currently-running task's TCB */
extern uint16_t ctx_stack_ptr;  /* b9ff */  /* saved context stack pointer (scheduler_loop, asm only) */
extern uint8_t timer_table_base[];  /* ba09 */
extern Tcb task_table[0x36];  /* baea */  /* 54 task control blocks (24 B each, span baea..bffa) */
/* bb01  task_table[0].task_order : asm-only member (asm spells it _task_table+23) */
extern uint8_t rtc_epoch_convert_status;  /* bffa */
extern union rtc_date_time_bytes_u rtc_date_time_bytes;  /* bffb */  /* six binary date/time bytes (yy mm dd hh mi ss order [inferred]) | 6-byte timestamp copy of the RTC image at c001 */

/* ===== 0xC000-0xCFFF  kernel/ISR flags, UART1, descriptor pools, pchan, APDU ===== */
extern union dl_schedule_timer_arg_u { uint32_t l; int32_t sl; struct { uint16_t lo, hi; } w; } dl_schedule_timer_arg;  /* c001 */  /* n0_c001: running wall-clock epoch (RTC seconds) | live RTC words snapshotted into the frame */
extern union timer_now_u { uint32_t l; int32_t sl; struct { uint16_t lo, hi; } w; struct { uint8_t b0, b1, b2, b3; } b; uint8_t raw[4]; } timer_now;  /* c005 */  /* /c007: scheduler scratch words (written by the snapshot setup) | n0_c005: scratch result of the re-arm expiry */
extern evgrp0_t event_grp0;  /* c00b */  /* task event group of the current task: b.ctl_events = control events (bits 0..3), b.line_call_status_flags */
extern evgrp23_t event_grp23;  /* c00d */  /* queue/aux event bits: b.queue_events, b.menu_event_flags */
extern uint8_t task_event_handle_c00f;  /* c00f */
extern uint8_t track2_pack_hi_nibble[1];  /* c010 */
extern uint8_t track2_pack_lo_nibble;  /* c011 */
extern uint8_t call_charge_update_pending_flag;  /* c012 */
extern uint8_t call_display_toggle_flag;  /* c013 */
extern uint8_t tone_pulse_seen_flag;  /* c014 */
extern uint8_t tone_gap_ok_flag;  /* c015 */
extern uint8_t tone_gap_active_flag;  /* c016 */
extern uint8_t tone_step_reserved_flag_c017;  /* c017 */
extern uint8_t tone_prev_count_c018;  /* c018 */
extern uint8_t tone_gap_count_small;  /* c019 */
extern uint32_t tone_gap_count_a_u32;  /* c01a */
extern uint32_t tone_gap_count_b_u32;  /* c01e */
extern uint16_t tone_start_tick_c022;  /* c022 */
extern uint16_t tone_gap_start_tick_c024;  /* c024 */
extern uint16_t tone_pulse_elapsed_ticks;  /* c026 */
extern uint16_t tone_gap_elapsed_ticks;  /* c028 */
extern uint8_t periph_sub_state;  /* c02a */  /* sub-handshake result (0 = idle, 1 = started) | sub-handshake result */
extern uint8_t periph_handshake_retry_count;  /* c02b */  /* sub-handshake attempt counter ('D' does not count) */
extern uint8_t periph_link_mode;  /* c02c */  /* link mode 0..3 (3 = failed/recovering) [inferred] */
extern uint8_t periph_hw_busy_flag;  /* c02d */
extern uint8_t periph_xfer_outbound_flag;  /* c02e */  /* 1 = outbound transfer direction [inferred] */
extern uint16_t sram_integrity_magic;  /* c02f */
extern uint8_t terminal_cond;  /* c031 */  /* terminal condition / boot phase */
extern uint8_t crit_nest;  /* c032 */
extern union ring_flags_u { uint16_t w; struct { uint8_t lo, craft_error_flags; } b; } ring_flags;  /* c033 */  /* control flags (bit 0x20 of hi byte = error latched) | -- scheduler/system flag word (OR'd with progress) */
extern uint8_t ctx_nest_level;  /* c038 */  /* scheduler context nesting level (asm only) */
extern uint8_t isr_flag_c03c;  /* c03c */  /* uptime tick service flag (asm only) */
extern uint16_t os_tick;  /* c03d */  /* @ 0xC03D -- PRT0 timer ISR increments this | PRT0 tick counter */
extern uint32_t os_tick32;  /* c03f */  /* 32-bit tick extension (asm-only label) */
extern uint8_t sched_flags_c043;  /* c043 */  /* scheduler flags (asm only) */
extern uint8_t wdog_kick_flag;  /* c044 */  /* Batch1 roled singleton (naming-fidelity) */
extern uint8_t wdog_miss_count;  /* c045 */  /* Batch1 roled singleton (naming-fidelity) */
extern union nvram_time_window_ref_u { uint32_t l; struct { uint16_t lo, hi; } w; } nvram_time_window_ref;  /* c047 */
extern uint8_t craft_error_count_clear;  /* c04d */
extern uint8_t ncc_rec_tab_a_cursor;  /* c04f */
extern uint8_t vfd_bringup_stage;  /* c051 */
extern void (*asci1_rx_vec_c052)(void);  /* c052 */  /* indirect rx handler; jp (hl) target in the 6e98 trampoline [inferred rx] */
extern void (*asci1_tx_vec_c054)(void);  /* c054 */  /* indirect tx handler; jp (hl) target in the 6ebc trampoline [inferred tx] */
extern uint8_t uart1_ring_buf_c056[];  /* c056 */
extern uint8_t uart1_ring_buf_c06a[];  /* c06a */
extern uint16_t ram_word_c07e;  /* c07e */
extern uint16_t ram_word_c080;  /* c080 */
extern uint16_t ram_word_c086;  /* c086 */
extern uint16_t ram_word_c088;  /* c088 */
extern uint16_t ram_word_c08c;  /* c08c */
extern uint16_t ram_word_c08e;  /* c08e */
extern uint16_t asci1_hook_countdown;  /* c090 */  /* asci_hook_countdown_call: 16-bit countdown, jumps through ram_word_c08e at zero; ISR reloads its low byte from Xc09a */
extern uint8_t ram_byte_c092;  /* c092 */
extern uint8_t *tx_next;  /* c094 */
extern uint16_t tx_count;  /* c096 */  /* bytes left in this chunk */
extern uint8_t asci1_rx_err_latched;  /* c098 */  /* asci1_rx_isr_byte: latched copy of the accumulated ASCI1 error bits; >>4 is the 3rd arg of far_b00_751c */
extern uint8_t asci1_rx_err_acc;  /* c099 */  /* asci1_rx_isr_byte: ORs in stat&0x70 per received byte, latched to Xc098 and cleared on a record end */
extern uint8_t asci1_hook_reload;  /* c09a */  /* asci_hook_table_init stores its argument here; rx ISR copies it into the countdown low byte */
extern uint8_t rx_signalled;  /* c09b */
extern uint8_t rx_full;  /* c09c */
extern uint8_t rx_status;  /* c09d */  /* 0x10 = overflow/errors flagged */
extern union rx_wr_u { uint16_t w; uint8_t *p; } rx_wr;  /* c09e */  /* write cursor */
extern union rx_rd_u { uint16_t w; uint8_t *p; } rx_rd;  /* c0a0 */  /* read cursor */
extern uint8_t uart1_buf_base_ptr[0x100];  /* c0a2 */
extern uint8_t uart1_tx_buf_ptr[0x20];  /* c1ce */  /* -- 0x20-byte tx chunk staging */
extern uint8_t tx_chunk_len;  /* c1ee */  /* bytes in the current tx chunk */
extern uint32_t tx_ptr;  /* c1ef */
extern uint16_t tx_sent;  /* c1f3 */
extern uint16_t tx_remaining;  /* c1f5 */
extern uint8_t uart1_tx_busy;  /* c1f7 */
extern uint8_t uart1_open_cfg_c1f8;  /* c1f8 */
extern uint16_t uart1_open_cfg_c1f9;  /* c1f9 */
extern uint8_t uart1_open_cfg_c1fb;  /* c1fb */
extern uint16_t uart1_open_cfg_c1fc;  /* c1fc */
extern uint8_t uart1_open_cfg_param;  /* c1fe */
extern uint8_t uart1_open_flag_c1ff;  /* c1ff */
extern uint8_t uart1_open_options;  /* c200 */
extern uint16_t uart1_open_param_word0;  /* c201 */
extern uint16_t uart1_open_param_word1;  /* c203 */
extern struct b3 n0_c205;  /* c205 */
extern struct b3 n0_c208;  /* c208 */
extern uint8_t b4e_link_txq_base[];  /* c20b */
extern uint16_t hook_vec_ptr_2;  /* c20d */
extern uint16_t ram_u16_c20f;  /* c20f */
extern uint16_t ram_u16_c211;  /* c211 */
extern uint16_t hook_vec_ptr_3;  /* c213 */
extern uint16_t b4e_txq_write_ptr;  /* c215 */
extern uint16_t b4e_txq_read_ptr;  /* c217 */
extern uint16_t ram_u16_c219;  /* c219 */
extern uint16_t ram_u16_c21b;  /* c21b */
extern uint8_t ram_u8_c21d;  /* c21d */
extern uint8_t ram_u8_c21e;  /* c21e */
extern uint16_t ram_u16_c21f;  /* c21f */
extern uint16_t ram_u16_c221;  /* c221 */
extern uint16_t b4e_txq_pending_bytes;  /* c223 */
extern uint16_t ram_u16_c225;  /* c225 */
extern uint16_t ram_u16_c227;  /* c227 */
extern uint16_t hook_countdown;  /* c229 */  /* hook_countdown_call: 16-bit countdown, jumps through hook_vec_ptr_1 (c22b) at zero */
extern uint16_t hook_vec_ptr_1;  /* c22b */
extern uint16_t ram_u16_c22d;  /* c22d */
extern uint16_t ram_u16_c22f;  /* c22f */
extern uint16_t ram_u16_c231;  /* c231 */
extern uint16_t b4e_txq_write_mark;  /* c233 */
extern uint8_t ram_u8_c235;  /* c235 */
extern uint8_t ram_u8_c236;  /* c236 */
extern uint8_t b4e_state_c239;  /* c239 */
extern uint8_t ram_u8_c23a;  /* c23a */
extern uint8_t ram_u8_c23b;  /* c23b */
extern uint8_t ram_u8_c23c;  /* c23c */
extern uint8_t b4e_event_flag_c23d;  /* c23d */
extern uint8_t ram_u8_c23e;  /* c23e */
extern uint8_t ram_u8_c23f;  /* c23f */
extern uint8_t b4e_abort_pending_flag;  /* c240 */
extern uint8_t all_clear_pending;  /* c243 */  /* pending flag: the next function (bank_09:599e) tests it, posts * func_0x4930(0x63, 1, 0) and clears it. Role beyond that */
extern uint16_t tariff_code_word;  /* c244 */
extern uint8_t periph_retry_loop_count;  /* c246 */  /* retry-loop counter, saturates at 100 */
extern uint32_t call_charge_adjust_u32;  /* c247 */
extern uint8_t card_mult;  /* c24b */  /* unit multiplier {1,5,10,25} (mult_lut[(v&3)]) */
extern uint8_t des_key_c24c[][0x81];  /* c24c */  /* 0x81-byte DES key cache records, byte0 = ready */
extern uint8_t c654;  /* c654 */  /* bit0 = ... [inferred] */
extern uint8_t alt_digit_mode_flag;  /* c655 */
extern uint8_t alt_digit_timer_ticks;  /* c656 */  /* x10 = timer ticks */
extern uint8_t alt_digit_buf[4];  /* c657 */
extern uint8_t call_alt_digit_flag;  /* c65b */
extern uint8_t event_ring_next_slot;  /* c65c */  /* next event-ring slot, 0..99 */
extern uint8_t periph_msg_tx_accepted_flag;  /* c65d */  /* set to 1 after a frame is accepted for tx */
extern struct periph_msg_slot periph_msg_pool[2];  /* c65e */  /* peripheral message pool (PERIPH_MSG_SLOTS slots of 251 B) */
extern uint8_t card_active_family;  /* c854 */  /* 0x0f = none */
extern uint8_t trace_enabled;  /* c855 */
extern uint32_t trace_mark;  /* c856 */  /* saved cursor (set on route error) */
extern uint32_t trace_last;  /* c85a */  /* phys addr of last record */
extern uint32_t trace_start;  /* c85e */  /* phys addr of record 0 */
extern uint32_t trace_cursor;  /* c862 */  /* phys addr of next record */
extern uint16_t trace_idx;  /* c866 */  /* next record index */
extern uint8_t route_pending;  /* c868 */  /* a deferred message is waiting */
extern uint8_t *route_pending_msg;  /* c869 */
extern uint8_t route_cur;  /* c86b */  /* current endpoint, 0xf = none */
extern union route_pair_view route_pair;  /* c86c */  /* {a,b} per endpoint; {0xf,0xf} = unpaired */
extern uint8_t periph_reinit_active;  /* c88a */  /* 1 while periph_stack_reinit runs */
extern uint16_t desc_sweep_cursor;  /* c88b */  /* expire-sweep position */
extern uint8_t desc_cache_victim_rr;  /* c88d */  /* 0/1 round-robin eviction hint */
extern uint8_t b42_busy;  /* c88e */  /* 1 while a "cursor" wrapper runs (offsets come from desc.cursor) | bank_42 busy flag (cleared at init) */
extern uint8_t desc_pool_lock;  /* c88f */  /* nonzero = pool locked (gate fails) */
extern uint8_t bufchain_scratch_buf[];  /* c890 */
extern union class_rec4_view class_rec4;  /* c8f4 */  /* per-owner 4-byte record, template 5f85 */
extern union class_rec2_view class_rec2;  /* c944 */  /* per-owner 2-byte record, template 5f83 */
extern uint16_t desc_free_low_water;  /* c96c */  /* minimum free count seen */
extern uint16_t desc_free_count;  /* c96e */  /* free descriptors left */
extern struct desc_pool_table_s desc_pool_table;  /* c970 */  /* free-id ring head/tail (init 100,100) */
extern uint8_t desc_tag_counter;  /* cb02 */  /* last allocation tag | rolling tag */
extern uint16_t b42_reply_ptr;  /* cb03 */
extern uint8_t b42_busy2;  /* cb05 */
extern uint8_t b42_in_handler;  /* cb06 */  /* re-entrancy flag */
extern union b42_sess_view b42_sess;  /* cb07 */  /* bank_42 session block (view struct b42_sess_t = b42_sess_cb07) */
extern a_rx_stash_t a_rxbuf;  /* cb0e */  /* hex-header stash: buf[0x15] + a_rxcount + a_can_run */
extern pchan_outq_t a_outq4;  /* cb25 */  /* queue 4 outbound, deliver = thunk 45:5028 */
extern pchan_outq_t a_outq3;  /* cb2a */  /* queue 3 outbound, deliver = thunk 45:5012 */
extern pchan_inq_t a_dataq_in;  /* cb2f */  /* queue 4 inbound (raw wire bytes), evmask 0x10 */
extern pchan_inq_t a_cmdq_in;  /* cb35 */  /* queue 3 inbound (opcodes f7/f8/f9), evmask 8 */
extern a_sess_blk_t a_session_blk;  /* cb3b */
extern union pchan_a_view pchan_a;  /* cb5d */  /* channel A session record (drivers/pchan_state.h); close_code_a..retry_count = cb5e..cb62 */
extern uint8_t b_rx_state;  /* cb63 */  /* 0 hunt / 1 data / 2 BCC / (else logs 0x1e) */
extern uint8_t b_rx_count;  /* cb64 */  /* raw wire bytes accumulated (limit <=0xfd; asm: incl. escape prefixes) */
extern uint8_t b_esc_pending;  /* cb65 */  /* unescape delay-line holds a byte */
extern uint8_t b_esc_byte;  /* cb66 */
extern uint8_t b_term;  /* cb67 */  /* terminator seen (0x17 / 0x03 / 0x04) */
extern uint8_t b_bcc;  /* cb68 */  /* running XOR checksum */
extern uint8_t b_rx_err;  /* cb69 */  /* frame error flag */
extern union bufh_view b_frame_h;  /* cb6a */  /* frame buffer chain being assembled */
extern pchan_outq_t b_outq4;  /* cb6e */  /* deliver = thunk 4b:5028 */
extern pchan_outq_t b_outq3;  /* cb73 */  /* deliver = thunk 4b:5012 */
extern pchan_inq_t b_dataq_in;  /* cb78 */  /* queue 4 inbound, evmask 4 */
extern pchan_inq_t b_cmdq_in;  /* cb7e */  /* queue 3 inbound, evmask 2 */
extern union b4e_hold_view b4e_hold;  /* cb84 */
extern union b4e_tx_pend_flag_view b4e_tx_pend_flag;  /* cb8e */
extern union pchan_b_view pchan_b;  /* cb98 */  /* channel B session record; tx_aux_flag/rx_state/rx_frame_count = cb9a/cb9c/cb9d */
extern uint16_t plink_tx_queue_record_ptr;  /* cb9e */
extern uint8_t plink_xfer_mode;  /* cba0 */
extern uint8_t plink_abort_state;  /* cba1 */
extern uint8_t plink_reset_phase;  /* cba2 */
extern uint8_t plink_event_counter;  /* cba3 */
extern uint8_t plink_txq_record_len;  /* cba4 */
extern union sm_cba5_dial_ctx_view sm_cba5_dial_ctx;  /* cba5 */  /* dial-string session context (call/dialtype.h) */
extern uint8_t dial_prefix_work_buf[0x18];  /* cba7 */  /* 0x18-byte prefix/number work string */
extern uint8_t dial_string_state;  /* cbbf */  /* 0 idle, 1 starting, 2/3 running */
extern uint8_t dial_string_step;  /* cbc0 */  /* task-0x28 state 0..0x17 */
extern union card_slot_ctl_ptr_view card_slot_ctl_ptr;  /* cbc1 */  /* current card slot control record (bank_5a) */
extern uint8_t card_asci0_rdr_copy;  /* cbc3 */
extern uint8_t card_asci0_errmask;  /* cbc4 */  /* STAT0 error bits treated as a good byte (0x20 = PE for inverse conv.) */
extern uint8_t card_asci0_stat_copy;  /* cbc5 */
extern struct card_ctx *card_atr_ctx;  /* cbc6 */  /* ATR receive context */
extern struct card_ctx *card_t0_ctx;  /* cbc8 */  /* T=0 exchange context */
extern struct card_ctx *card_t1_ctx;  /* cbca */  /* T=1 exchange context */
extern uint8_t lrc_latch_a;  /* cbce */
extern uint8_t lrc_latch_b;  /* cbcf */
extern uint8_t cardslot_timestamp_valid_flag;  /* cbd0 */
extern uint8_t lrec_valid_flag;  /* cbd1 */
extern uint8_t cardslot_active_flags[8];  /* cbd2 */  /* 8 card-slot state bytes, 1 = active */
extern uint8_t lrec_prev_copy_a[0x10];  /* cbda */
extern uint8_t lrec_prev_copy_b[1];  /* cbea */
extern uint8_t lrec_number_field[0xa];  /* cbec */
extern uint32_t cardslot_expiry_ref_u32;  /* cbf6 */
extern union lrec_current_record_u lrec_current_record;  /* cbfa */  /* current line-record (16 bytes) */
extern uint8_t cmd_slot_d_task_group;  /* cc0a */
extern uint16_t cmd_slot_d_result;  /* cc0b */
extern uint16_t cmd_slot_d_result_default;  /* cc0d */
extern uint8_t cmd_slot_c_task_group;  /* cc0f */
extern uint16_t cmd_slot_c_result_cc1a;  /* cc1a */
extern uint16_t cmd_slot_c_result_cc1c;  /* cc1c */
extern uint16_t cmd_slot_c_result_cc1e;  /* cc1e */
extern uint8_t cmd_slot_b_task_group;  /* cc20 */
extern uint16_t cmd_slot_b_result_cc21;  /* cc21 */
extern uint16_t cmd_slot_b_result_cc23;  /* cc23 */
extern struct cmd_entry *cmd_cursor;  /* cc25 */  /* current command table entry */
extern uint8_t cmd_cursor_state_flags;  /* cc27 */  /* bit3 -> cmd_cursor_state_update */
extern uint8_t cmd_busy_flags;  /* cc28 */  /* bit0/1/2/3 = walker/cursor/handler4/queue busy */
extern uint8_t cmd_req_len;  /* cc29 */  /* queued request length/aux */
extern uint8_t cmd_req_payload_buf[0x20];  /* cc2a */  /* queued request payload (up to 16 bytes) */
extern uint8_t cmd_req_code;  /* cc4a */  /* queued request code */
extern uint8_t cmd_init_mode;  /* cc4b */  /* mode passed to modreg_init_all */
extern uint8_t cmd_bus_lock_bitmap[6];  /* cc4c */
extern apdu_fn apdu_cont;  /* cc52 */  /* pending continuation (0 = none), a function addr */
extern uint8_t apdu_cmd_len;  /* cc54 */
extern struct apdu_cmd_buf_s apdu_cmd_buf;  /* cc55 */  /* copy of the incoming command (len in apdu_cmd_len) */
extern union apdu_u32_lo_u { uint32_t l; struct { uint16_t lo, hi; } w; } apdu_u32_lo;  /* cc7b */  /* /cc7d: 32-bit value stashed by slot5 handler | same 32-bit value as one store */
/* cc81  heap_freelist : asm-only cell (no C access) */
extern uint16_t sram_magic_cc86;  /* cc86 */

/* ===== ROM constants (resident 0x0000-0x4FFF) referenced by address; role-neutral floor names ===== */
extern const uint8_t month_abbrev_tbl[];  /* 018e */
extern const uint8_t vfd_bringup_msg_a[];  /* 1930 */
extern const uint8_t vfd_bringup_msg_b[];  /* 1937 */
extern const uint8_t vfd_bringup_msg_b_end[];  /* 193e */
extern const uint8_t ncc_audit_default_rows[];  /* 194a */
extern const uint8_t rom_u8_29ac[];  /* 29ac */
extern const uint8_t rom_u8_2f06[];  /* 2f06 */
extern const uint8_t rom_u8_2f1c;  /* 2f1c */
extern const uint8_t rom_u8_31e7;  /* 31e7 */
extern uint16_t step_tab_view[][2];         /* ROM table at 0x31e8, 4 bytes per entry, word 0 tested == 1 */

/* ---- config (config.c) ---- */

/* ---- event-flag machinery (bank_06 530f..5ac7) ---- */

/* ---- sys_state_init sub-inits (bank_06 7c27..7d69) ---- */

/* timer table (same values as kernel/timers.c) */
#ifndef TIMER_TABLE_BASE
#define TIMER_TABLE_BASE   0xba09        /* first of 15 timer entries (15 bytes each) */
#define TIMER_TABLE_END    0xbaea        /* one past the last entry (== task_table)   */
#define TF_ENABLED         0x20          /* ring_flags.b.lo: timer table live         */
#define TE_IN_USE          0x80          /* timer entry state byte: slot in use       */
#define TE_CLASS_MASK      0x07          /* timer entry state byte: class selector    */
#endif

/* record header 'ram_*' cells, typed by usage */
extern uint16_t ram_0024;
extern uint16_t ram_0026;

/* ---- b9de..b9e1 / aad? : escalation timer set (RE guesses) ---- */

/* ---- download-agent state ---- */

/* ---- config RAM ---- */

/* ---- periph tx queue / tone char ---- */

/* ---- helpers in other modules / banks (unprototyped where the arg list is not fully known) ---- */

#define diag_inc_thunk(a) ncc_diag_inc((uint16_t *)(uintptr_t)(a))

/* ---- data declared by more than one module (one declaration each) ---- */
extern const uint8_t card_bit_mask_tbl[8];
extern uint8_t cfg_tbl_2f66[];
extern uint8_t cfg_tbl_2f6b[];
extern uint8_t config_sel_limit_2f6a;
extern uint8_t config_tbl_2f64[];
extern uint8_t config_tbl_2f7b[];
extern const uint8_t digit_tab_00e6[];
extern char fw_str_1993[];
extern char fw_str_199a[];
extern const uint8_t install_status_tbl_2465[4];
extern const int32_t k_long60_001b;
extern uint16_t l0c_2f8d;
extern uint16_t l0c_2f91;
extern uint8_t m63_prompt_tbl_5b3b[];
extern uint8_t m66_tbl_5001[];
extern const uint8_t menu_groups_raw[75];
extern uint16_t ncc_rec_tab_a_end_w;
extern uint32_t phys_ram_base_arr[];
extern uint32_t ram_0014;
extern const uint32_t ram_0023;
extern const int32_t ram_0024_s;
extern uint16_t ram_1c3a;
extern uint16_t ram_2448;
extern const uint32_t secs_per_day;
extern const int32_t secs_per_day_s;
extern uint8_t t1e_tab_2f2e[];
extern uint16_t tab_193e[];
extern const uint8_t tbl_0bd6[];
extern uint8_t tbl_194a[];
extern uint8_t tbl_1953[];
extern uint8_t tbl_195c[];
extern uint8_t tbl_1977[];
extern uint8_t tbl_1989[];
extern uint16_t tbl_2f8f;
extern uint8_t tbl_2f93[];
extern uint16_t tmr_w_2f8b;
extern const uint8_t v_2f3e[];

#endif
