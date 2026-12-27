/* globals_ram.h -- RAM cells of the Millennium MTR2 FW 2.12 (NLA1X05), ONE NAME PER ADDRESS.
 * Derived from the FW 2.11 RAM map: a carried cell sits at its FW 2.12 address (the 2.11 -> 2.12 RAM relocation, checked
 * against the operands of the FW 2.12 code); cells new in FW 2.12, and cells whose 2.12 layout differs (type, size, members),
 * are taken from the FW 2.12 code itself. A trailing `?` on the address comment (xxxx?) = FW 2.11 address, no 2.12 address.
 * Address order, one declaration per cell, the trailing comment is the cell's logical RAM address
 * (Z180 Common Area 1); the linker places each cell at that address.
 * A cell read at several widths is a tagged union <name>_u whose members (w, b.lo, l, w.lo, b.b0, p, raw ...)
 * all sit at the SAME address, so every access keeps its address and width (byte-neutral).
 * A cell whose only view is a module-private struct type stays declared in its module (comment line here). */
#ifndef GLOBALS_RAM_H
#define GLOBALS_RAM_H
#include <STDINT.H>
#include "nccframe.h"   /* struct ncc_ctl_frame / ncc_data_frame / ncc_terminal_id_s */
#include "nccprov.h"
#include "apdufn.h"
#include "descblk.h"
#include "cdrrec.h"
#include "nccrecs.h"
#include "callbufs.h"
#include "coinuart.h"
#include "cardsec.h"    /* struct stats_record / provision_table */
#include "slottab.h"    /* struct slot_ent only (slot_tab[] needs a complete element type; 8 members) */
#include "cardtype.h"   /* struct card_type only (card_type_tbl[] needs a complete element type) */
#include "pchan_rec.h"   /* pchan_a_state_t / pchan_b_state_t only (pchan_a/pchan_b are OBJECTS used whole: struct assignment) */
#include "rec33.h"   /* struct rec33 (rec33_table[0x21]) */
#include "nccqueue.h"   /* struct NccQueue (ncc_alarm_queue / ncc_maint_queue) */
#include "nccring.h"   /* struct ring (cdr_list_ring / table_ack_ring) */
#include "RAMBLKS.H"   /* small cell record types */
#include "pmsg.h"   /* struct periph_msg_slot */
#include "pchanq.h"   /* pchan_inq_t / pchan_outq_t */
#include "BUFPOOL.H"   /* bufh_t (4 B) */
#include "TCB.H"   /* Tcb (24 B): task_table[] / cur_tcb */
#include "cardslot.h"   /* struct card_slot (objects card_slot_a / card_op_status_slot) */
#include "NVHDR.H"   /* nv_hdr_t (11 B) */
#include "CONFIGTY.H"   /* struct config_rec (config_image is an OBJECT: complete type, no forward; 32 members) */
#include "RAMVIEWS.H"   /* union <cell>_view types (type-only; the RAM units include it) */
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
extern uint8_t dl_status_block[0x1b];  /* 8005 */  /* dl status block, naming-fidelity */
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
extern uint8_t ram_u8_86e0;  /* 86e0 */  /* byte cleared at boot (below the canary words 86e2/86e4 and the C library BSS at 86e6, outside the RAM clear 8766..) */
extern uint16_t sram_magic_marker_c;  /* 86e2 */
extern uint16_t sram_magic_marker_d;  /* 86e4 */
extern uint16_t sram_magic_marker_b;  /* 8766 */
extern uint8_t desc_pool_nodes[];  /* 87d0 */
extern uint8_t card_prog_ticks;  /* 8894 */  /* program-pulse length in kernel ticks */
extern union card_op_word_u { uint16_t w; uint8_t *card_op_data_8965; } card_write_bit_index;  /* 8895 */
extern uint8_t *card_wr_src_ptr;  /* 8897 */
extern uint16_t card_bit_end;  /* 8899 */
extern uint16_t card_bit_pos;  /* 889b */  /* SLE4406 bit cursor (16-bit in this bank; sle4406.c says u32) | current bit position in the sync transfer; 0xffff = idle */
extern uint8_t *card_op_reply_buf;  /* 889d */  /* reply frame under construction (0 = none) | reply record of the async op */
extern uint16_t card_op_cont;  /* 889f */  /* continuation stored into card_op_pending when an op goes async */
extern uint16_t card_op_pending;  /* 88a1 */  /* completion routine of the card op in progress (code address) | completion routine of the card op in progress; 0 = idle */
extern uint8_t card_slot_select_index;  /* 88a3 */
extern uint16_t card_proto_handler_vector;  /* 8937 */  /* card protocol handler vector (set by bank_5a card_proto_h1) */
extern uint8_t ram_u8_8939;  /* 8939 */  /* S1 floor: card slot-2 buffer (2.11 8a09); no cell in the 2.11 tables either */
extern void (*card_rx_cb)(struct card_ctx *, uint8_t);  /* 893b */
extern uint16_t (*card_tx_cb)(struct card_ctx *);  /* 893d */  /* int-return => cleanup pop de (preserves HL) + ld a,l for out0 */
extern void (*card_err_cb)(struct card_ctx *, uint8_t, uint8_t);  /* 893f */  /* (ctx, stat&0x70, byte) */
extern void (*card_ctx)(struct card_ctx *);  /* 8941 */
extern union card_cb_ctx_view card_cb_ctx;  /* 8943 */  /* argument handed to the ASCI0 callbacks */
extern uint16_t card_timeout_ticks;  /* 8973 */
extern union card_cur_slot_view card_cur_slot;  /* 8975 */
extern struct card_slot card_slot_a;  /* 8977 */  /* the "current" (cached) slot object */
extern uint8_t card_slot2_init_byte_b;  /* 8bf7 */
extern uint8_t card_slot2_init_byte_c;  /* 8bf8 */
extern union card_op_status_slot_view card_op_status_slot;  /* 8bf9 */  /* the "status word" slot object (endpoint 2) */
extern uint8_t card_slot2_init_byte_23;  /* 8e79 */
extern uint8_t card_slot2_init_flag;  /* 8e7a */
extern uint8_t card_slot_sel;  /* 8e7b */
extern uint8_t card_slot_scan_state;  /* 8e7c */
extern union card_slot_table_view card_slot_table;  /* 8e7d */  /* 5 x 5-byte slot entries (slots.c); only its first byte is named: the uses take its address */
extern uint8_t dialstr_start_flag;  /* 8e96 */
extern uint8_t idle_notice_countdown;  /* 8e97 */  /* new in 2.12: tick countdown of the idle notice screen sequence (byte after card_slot_table) */
extern uint8_t idle_notice_state;  /* 8e98 */  /* new in 2.12: state of the idle notice screen sequence */
extern uint8_t call_charge_timer_state;  /* 8e99 */
extern uint16_t call_charge_tick;  /* 8e9a */
extern uint32_t ui_tariff_period_charge_tmp;  /* 8e9c */
extern uint16_t ui_prompt_mode_flags;  /* 8ea0 */  /* bit1/bit2 coin-mode flags, bit4/bit5 (0x3000), 0x20, 0x80 */
extern union ui_prompt_elapsed_u { uint32_t l; int32_t sl; struct { uint16_t lo, hi; } w; } ui_prompt_elapsed;  /* 8ea2 */  /* Batch2 roled, naming-fidelity */
extern uint16_t call_acct_countdown_secs;  /* 8ea6 */  /* Batch2 roled, naming-fidelity */
extern int16_t call_msg_remaining_i16;  /* 8ea8 */
extern uint16_t call_msg_pending_w;  /* 8eaa */
extern uint32_t call_charge_pending;  /* 8eac */
extern union call_charge_step_acc_u { uint32_t l; int32_t sl; struct { uint8_t b0, b1, b2, b3; } b; } call_charge_step_acc;  /* 8eb0 */
extern uint32_t call_charge_work;  /* 8eb4 */  /* Batch1 roled singleton (naming-fidelity) */
extern uint32_t call_credit_remaining;  /* 8eb8 */  /* Batch1 roled singleton (naming-fidelity) */
extern uint32_t call_charge_accum_a;  /* 8ebc */
extern uint32_t call_charge_accum_b;  /* 8ec0 */
extern uint8_t stats_blk_scratch[1];  /* 8ec4 */
extern int16_t charge_delta;  /* 8ec5 */  /* Batch1 roled singleton (naming-fidelity) */
extern uint16_t stats_counter_tab[0x10];  /* 8ec7 */
extern uint16_t stats_counter_total;  /* 8ee7 */
extern uint8_t coin_link_ack_flag;  /* 8ee9 */
extern uint8_t coin_task_flag;  /* 8eea */  /* 0x02 = coin task needs servicing */
extern uint8_t periph_escrow_retry_count;  /* 8ef5 */
extern uint8_t periph_mode_flag;  /* 8ef6 */  /* 0 = 'z' last sent, 1 = 'a' last sent */
extern uint8_t periph_status_bits;  /* 8ef7 */  /* |=0x02 'D', |=0x40 'I', |=0x80 'J' (validator fault latches) | |=0x02 on 'D', |=0x40 on 'I', |=0x80 on 'J' */
extern uint8_t periph_fault_debounced_bits;  /* 8ef8 */  /* debounced fault bits (see coin_fault_debounce) */
extern uint8_t periph_fault_changed_bits;  /* 8ef9 */  /* bits that just changed state in the last status build */
extern uint8_t periph_fault_debounce_cnt[8];  /* 8efa */  /* per-bit debounce counters */
extern struct coin_uart_soft_state_s coin_uart_soft_state;  /* 8f02 */  /* coin-uart soft state block (indexed by addr-0x8fd0) */  /* views: coin_uart_soft_state_raw (uint8_t) */
extern uint8_t ram_u8_9000[];  /* 8f32 */
extern uint8_t periph_escrow_step_count;  /* 8f59 */
extern uint8_t periph_link_phase;  /* 8f5a */  /* link phase (3 / 5 / 10 meaningful) */
extern uint8_t periph_cmd_substep;  /* 8f5b */
extern uint8_t startup_state_flags;  /* 8f5c */
extern union l_902b_u { uint32_t l; int32_t sl; struct { uint8_t b0, b1, b2, b3; } b; } timer_now_adjust;  /* 8f5d */
extern union pm_902f_u { uint16_t w; struct { uint8_t lo, hi; } b; } pm_902f;  /* 8f61 */
extern uint8_t menu_flags;  /* 8f63 */  /* bit0 = menu engine armed (gates key dispatch) */
extern uint8_t menu_group_mode;  /* 8f64 */  /* copy of group.mode (1 = list) */
extern uint8_t menu_list_cursor;  /* 8f65 */
extern uint8_t menu_list_prev_cursor;  /* 8f66 */
extern uint16_t craft_op_state_code;  /* 8f67 */  /* current node (group id on entry, then item id) */
extern uint16_t craft_ncc_number_msg_code;  /* 8f69 */  /* current item id */
extern uint16_t menu_list_item_id;  /* 8f6b */
extern uint8_t menu_list_count;  /* 8f6d */
extern uint8_t menu_item_active;  /* 8f6e */  /* 1 while an item's handler is running */
extern uint8_t menu_list_flags;  /* 8f6f */
extern union menu_aux_raw_view menu_aux_raw;  /* 8f70 */
extern uint8_t craft_install_pending[8];  /* 8f72 */  /* default per-item scratch */
extern union menu_list_items_base_view menu_list_items_base;  /* 8f7a */  /* views: menu_list_items_base_menu_item (menu_item *) */
extern union menu_cur_raw_view menu_cur_raw;  /* 8f7c */
extern struct l0c_grp *menu_cur_group_l0c_grp;  /* 8f7e */  /* current menu group */
extern uint8_t craft_cardreader_check_flag;  /* 8f80 */
extern uint16_t craft_task11_flag_arg;  /* 8f81 */
extern uint16_t craft_op_out_of_service_msg;  /* 8f83 */
extern uint8_t access_digit_buf[4];  /* 8f85 */  /* digits typed so far (packed BCD) */
extern uint8_t menu_pin_nibbles[3];  /* 8f89 */
extern uint16_t menu_list_key_entry;  /* 8f8c */
extern uint16_t craft_display_copy;  /* 8f8f */  /* last message id shown with timeout */
extern uint16_t craft_display_src;  /* 8f91 */  /* current display state / message id */
extern uint8_t craft_install_done_flag;  /* 8f93 */
extern uint8_t craft_display_index;  /* 8f94 */  /* digits typed so far */
extern uint8_t craft_test_phase;  /* 8f95 */
extern uint8_t craft_test_mode;  /* 8f96 */
extern uint8_t call_dial_number_buf[0xa];  /* 8f97 */
extern uint8_t install_wizard_digit_flag;  /* 8fa1 */
extern uint8_t config_sel_mask_hi;  /* 8fa2 */
extern uint8_t config_sel_mask_lo;  /* 8fa3 */
extern uint8_t config_sel_index;  /* 8fa4 */
extern union craft_op_answer_flags_u { uint16_t w; struct { uint8_t lo, craft_op_status_flags; } b; } craft_op_answer_flags;  /* 8fa5 */  /* bit3 = hook state, bit0, bit6, bit7 used by nodes | 16-bit; bit0/3/6/9 used here */
extern union craft_install_param_u { uint16_t w; struct { uint8_t lo, hi; } b; } craft_install_param;  /* 8fa7 */  /* a working RAM copy staged before a block write */
extern uint8_t craft_vfd_brightness_level;  /* 8fa9 */
extern uint8_t craft_op_step;  /* 8faa */  /* per-handler sub-state | craft state */
extern uint8_t cmd_table_mode;  /* 8fab */
extern uint8_t config_sel_tbl_index;  /* 8fac */
extern int16_t ui_tariff_period_len_a;  /* 8fad */
extern int16_t ui_tariff_period_len_b;  /* 8faf */
extern uint16_t call_timing_msg_w;  /* 8fb1 */
extern uint32_t ui_template_value_u32;  /* 8fb3 */
extern union call_credit_snapshot_u { uint32_t l; struct { uint8_t b0, b1, b2, b3; } b; } call_credit_snapshot;  /* 8fb7 */
extern union ui_prompt_elapsed_snapshot_u { uint32_t l; int32_t sl; struct { uint8_t b0, b1, b2, b3; } b; } ui_prompt_elapsed_snapshot;  /* 8fbb */
extern uint8_t ui_task_phase_counter;  /* 8fbf */
extern uint8_t ui_task_aux_state;  /* 8fc0 */
extern uint8_t rate_msg_busy_flag;  /* 8fc1 */
extern uint8_t vfd_last_cmd;  /* 8fc2 */  /* last char/ctrl sent to the VFD (0xff = none) | last control code sent (de-dup) */
extern uint8_t msgq_cursor_col;  /* 8fc3 */  /* display cursor column saved at init */
extern uint8_t vfd_col_saved;  /* 8fc4 */
extern uint8_t vfd_column;  /* 8fc5 */  /* current cursor column */
extern uint8_t rate_msg_cur_char;  /* 8fc6 */
extern uint8_t *rate_msg_line_start_ptr;  /* 8fc7 */
extern uint8_t *rate_msg_read_ptr;  /* 8fc9 */
extern uint8_t rate_msg_display_state;  /* 8fcb */
extern uint8_t rate_msg_active_flag;  /* 8fcc */
extern uint8_t rate_msg_char_count;  /* 8fcd */
extern uint8_t rate_msg_entry_index;  /* 8fce */
extern uint8_t ui_slot_status_flags;  /* 8fcf */  /* bit0: slot A live, bit1: slot B live */
extern union ui_slot_ctl_state_a_view ui_slot_ctl_state_a;  /* 8fd0 */  /* slot control state A (first byte of a 0x14-byte slot record; the rest are separate cells) */
extern uint8_t ram_u8_90a1;  /* 8fd3 */
extern uint8_t ram_u8_90a2;  /* 8fd4 */
extern uint8_t ram_u8_90a6;  /* 8fd8 */
extern uint8_t ram_u8_90aa;  /* 8fdc */
extern uint8_t ram_u8_90ae;  /* 8fe0 */
extern union slot_b_p24_b_view slot_b_p24_b;  /* 8fe4 */  /* slot control state B (first byte of a 0x14-byte slot record) */
extern uint8_t ui_slot_b_default_id;  /* 8fe7 */  /* Batch2 roled, naming-fidelity */
extern uint8_t ui_slot_b_field_clear;  /* 8fe8 */  /* Batch2 roled, naming-fidelity */
extern uint8_t ui_slot_b_flag_clear;  /* 8fec */  /* Batch2 roled, naming-fidelity */
extern uint8_t msgq_buf[0x1e];  /* 8ff8 */

/* ===== 0x9000-0x9FFF  UI/menu, call/dialplan, card-swipe state, NCC queues ===== */
extern uint8_t *dial_digits_merge_out_ptr;  /* 9016 */  /* current write pointer into the buffer */
extern uint8_t dial_digits_merge_flags;  /* 9018 */  /* state bits (bit7 = reset pending) */
extern uint8_t dial_digits_merge_tab_index;  /* 9019 */  /* cleared at init; role unknown */
extern struct mnode *ram_90e8;  /* 901a */
extern uint8_t ui_cursor_offset;  /* 901c */  /* DAT_ram_9438 / DAT_ram_90ea */
extern uint8_t ui_screen_prev;  /* 901d */
extern uint16_t ui_task_flag_arg;  /* 901e */
extern uint8_t ui_call_fail_state;  /* 9020 */  /* call-fail UI sub-state 0..4 */
extern uint8_t cardslot_waitcard_timer;  /* 9021 */
extern uint8_t ui_input_mode;  /* 9022 */
extern uint8_t ui_screen_id;  /* 9023 */  /* bit3 gates the clear+short timer path | current UI screen id (9, 0xc seen) */
extern uint8_t ui_key_result_code;  /* 9024 */
extern uint8_t ui_input_sub_a;  /* 9025 */
extern uint8_t ui_input_count;  /* 9026 */
extern uint16_t call_event_hold_flag;  /* 9027 */
extern int16_t call_event_phase;  /* 9029 */
extern uint8_t *call_key_buf_wr_ptr;  /* 902b */
extern uint8_t call_key_buf[0x1f];  /* 902d */
extern uint16_t call_tone_gap_tick;  /* 904c */
extern uint8_t call_tone_gap_count_c;  /* 904e */
extern uint8_t call_tone_gap_count_b;  /* 904f */
extern uint8_t call_tone_gap_count_a;  /* 9050 */
extern uint8_t call_tone_pending_flag;  /* 9051 */  /* cleared at the end */
extern uint8_t call_tone_step;  /* 9052 */  /* progress marker 2..6 */
extern uint8_t call_tone_state;  /* 9053 */  /* 1 or 2 selects the event-handler branch */
extern uint8_t tone_seq_countdown;  /* 9054 */  /* new in 2.12 (address): tone-sequence step countdown */
extern uint8_t tone_dial_mode;  /* 9055 */  /* new in 2.12: tone-dial mode flags (bit 0 = post-dial digit capture) */
extern uint8_t call_tone_state_b;  /* 9056 */
extern uint8_t * tone_seq_digit_ptr;  /* 9057 */  /* new in 2.12 (address): pointer to the current digit of the tone string */
extern uint16_t line_timeout_tick_ref;  /* 9059 */  /* tick reference for the 200-tick check */
extern uint8_t line_relay_seq_state_9128;  /* 905b */
extern uint8_t line_relay_seq_state_9129;  /* 905c */
extern uint8_t line_relay_seq_state_912a;  /* 905d */
extern uint8_t sess_reply_task;  /* 905e */  /* task id that receives the done/abort group-signal */
extern uint8_t line_slot_arm_tick;  /* 905f */
extern uint16_t msg_table_base_ptr;  /* 9060 */
extern int32_t msg_table_default_entry;  /* 9062 */
extern uint8_t ui_state2_step_counter;  /* 9066 */  /* step counter in state 2 */
extern uint16_t ui_msg_word_current;  /* 9067 */
extern uint16_t ui_msg_table_select;  /* 9069 */
extern uint16_t ui_msg_word_pending;  /* 906b */
extern uint8_t ui_msg_id;  /* 906d */
extern uint8_t periph_ui_task14_busy;  /* 906e */
extern uint8_t ui_msg_flags;  /* 906f */
extern uint8_t ui_msg_state;  /* 9070 */
extern int32_t *msg_table_expand_ptr;  /* 9071 */
extern union msg_table_out_ptr_u { uint16_t w; uint8_t *p; } msg_table_out_ptr;  /* 9073 */  /* Batch2 roled, naming-fidelity */
extern uint8_t speech_port40_latch_lo;  /* 9075 */  /* Batch2 roled, naming-fidelity */
extern uint8_t speech_port40_latch_b;  /* 9076 */  /* Batch2 roled, naming-fidelity */
extern uint8_t aux_dev_vote_bit2_clear;  /* 9095 */
extern uint8_t aux_dev_vote_samples;  /* 9096 */
extern uint8_t dtmf_poll_a_pending;  /* 9097 */
extern uint16_t aux_dev_capture_threshold_a;  /* 9098 */
extern uint16_t aux_dev_capture_threshold_b;  /* 909a */
extern uint16_t aux_dev_number_len_a;  /* 909c */
extern uint16_t aux_dev_number_len_b;  /* 909e */  /* Batch2 roled, naming-fidelity */
extern uint16_t aux_dev_number_len_c;  /* 90a0 */
extern uint8_t aux_dev_capture_phase;  /* 90a2 */  /* Batch2 roled, naming-fidelity */
extern uint8_t *aux_dev_dtmf_wr_ptr_a;  /* 90a3 */
extern uint8_t aux_dev_dtmf_buf_a[0x16];  /* 90a5 */
extern uint8_t *aux_dev_dtmf_wr_ptr_b;  /* 90bb */
extern uint8_t aux_dev_dtmf_buf_b[0x16];  /* 90bd */
extern union aux_dev_91a0_u { uint16_t w; uint8_t *p; } aux_dev_91a0;  /* 90d3 */  /* Batch2 roled, naming-fidelity */
extern uint8_t aux_dev_dtmf_buf_c[0x16];  /* 90d5 */
extern uint8_t *aux_dev_dtmf_wr_ptr_c;  /* 90eb */
extern uint8_t aux_dev_dtmf_buf_d[1];  /* 90ed */
extern uint8_t aux_dev_digit_count;  /* 910b */  /* Batch2 roled, naming-fidelity */
extern uint16_t aux_dev_capture_tick_count;  /* 910c */  /* Batch2 roled, naming-fidelity */
extern uint8_t aux_dev_capture_armed_flag;  /* 910e */  /* Batch2 roled, naming-fidelity */
extern uint8_t aux_dev_capture_active_flag;  /* 910f */  /* Batch2 roled, naming-fidelity */
extern uint8_t line_poll_p41_2c_latch;  /* 9110 */
extern uint8_t call_dial_restart_flag;  /* 9111 */
extern uint8_t line_poll_bit7_tick_cnt;  /* 9112 */
extern uint8_t dtmf_event_line_poll_cnt;  /* 9113 */
extern uint8_t dtmf_event_flags;  /* 9114 */
extern uint8_t dtmf_event_code;  /* 9115 */
extern uint8_t dtmf_event_line_state;  /* 9116 */
extern uint8_t dtmf_sess_active_flag;  /* 9117 */
extern uint8_t sess_result;  /* 9118 */  /* 1 = completed, 2 = aborted/error */
extern uint8_t sess_state;  /* 9119 */  /* poll state 0..5 (see dtmf_sess_poll) */
extern uint8_t dla_handoff_status;  /* 911a */  /* 3 = line seized by this session */
extern uint8_t line_event_flag;  /* 911b */
extern uint8_t line_event_suppress_flag;  /* 911c */
extern uint16_t line_event_tick_a;  /* 911d */
extern uint16_t line_event_tick_b;  /* 911f */
extern uint16_t line_call_step_tick;  /* 9121 */  /* tick stamp of last tone activity */
extern uint8_t line_call_retry_count;  /* 9123 */  /* retry counter */
extern uint8_t dial_session_string_buf[0x15];  /* 9124 */  /* 21-byte working string for a session */
extern uint8_t line_call_state;  /* 9139 */  /* nonzero while a call/hook cycle is active (RE) */
extern uint8_t modem_signal_sample;  /* 913a */  /* modem_signal_debounce_tick: result of the signal read modem_reg_read(2), ANDed with each slot entry mask byte */
extern uint8_t slot_armed_mask;  /* 913b */  /* bit i = slot i armed */
extern uint8_t slot_any_armed_flag;  /* 913c */  /* 1 while any slot armed */
extern struct slot_ent slot_tab[6];  /* 913d */  /* 6 x 8-byte timer/tone slot entries (struct slot_ent, call/slottab.h); entries 4/5 cfg6/cfg7 = the dial-string state-machine tx/seq bytes */
extern uint8_t ram_927a;  /* 917b */
extern uint8_t line_retry_count;  /* 917d */  /* retry counter for refused/hung-up results (0..2) [inferred] */
extern uint8_t craft_op_msg_index;  /* 917e */  /* call outcome 1..6 (dialplan_env.h) | call outcome 1..6 */
extern union ncc_call_req_cur_u { uint16_t w; struct { uint8_t lo, hi; } b; } ncc_call_req_cur;  /* 917f */  /* call-reason bit currently being served (0 = none) */
extern uint16_t ncc_call_req_pend;  /* 9181 */  /* pending call-reason bitmap (0x2000 = force-download call, ...) */
extern uint16_t sram_integrity_magic_9282;  /* 9183 */
extern uint8_t dla_handoff_block_flag;  /* 9185 */
extern uint8_t dla_handoff_retry_limit;  /* 9186 */
extern uint8_t dla_handoff_idle_flag;  /* 9187 */
extern uint8_t dla_handoff_pending_flag;  /* 9188 */
extern uint8_t stream_guard;  /* 9189 */
extern uint8_t ncc_call_reason_code;  /* 918a */  /* NCC call reason code derived from 927e/9280 (0x24 = force download) */
extern uint8_t periph_rx_frame_cnt;  /* 918e */
extern uint8_t periph_cmd_read_byte;  /* 918f */
extern uint8_t periph_cmd_type;  /* 9190 */
extern uint8_t periph_cmd_retry_count;  /* 9191 */
extern uint8_t periph_cmd_timeout_count;  /* 9192 */
extern uint8_t periph_cmd_flag_9292;  /* 9193 */
extern uint8_t periph_main_event_flags;  /* 9194 */
extern uint8_t periph_sm_retry_cnt;  /* 9195 */
extern uint8_t periph_sm_state;  /* 9196 */
extern uint8_t periph_main_phase;  /* 9197 */
extern union pm_9297_u { uint16_t w; struct { uint8_t lo, hi; } b; } pm_9297;  /* 9198 */
extern uint16_t periph_main_value_u16;  /* 919a */
extern uint8_t call_state_mode_flags;  /* 919c */
extern uint8_t periph_main_cmd_flags;  /* 919e */
extern uint8_t call_input_ringbuf[3];  /* 919f */
extern uint8_t periph_txq_count;  /* 91a2 */
extern uint8_t ram_u8_92c2;  /* 91c3 */
extern uint8_t ram_u8_92c3;  /* 91c4 */
extern uint8_t periph_txq_used_count;  /* 91c5 */
extern uint8_t periph_txq_capacity;  /* 91c6 */
extern uint8_t ram_u8_9366;  /* 9267 */
extern uint8_t ram_u8_9268;  /* 9268 */  /* S1 floor: CSIO peer-link state byte (2.11 9367) */
extern uint8_t periph_txq_empty_flag;  /* 9269 */
extern uint8_t call_input_pending_cnt;  /* 926a */
extern uint8_t ram_u8_926b;  /* 926b */  /* S1 floor: CSIO transfer byte (2.11 936a) */
extern uint8_t ram_u8_926c;  /* 926c */  /* S1 floor: CSIO transfer byte (2.11 936b) */
extern uint8_t ram_u8_936c;  /* 926d */
extern uint8_t ram_u8_936d;  /* 926e */
extern uint8_t ram_u8_926f;  /* 926f */  /* S1 floor: CSIO transfer byte (2.11 936e) */
extern uint8_t ram_u8_936f;  /* 9270 */
extern uint8_t ram_u8_9370;  /* 9271 */
extern uint8_t dial_class_entry_buf[0x34];  /* 9272 */  /* the dial string, NUL-terminated key codes (1..9,10=0) | outpulse dial string (call/routing.c) */
extern uint8_t dial_class_resolved_flag;  /* 92a6 */
extern uint8_t call_msg_len_posted_latch;  /* 92a7 */  /* latch (set when the message length has been posted) */
extern uint8_t call_msg_entry_idx;  /* 92a8 */  /* current line / entry index (0..7 used, step on key 4) */
extern struct call_msg_digit_buf_s call_msg_digit_buf;  /* 92a9 */  /* collected digit string (NUL-terminated) */
extern uint8_t dial_class_entry_copy[0x34];  /* 92ed */
extern uint8_t call_dial_record_type_flag;  /* 9321 */
extern uint8_t dialstr_parse_done_flag;  /* 9322 */  /* 1 = a complete match was found, stop scanning */
extern uint8_t call_dial_rec_byte;  /* 9323 */
extern uint8_t dial_class_enable_flag;  /* 9324 */
extern uint8_t call_route_index_sel;  /* 9325 */
extern union carrier_code_nibbles_u { uint16_t w; struct { uint8_t lo, call_dial_marker_byte; } b; } carrier_code_nibbles;  /* 9326 */
extern uint8_t dial_class_variant;  /* 9328 */  /* rate-mode override (0 = by call type) */
extern uint8_t card_slot_idx;  /* 9329 */
extern uint8_t card_type_idx;  /* 932a */  /* card-type / issuer table index */
extern uint8_t call_mode_arg_942b;  /* 932b */  /* index of the matched class record */
extern uint8_t dial_class_flags_942c;  /* 932c */  /* class flags (class record +0x1c) */
extern uint8_t call_mode_sel_src;  /* 932d */
extern uint8_t call_mode_sel_code;  /* 932e */  /* route code (0xff = none yet) */
extern uint16_t ram_u16_942f;  /* 932f */
extern uint8_t call_state_m_9431_clear;  /* 9331 */
extern uint8_t ram_9432;  /* 9332 */
extern uint8_t pin_buf[4];  /* 9333 */  /* collected PIN keys */
extern uint8_t call_hold_pending_flag;  /* 9337 */  /* nonzero = hold/transfer pending [inferred] */
extern uint8_t call_pin_digits_remaining;  /* 9338 */  /* DAT_ram_9438 / DAT_ram_90ea */
extern uint8_t call_state_next_code;  /* 9339 */
extern uint8_t call_digits_fed_count;  /* 933a */  /* number of digits fed so far */
extern struct match_result call_class_a;  /* 933b */  /* dial-plan match record: .status 0 none / 1 full / 2 partial, .flags, .type, .b3, .w4, .mode, .idx (call/dialtype.h) */
extern struct call_route_hdr_s call_route_hdr;  /* 9343 */
extern uint8_t dial_match_flags;  /* 934b */  /* bit0 skip-optional, bit1 accept, bit2 pending-op, bit3 alt-accept, bit4 conflict */
extern uint8_t dial_match_pos;  /* 934c */  /* position inside the current entry's class bytes */
extern union line_rec_cur_ptr_view line_rec_cur_ptr;  /* 934d */
extern uint8_t route_list_count;  /* 934f */  /* number of route-list items | match-stack depth, max 8 */
extern union route_list_u { uint8_t raw[0x10]; uint8_t a0[8][2]; } route_list;  /* 9350 */  /* 8 frames of [entry_index, flags] | [entry_index, list_flags] pairs */
extern uint8_t dial_match_entry_idx;  /* 9360 */  /* current entry index */
extern uint8_t dial_parse_result;  /* 9361 */  /* last dialstr_parse_prefix() verdict (1..4) */
extern uint8_t call_sub_state;  /* 9362 */  /* (asm alias) | (alias) */
extern uint8_t call_flags_a;  /* 9363 */  /* bit2 = [inferred] message display enabled | multi-alias canonical (naming-fidelity) */
extern uint8_t call_mode_flags_9464;  /* 9364 */  /* bit0 stage dial buf, bit4/bit5 call-mode bits */
extern uint8_t call_mode_9465;  /* 9365 */  /* payment/call-type byte of the call being closed */
extern uint8_t call_flags_9466;  /* 9366 */  /* bit2 = alt line table, bit6 = alt route/progress */
extern uint8_t call_msg_flags;  /* 9367 */  /* bit6 = supervision seen */
extern uint8_t cdr_flags_9468;  /* 9368 */
extern uint8_t cdr_field_ptr_946c[2];  /* 936c */
extern uint8_t cdr_field_946e[2];  /* 936e */
extern uint8_t ui_call_screen_state;  /* 9370 */  /* supervision sub-state 0..3 */
extern uint8_t ui_call_screen_tab_index;  /* 9371 */
extern uint8_t call_phase_valid_flags;  /* 9372 */
extern uint8_t cnt_9473;  /* 9373 */  /* per-call counter incremented at call open */
extern uint8_t call_open_count_a;  /* 9374 */  /* per-call counter incremented at call open */
extern uint8_t call_mode_busy_flag;  /* 9375 */  /* sub-state of the call-progress driver (0..5) | 1 = alt route committed */
extern uint8_t dial_valid_flag_9476;  /* 9376 */  /* alt-dial sub-state 0..9 */
extern uint8_t ram_947b;  /* 937b */
extern uint8_t dial_matched_entry_idx;  /* 937c */  /* pool index of the matched entry */
extern uint8_t call_dial_buf_saved_flag;  /* 937d */
extern uint8_t route_triple_a[3];  /* 937e */  /* 3-byte copy target for sub-type 1 */
extern uint8_t route_triple_b[3];  /* 9381 */  /* 3-byte copy target for sub-type 2 */
extern uint8_t dial_digit_buf[0x34];  /* 9386 */  /* typed digits (key codes), NUL terminated */
extern uint8_t *dial_digit_cursor;  /* 93ba */  /* write cursor into the typed-digit buffer 94ba */
extern uint8_t coin_class_idx;  /* 93bc */
extern uint8_t call_dial_digit_flag;  /* 93bd */
extern uint8_t call_coin_route_pending;  /* 93be */  /* nonzero = a coin-class route is waiting to be dialed */
extern uint8_t call_digit_appended_flag;  /* 93bf */
extern uint16_t dial_digit_save_head_ptr;  /* 93c0 */
extern uint8_t dial_digit_save_buf[0x34];  /* 93c2 */  /* saved copy of the digit buffer | dialed-number string */
extern uint8_t call_state;  /* 93f6 */  /* call-state byte; 0x0D compared in service_display_select | call-processing state (0 = idle) */
extern uint8_t call_line_rec_in_use;  /* 93f7 */  /* line-record table is in use */
extern uint8_t call_flags_952c;  /* 93f8 */  /* Batch2 roled, naming-fidelity */
extern uint8_t call_period_timer_armed;  /* 93f9 */  /* Batch2 roled, naming-fidelity */
extern uint8_t call_alt_digit_src[5];  /* 93fa */  /* alternate digit source (cleared as 5 bytes, tested as a 32-bit digit quad; 39 appends the aux-device DTMF digits to it with strncat) */
extern uint8_t card_digit_field_11[0xc];  /* 93ff */  /* 11-digit field (type 9) */
extern uint8_t dial_pack_flag_953f;  /* 940b */
extern uint8_t call_flags_9540;  /* 940c */  /* bit6 = pending supervision [inferred] | bit0 = coin-box flag */
extern uint8_t card_slot_aux_byte;  /* 940d */
extern uint8_t call_card_digits_out[0x18];  /* 940e */  /* unpacked digits for the call layer */
extern uint8_t card_swipe_field_buf[0x14];  /* 9426 */
extern uint8_t card_digits[0xa];  /* 943a */  /* card number (RE) */
extern uint8_t dial_pack_state_9582;  /* 9444 */  /* 1 = bad swipe, 2 = good swipe (mode2 flag) | 2 = coin/line "type 2" condition */
extern uint8_t line_sub;  /* 9445 */  /* 9 = special line sub-type (coin refused path) | issuer/type class of the swiped card */
extern uint16_t swipe_track2_pack_word;  /* 9446 */
extern uint8_t dial_pack_flags_9586;  /* 9448 */  /* per-type flag byte (copied from table +7) | bit2/bit3 gate rating & route paths */
extern uint8_t call_input_wait_flag;  /* 9449 */
extern uint8_t swipe_active_flag;  /* 944a */
extern uint8_t call_card_charge_substate;  /* 944b */
extern union swipe_dma_phys_addr_acc_u { uint32_t v; struct { uint8_t raw_0[1]; uint8_t swipe_dma_cbr_lo_shifted; uint8_t swipe_dma_cbr_hi_shifted; uint8_t raw_3[1]; } m; } swipe_dma_phys_addr_acc;  /* 944c */  /* physical-address accumulator for the DMA setup */
extern union swipe_expiry_u { uint16_t w; struct { uint8_t lo, swipe_session_rec_byte_a; } b; } swipe_expiry_word;  /* 9450 */  /* 9590 / 958e decoded expiry words (yy<<8|mm) */
extern union card_bin_9590_u { uint16_t w; struct { uint8_t lo, swipe_session_rec_byte_b; } b; uint8_t raw[2]; } card_bin_9590;  /* 9452 */  /* / 958e decoded expiry words (yy<<8|mm) */
extern uint8_t card_trailing_digits_4[4];  /* 9454 */  /* 4 trailing digits (e.g. last-4 / PIN offset) */
extern uint8_t ram_u8_9596;  /* 9458 */
extern uint8_t ram_u8_9459;  /* 9459 */  /* new in 2.12: flag byte (bit4 picks UI screen 0xac); cleared with dial_pack_flags_9586 */
extern union rx_9597_state_u { uint16_t w; struct { uint8_t lo, hi; } b; } rx_9597_state;  /* 945a */  /* 0 / 0x11 / 0x19 capture-profile selector */
extern uint8_t swipe_rx_enable;  /* 945d */  /* 1 = receiver armed */
extern uint8_t swipe_rx_status_code;  /* 945e */
extern uint8_t swipe_char_buf[0x28];  /* 945f */  /* decoded 5-bit chars (4 data + parity) */
extern uint8_t swipe_sample_buf[0x200];  /* 94af */  /* DMA destination: 1 sample per byte (bit0) */
extern uint8_t *swipe_char_wr_ptr;  /* 96af */  /* cursor into swipe_char_buf */
extern uint8_t *swipe_sample_rd_ptr;  /* 96b1 */  /* cursor into swipe_sample_buf */
extern uint8_t swipe_same_count_agree;  /* 96b3 */  /* consecutive "same count" counter (max 4) */
extern uint8_t swipe_char_buf_fresh_flag;  /* 96b4 */  /* 1 = char buffer was cleared (nothing decoded yet) */
extern uint8_t swipe_rx_event_class;  /* 96b5 */  /* last classified event code (1,2,3,4,5,6,0x10) */
extern uint8_t swipe_dma_prev_count;  /* 96b6 */  /* previous DMA remaining-count reading */
extern uint8_t swipe_rx_dir_mode;  /* 96b7 */  /* 1 = forward capture, 3 = reverse/read-out mode */
extern uint8_t swipe_validate_flag_a;  /* 96b8 */  /* 96f5 ES retry count, 96f4, 96f8 validate flags */
extern uint8_t swipe_es_retry_count;  /* 96b9 */  /* ES retry count, 96f4, 96f8 validate flags */
extern uint8_t swipe_rx_es_idx;  /* 96ba */  /* 1-based index of end sentinel (0x1F) */
extern uint8_t swipe_rx_fs_idx;  /* 96bb */  /* 1-based index of field separator (0x0D) / end */
extern uint8_t swipe_rx_validate_flags;  /* 96bc */  /* 96f5 ES retry count, 96f4, 96f8 validate flags */
extern uint8_t swipe_event_count;  /* 96bd */  /* event counter */
extern uint8_t swipe_rx_err_bits;  /* 96be */  /* decode error bits: 1 parity,2 LRC,4 bad SS/char,8 length,0x10 latched,0x20 field */
extern uint8_t card_cmd_enable_flag;  /* 96bf */  /* decoded port-0x40 status bits (see swipe_sensors_read) | periph status bit2 (decoded by swipe_sensors_read) */
extern uint8_t swipe_sensor_p40b1;  /* 96c0 */  /* decoded port-0x40 status bits (see swipe_sensors_read) */
extern uint8_t swipe_sensor_any;  /* 96c1 */  /* decoded port-0x40 status bits (see swipe_sensors_read) */
extern uint8_t ram_96fe;  /* 96c2 */
extern uint8_t swipe_rx_enable_alt;  /* 96c3 */
extern union line_current_loss_cnt_u { uint16_t w; struct { uint8_t lo, hi; } b; } line_current_loss_cnt;  /* 96c5 */
extern uint8_t line_current_loss_tick_count;  /* 96c7 */
extern uint8_t card_async_event_flag;  /* 96c8 */
extern uint8_t svc_fault_clear_due;  /* 96c9 */  /* zeroed when event 0x198 clears (meaning unknown) */
extern uint8_t service_msg_code;  /* 96ca */
extern uint8_t service_msg_prev_code;  /* 96cb */
extern uint8_t service_limited_flag;  /* 96cc */
extern uint8_t terminal_status_phase;  /* 96cd */
extern uint8_t boot_stage_flags;  /* 96ce */
extern uint8_t ncc_busy_flag_970b;  /* 96cf */
extern struct config_rec config_image;  /* 96d0 */  /* the 156-byte provisioning image (include/config_type.h) */
extern uint8_t ncc_tx_pending_flag;  /* 976c */
extern union tariff_blk1_view tariff_blk1;  /* 976d */
extern uint8_t rate_last_adj_a;  /* 9786 */
extern uint8_t rate_last_adj_b;  /* 9787 */
extern uint8_t rate_last_adj_mode;  /* 9788 */
extern union tariff_blk2_view tariff_blk2;  /* 9789 */  /* tariff block 2 (19 B); bank_54 views it as m54_s19 / m54_s9, bank_1b as tar_blk / tar9_wtail */
extern uint8_t rate_adjust_flags;  /* 979c */
extern union rate_elt_cur_view rate_elt_cur;  /* 979d */
extern union b_97e2_u { uint16_t w; struct { uint8_t lo, tariff_cmd_flags_byte; } b; } tariff_cmd_code_cur;  /* 97a6 */
extern uint8_t tariff_flag_bits_97e4[1];  /* 97a8 */
extern struct rec9 tariff_rec_cur;  /* 97a9 */
extern union tariff_rec_read_view tariff_rec_read;  /* 97b2 */
extern struct tariff_step_work_blk_s tariff_step_work_blk;  /* 97bb */
extern uint8_t call_timing_block[1];  /* 97c9 */
extern uint16_t call_timing_word_a;  /* 97ca */
extern uint16_t call_timing_word_b;  /* 97cc */
extern uint16_t rate_midcall_word_a;  /* 97ce */
extern uint16_t rate_midcall_work_word;  /* 97d5 */
extern struct tar_ctx tariff_ctx;  /* 97d7 */  /* tariff context (12 B) */
extern uint16_t rate_midcall_word_981f;  /* 97e3 */
extern uint8_t tariff_mode;  /* 97e5 */
extern uint16_t rate_midcall_word_9822;  /* 97e6 */
extern uint16_t call_tariff_rate_amount;  /* 97e8 */
extern uint16_t rate_midcall_word_9826;  /* 97ea */
extern uint8_t call_tariff_prime_flag;  /* 97ec */
extern uint16_t call_msg_offset_unaligned;  /* 97ed */  /* (unaligned word) */
extern uint16_t msg_w_982b;  /* 97ef */
extern uint16_t rate_midcall_word_982d;  /* 97f1 */
extern uint8_t tariff_load_state;  /* 97f3 */
extern uint8_t stats_block_tail_7b[7];  /* 97f4 */
extern union stats_blk_ptr_view stats_blk_ptr;  /* 97fb */
extern uint16_t stats_backup_commit_seq;  /* 97fd */
extern uint8_t stats_block_dirty_flags;  /* 97ff */
extern uint8_t cdr_pending_flags_983c;  /* 9800 */
extern uint8_t craft_session_active;  /* 9801 */  /* call/mode selector (1 = card?) [unresolved] | =1 enables the "latch" block in update */
extern uint8_t config_sel_changed_flag;  /* 9802 */
extern uint8_t config_sel_msg_current;  /* 9803 */
extern uint8_t ram_u8_9804;  /* 9804 */  /* new in 2.12: UI byte (0x20 after the call-fail step limit; tested by ui_screen_poll_dispatch) */
extern uint8_t dla_handoff_flags;  /* 9805 */  /* bit1 = dial session active */
extern union craft_status_bytes_u craft_status_bytes;  /* 9806 */  /* per-priority pending request bytes (bit7 = in progress, low 7 = id) */
extern uint8_t timer_hw_input_sense_level;  /* 980e */
extern uint8_t hw_input3_sense_level;  /* 980f */
extern uint8_t call_charge_commit_state;  /* 9810 */
extern uint8_t stats_commit_state;  /* 9811 */  /* cleared when > 4 */
extern uint8_t ncc_retry_index;  /* 9812 */
extern uint16_t cdr_seq_counter;  /* 9813 */  /* last TCDR sequence number */
extern union term_fault_word_a_u { uint16_t w; struct { uint8_t lo, craft_oos_flags; } b; } term_fault_word_a;  /* 9815 */
extern union term_fault_word_b_u { uint16_t w; struct { uint8_t lo, craft_change_flags; } b; } term_fault_word_b;  /* 9817 */  /* maintenance/status latches | low byte */
extern union ui_cardslot_flags_u { uint16_t w; struct { uint8_t lo, ncc_call_req_flags; } b; } ui_cardslot_flags;  /* 9819 */  /* low byte (declared u16 in boot.c; only the low byte is tested here) | bank_3c accesses it 8-bit (ld a,(9854); and 0dfh); matches bank_3c.c */
extern uint8_t terminal_status_shadow;  /* 981b */
extern uint8_t terminal_status;  /* 981c */  /* bit7: fault event 23 (RAM defective) sticky latch; guards the non-config branches | 0x80 = fault event 23 (RAM defective, public Nortel alarm table) */
extern union ncc_dla_state_flags_u { uint16_t w; struct { uint8_t lo, craft_call_mode_flags; } b; uint8_t term_aux_a; } ncc_dla_state_flags;  /* 981d */  /* status bits: 1 = reset-cause seen, 2 = record fault noted | bit2 cleared by type 0x33; bits5/6 = alarm/maint hold */
extern uint8_t call_phase;  /* 981f */  /* 1/3/0x10 line/link kind (0x10 = coin-seen marker) | 2 or 3 = a mode in which keys go to task 0x1a */
extern uint8_t ui_mode_phase_request;  /* 9820 */
extern uint8_t call_mode_flags_985c;  /* 9821 */
extern uint8_t table_entry_scratch_20[0x14];  /* 9822 */
extern uint8_t ncc_provision_flags;  /* 9836 */
extern union ram_9872_u { uint32_t l; struct { uint16_t lo, hi; } w; } prov_checksum_shadow;  /* 9837 */
extern uint8_t ram_u8_9876;  /* 983b */
extern uint8_t ram_u8_9877;  /* 983c */
extern uint8_t tone_param_9878;  /* 983d */
extern uint8_t provision_param_9879;  /* 983e */
extern uint16_t craft_install_clear_987a;  /* 983f */
extern uint8_t ncc_rec_tab_b_cursor;  /* 9841 */
extern uint8_t call_input_flag_987d;  /* 9842 */
extern uint8_t call_input_mode;  /* 9843 */  /* 1 or 2 suppresses a leading 'a' */
extern int32_t cardslot_time_rounded;  /* 9844 */
extern uint8_t call_card_aux_snapshot;  /* 9848 */  /* new in 2.12: card_slot_aux_byte value used for the snapshot record (byte between cardslot_time_rounded 9844 and call_card_digits_snapshot 9849) */
extern uint8_t call_card_digits_snapshot[0xb];  /* 9849 */
extern uint8_t cdr_record_snapshot[2];  /* 9854 */
extern uint8_t call_dial_digits_snapshot[0xb];  /* 9856 */
extern uint8_t call_card_digits_backup[0x14];  /* 9861 */
extern uint8_t call_snapshot_aux_buf[0x19];  /* 9875 */
extern uint8_t cdr_flags_98c8;  /* 988e */
extern uint8_t cdr_pending_flag_991f;  /* 988f */
extern uint8_t ncc_slot_table[];  /* 9890 */
extern uint8_t ram_u8_98e2;  /* 98e2 */  /* S1 floor: call-record temp NV byte (98e2 in both ROMs) */
extern union cdr_list_ring_view cdr_list_ring;  /* 9a10 */  /* CDR list ring (id 0x35) */
extern uint8_t ring_rec_pending_class38[0x18];  /* 9a28 */
extern uint8_t ring_rec_pending_class25[0x18];  /* 9a40 */
extern union ncc_alarm_queue_view ncc_alarm_queue;  /* 9a58 */
extern union ncc_maint_queue_view ncc_maint_queue;  /* 9a70 */
extern uint8_t ring_rec_index_image[0x18];  /* 9a88 */
extern union table_ack_ring_view table_ack_ring;  /* 9aa0 */  /* table-update-ack ring */
extern struct ring_big_buf_s ring_big_buf;  /* 9ab8 */
extern int16_t charge_increment_table[0x10];  /* 9c26 */
extern uint16_t stats_count_increment_table[0x10];  /* 9c46 */
extern uint8_t coin_unit_flags_tab[0x10];  /* 9c66 */
extern uint16_t provision_percent_a577;  /* 9c76 */
extern uint16_t stats_counter_limit;  /* 9c78 */
extern uint16_t stats_blk_count_limit;  /* 9c7a */
extern int32_t stats_blk_total_limit;  /* 9c7c */
extern uint16_t call_rate_threshold;  /* 9c82 */
extern uint8_t tariff_time_window_tbl[0x25f];  /* 9c8e */  /* tariff time-window table, 607 B: 7-B header + 200 x 3-B key/rate entries, ends at tariff_cmd_table_buf 9eed; 2.11: inside ring_big_buf (+362) */
extern uint8_t tariff_cmd_table_buf[0x198];  /* 9eed */

/* ===== 0xA000-0xAFFF  rate/config tables, ledger, line records ===== */
extern uint8_t call_input_mode_src;  /* a085 */
extern uint8_t ram_u8_a0c3[];  /* a09f */
extern uint8_t ram_u8_a0c5[];  /* a0a1 */
extern uint8_t msg_record_bytes_a0c6[5];  /* a0a2 */  /* 5-byte record field copied into every message record header (NV config offset 0x11) */
extern union rate_triple_0_u rate_triple_0;  /* a0ab */
extern uint8_t rate_triple_1[3];  /* a0ae */
extern uint8_t rate_triple_2[3];  /* a0b1 */
extern union rec33_table_view rec33_table;  /* a0b4 */  /* 33 call-class records of 0x21 bytes (i < 0x21 loops; ends a519, next cell a527) */
extern uint8_t call_dial_match_flags;  /* a503 */
extern uint8_t dial_send_key_code;  /* a504 */
extern uint8_t call_state_fill_byte;  /* a505 */
extern uint16_t dialstr_task_timeout;  /* a506 */
extern uint16_t dial_length_limit_a598;  /* a508 */
extern uint8_t call_mode_value_tbl[6];  /* a50a */
extern uint8_t call_commit_flag;  /* a510 */
extern uint8_t call_type_gate_flag;  /* a511 */
extern uint8_t call_mode_flag_a5a2;  /* a512 */  /* distinguishes call type 6 variants */
extern uint8_t tariff_load_flags;  /* a522 */
extern union route_entry_pool_u route_entry_pool;  /* a523 */  /* entry = pool + index (index is a BYTE OFFSET) | route-entry pool (see layout above) */
extern uint8_t access_code_stored[4];  /* a7cf */  /* 4-byte packed-BCD craft access code (default "2727378" = official INSTSV default, used when no assigned code in memory / */
extern uint8_t dial_select_flags;  /* a7d8 */  /* option bits 0x10/0x20/0x40 = which prefix to prepend | option bits (bit0 selects the prefix variant) */
extern uint8_t ncc_cfg_asci1_tx_param;  /* a7d9 */
extern uint8_t ncc_cfg_param;  /* a7da */
extern uint8_t dla_handoff_limit_a86b;  /* a7db */
extern uint8_t craft_menu_opt_flags;  /* a7dc */  /* new in 2.12: option byte after dla_handoff_limit_a86b (bit1 = menu item 0xde enabled); named: bit1 enables craft menu item 222 "Cash box amount" (0xde) */
extern uint16_t hw_input2_timer_ticks;  /* a7dd */
extern uint8_t dial_prefix_a_packed[4];  /* a7df */  /* ram tables of packed prefix digits */
extern uint8_t dial_prefix_b_packed[4];  /* a7e3 */  /* ram tables of packed prefix digits */
extern uint8_t dial_prefix_c_packed[4];  /* a7e7 */  /* ram tables of packed prefix digits */
extern uint8_t maint_queue_opt_flags;  /* a7ed */  /* new in 2.12: option byte after dial_prefix_c_packed (bit0 = maint-queue hold mode); named: bit0 = maint-queue hold mode */
extern uint16_t ui_msg_0f_timeout;  /* a7f7 */
extern uint16_t ui_secondary_slot_timeout;  /* a7f9 */
extern uint16_t ui_menu_timeout_ticks;  /* a7fb */  /* configured menu timeout (ticks), floor 200 | timeout (ticks) used in states 3/4 */
extern uint16_t ui_slot_task_arg_a88d;  /* a7fd */
extern uint16_t ui_task14_arg_a88f;  /* a7ff */
extern uint16_t ui_menu_timeout_b_ticks;  /* a801 */  /* timeout (ticks) for the CF_EV_TMO_B timer */
extern uint16_t call_setup_timeout;  /* a803 */
extern uint16_t aux_dev_threshold_a_cfg;  /* a805 */
extern uint16_t ui_input_timeout_ticks;  /* a809 */
extern uint16_t service_msg_language_timeout;  /* a80b */
extern uint16_t ui_task_flags_arg;  /* a80d */
extern uint16_t ui_call_screen_task_flags_a;  /* a80f */
extern uint8_t ui_tick_step_limit;  /* a811 */  /* step limit */
extern uint16_t ui_call_screen_task_flags_b;  /* a812 */
extern uint16_t call_alt_dial_ticks_a;  /* a816 */
extern uint16_t ui_call_screen_task_flags_c;  /* a818 */
extern uint16_t call_setup_task9_timeout_a;  /* a81a */
extern uint16_t task1c_flags_arg;  /* a81c */
extern uint16_t ui_call_screen_word_src_a;  /* a81e */
extern uint16_t ui_call_screen_word_src_b;  /* a820 */
extern int16_t prompt_threshold_hi_a8b2;  /* a822 */
extern int16_t prompt_threshold_a8b4;  /* a824 */
extern uint16_t call_alt_dial_ticks_b;  /* a826 */
extern uint16_t call_task9_timeout_b;  /* a828 */  /* a8c0 / a8ba / a8b8: timeouts passed to task_set_flags(9,..) */
extern uint16_t call_task9_timeout_c;  /* a82a */  /* a8c0 / a8ba / a8b8: timeouts passed to task_set_flags(9,..) */
extern uint16_t rate_msg_task_arg_a8bc;  /* a82c */
extern uint16_t call_task9_timeout_d;  /* a830 */  /* / a8ba / a8b8: timeouts passed to task_set_flags(9,..) */
extern uint16_t call_task9_default_timeout;  /* a832 */  /* default timer value */
extern uint16_t call_aux_task10_arg;  /* a834 */
extern uint16_t aux_dev_threshold_b_cfg;  /* a836 */
extern uint16_t call_tone_step_delay_c8;  /* a838 */
extern uint8_t rate_msg_entries[];  /* a83e */
extern uint8_t rate_msg_start_cond_a8d2;  /* a842 */
extern uint8_t rate_msg_start_cond_a9c2;  /* a932 */
extern uint8_t menu_gate_crc_in_b;  /* aa1f */
extern uint8_t menu_gate_crc_in_a;  /* aa21 */
extern uint8_t menu_gate_cfg_block_cmd;  /* aa22 */
extern uint8_t call_event_seq_limit;  /* aa24 */
extern uint8_t dial_pack_flags_aab5;  /* aa25 */
extern uint8_t dial_option_flags_aab6;  /* aa26 */  /* bit5 = free/special-rate override */
extern uint8_t aab7_mode;  /* aa27 */  /* 0..3 selector read by dtmf_sess_reset_state */
extern uint8_t call_cfg_flag_aab8;  /* aa28 */
extern uint8_t call_dial_flags_aab9;  /* aa29 */  /* bit6 selects the UI-vs-rating end action | (bit0 gates one hard-fault input) */
extern uint8_t call_task26_timer_units;  /* aa2a */
extern uint8_t config_sel_byte_lo_aabb;  /* aa2b */
extern uint8_t config_sel_byte_hi_aabc;  /* aa2c */
extern uint8_t config_sel_aabd;  /* aa2d */
extern uint8_t call_mode_flags_aabe;  /* aa2e */
extern uint8_t call_charge_tick_limit;  /* aa2f */
extern uint8_t route_auto_entry_t6;  /* aa30 */  /* new in 2.12: config byte after call_charge_tick_limit: dial-class entry (1-based) auto-dialled on a type-6 route */
extern uint8_t dial_class_entry_type3;  /* aa31 */
extern uint8_t dial_class_entry_type4;  /* aa32 */
extern uint8_t ram_u8_aa33;  /* aa33 */  /* new in 2.12: config byte after dial_class_entry_type4 (call-tone step-11 hold, seconds), role from its one reader */
extern uint8_t auto_dial_hold_secs;  /* aa34 */  /* new in 2.12: config byte after ram_u8_aa33: seconds before the end codes in call state 0x1a */
extern uint8_t route_auto_entry_t4;  /* aa35 */  /* new in 2.12: config byte: dial-class entry (1-based) auto-dialled on a type-4 route */
extern uint8_t route_auto_entry_t5;  /* aa36 */  /* new in 2.12: config byte: dial-class entry (1-based) auto-dialled on a type-5 route */
extern uint8_t rate_msg_option_flags;  /* aa37 */
extern uint8_t coin_escrow_cfg_bits;  /* aa38 */
extern uint8_t ui_call_screen_flags;  /* aa39 */
extern union ledger_aaca_u { uint16_t w; struct { uint8_t lo, hi; } b; struct { uint8_t raw_0; union ledger_aacb_u { uint16_t w; struct { uint8_t lo, hi; } b; } ledger_aacb; } v1; } ledger_aaca;  /* aa3a */
extern uint8_t prompt_option_flags_aacd;  /* aa3d */
extern uint16_t call_prompt_timer_value;  /* aa3e */
extern uint16_t periph_txq_frame_checksum_word;  /* aa40 */
extern uint8_t call_phase_flags_aad3;  /* aa43 */
extern uint8_t call_event_cnt_limit;  /* aa44 */
extern uint8_t call_tone_step_arg_aad5;  /* aa45 */
extern uint16_t call_dispatch_timer_ticks_a;  /* aa46 */
extern uint16_t call_dispatch_timer_ticks_b;  /* aa48 */
extern uint8_t ncc_tx_gate_enable_cfg;  /* aa4a */  /* flags gating the append (meaning unknown) */
extern uint8_t line_call_step_retry_limit;  /* aa4b */  /* configured failure limit (0 = off) */
extern uint8_t dial_flag_interval_cfg;  /* aa4c */
extern uint8_t ncc_call_event_limit_a;  /* aa4d */
extern uint8_t ncc_call_event_limit_b;  /* aa4e */
extern uint8_t call_event_flags;  /* aa4f */
extern uint8_t dial_number_len_param_b;  /* aa50 */
extern uint8_t dial_class_entry_type2;  /* aa51 */
extern uint8_t call_alloc_suppress_flags;  /* aa52 */
extern uint8_t dial_number_len_param_a;  /* aa53 */
extern uint8_t latch_limit_aae4;  /* aa54 */
extern uint8_t latch_limit_aae5;  /* aa55 */
extern uint8_t dial_class_entry_default;  /* aa56 */
extern uint8_t periph_txq_option_flags;  /* aa57 */
extern uint16_t card_task27_arg_a;  /* aa58 */
extern uint16_t card_task27_arg_b;  /* aa5a */
extern uint16_t card_async_timeout_c;  /* aa5c */
extern uint16_t card_async_timeout_d;  /* aa5e */
extern uint16_t card_async_timeout_e;  /* aa60 */
extern uint16_t line_current_loss_limit;  /* aa62 */
extern uint8_t call_tone_step_hold_a;  /* aa64 */
extern uint8_t call_tone_step_delay_f5;  /* aa65 */
extern uint8_t call_tone_step_offset_f6;  /* aa66 */
extern uint8_t call_tone_step_delay_f7;  /* aa67 */
extern uint8_t call_tone_step_hold_b;  /* aa68 */
extern union line_records_view line_records;  /* aa6d */  /* line record table, rows of 0x39 up to node_acc2_unused at acc2 (typed views per TU: line_records_rows / _aafd / _rec39 ...) */
extern uint8_t key_tab_ad3b[][8];  /* acab */  /* 8-byte key slots */
extern uint8_t rate_class_bitfield_tbl[0x10];  /* aceb */
extern m54_s8 rate_tbl_ad8b[10];  /* acfb */  /* rate table rows (8 B), indexed by class-1 */
extern uint16_t card_type_nibble_tbl[0x22];  /* ad4b */  /* 2-byte entries */
extern union card_type_tbl_view card_type_tbl;  /* ad8f */  /* RAM issuer table (NCC-provisioned), 0x24-byte entries */

/* ===== 0xB000-0xBFFF  records, CDR/call staging, stats, task table ===== */
extern uint8_t plk_tail_flags;  /* b20f */
extern uint8_t ram_u8_b2a0[];  /* b210 */
extern uint8_t ram_u8_b2a2[];  /* b212 */
extern union craft_tel_number_rec_u craft_tel_number_rec;  /* b213 */
extern uint8_t craft_ncc_num1_head[];  /* b218 */
extern uint8_t craft_ncc_num1_tail[];  /* b21e */
extern uint8_t craft_ncc_num2_head[];  /* b222 */
extern uint8_t craft_ncc_num2_tail[];  /* b228 */
extern uint32_t plk_tail_result_dword;  /* b22c */
extern union rec_b2d2_hdr_u { uint16_t w; uint8_t *p; } rec_b2d2_hdr;  /* b242 */  /* diag-counter checksum byte pointer; 0 = diagnostics off [inferred] */
extern union call_stats_record_ptr_u { uint16_t w; uint8_t *p; } call_stats_record_ptr;  /* b244 */  /* scheduler-snapshot enable/arg; 0 = off */
extern union rec_b2d6_hdr_u { uint16_t w; uint8_t *p; } rec_b2d6_hdr;  /* b246 */
extern union rec_b2d8_hdr_u { uint16_t w; uint8_t *p; } rec_b2d8_hdr;  /* b248 */
extern uint8_t index_image_valid;  /* b24a */
extern uint8_t startup_rec_b2db_buf[0x64];  /* b24b */
extern union call_stats_record_buf_u call_stats_record_buf;  /* b2af */
extern struct cdr_open_record_buf_s cdr_open_record_buf;  /* b301 */
extern union cdr_call_record_buf_u cdr_call_record_buf;  /* b33c */  /* checksum + 0x36 TCDR + 4 spare bytes */
extern uint8_t periph_crc16_result[2];  /* b378 */  /* /b409: crc16 result */
extern union ncc_record_b40a_base_u ncc_record_b40a_base;  /* b37a */  /* data CRC'd by the init handshake */
extern uint16_t cfg_ram_init_magic;  /* b396 */  /* 0xa55a = config RAM initialised */
extern uint8_t ncc_session_tx_flag;  /* b398 */
extern uint8_t cfg_ram_block[0x60];  /* b399 */
extern uint8_t call_rec_pub_const_3f;  /* b3f9 */
extern uint8_t call_rec_pub_tmp_byte;  /* b3fa */
extern uint8_t call_rec_pub_flag_bit1;  /* b3fb */
extern union call_rec_dial_digits_u call_rec_dial_digits;  /* b3fc */
extern uint8_t call_rec_pub_date6[6];  /* b406 */
extern uint8_t call_rec_pub_route_index;  /* b40c */
extern uint8_t call_mode_param_b49d[1];  /* b40d */  /* current mode/phase high-nibble image */
extern uint8_t opt0_latched_flag;  /* b40e */  /* latched when the provisioning option flag0 test passes (set by opt0_latched_set_if_on) */
extern uint8_t call_rec_pub_flags;  /* b40f */
extern uint8_t ncc_session_flag_b4a2;  /* b412 */
extern uint8_t ncc_req11_timestamp[];  /* b413 */
extern uint8_t ncc_call_reason_code_copy;  /* b417 */
extern uint8_t ncc_tx_slot_sel;  /* b418 */
extern uint8_t ncc_session_flag_b4a9;  /* b419 */
extern uint8_t ncc_req10_timestamp[];  /* b41a */
extern struct boot_state_tab_copy_b_s boot_state_tab_copy_b;  /* b420 */
extern union ncc_input_status_rec_u ncc_input_status_rec;  /* b42b */
extern struct boot_state_tab_copy_c_s boot_state_tab_copy_c;  /* b436 */
extern struct boot_state_tab_master_s boot_state_tab_master;  /* b441 */
extern uint8_t ncc_call_req_pending_flag;  /* b44f */
extern uint8_t call_setup_sel_index;  /* b450 */
extern uint8_t auth_stage[8];  /* b451 */  /* auth code staging (RE) */
extern uint8_t ram_u8_b4f7;  /* b467 */
extern uint8_t cdr_accum_state_flags;  /* b468 */
extern union dial_digits_u dial_digits;  /* b469 */  /* dialed number, packed BCD, 0xEE-filled when unused */
extern uint8_t cdr_call_record_byte;  /* b473 */
extern uint8_t cdr_card_digits_rec[0xa];  /* b474 */
extern uint8_t cdr_card_const_rec[2];  /* b47e */
extern union cdr_card_bin_rec_u cdr_card_bin_rec;  /* b480 */
extern union cdr_card_digits2_rec_u cdr_card_digits2_rec;  /* b484 */
extern union cdr_pin_digits_rec_u cdr_pin_digits_rec;  /* b488 */
extern uint8_t cdr_call_mode_code;  /* b48a */
extern uint8_t cdr_card_slot_aux_byte;  /* b48b */
extern uint16_t call_charge_seq_counter;  /* b48c */
extern uint8_t call_record_snapshot_buf[0x17];  /* b49b */
extern uint8_t timer_event_flags;  /* b4b2 */  /* bit7 = suppress deadline timer */
extern uint32_t provision_table_value_b543;  /* b4b3 */
extern struct rent *audit_rec_cursor;  /* b4b7 */
extern uint16_t dl_settings_crc;  /* b4ba */  /* new in 2.12: CRC-16 of dl_settings_block */
extern struct dl_settings_blk dl_settings_block;  /* b4bc */  /* new in 2.12 as a whole: 100-byte download-settings record image (2.11 b54c, no container cell) */
extern uint8_t desc_sweep_enable;  /* b520 */  /* bit 7 gates the sweep [inferred] */
extern uint32_t trn_amount_a;  /* b527 */  /* amount added by the mode-1 ("TRN") accumulate */
extern uint16_t stat_counter_tab[0xe];  /* b56f */  /* 14 u16 counters */
extern uint8_t cardslot_tmr_rtc_field[2];  /* b5a9 */  /* {minutes, seconds} duration the card-slot command timer is built from (rtc_field_to_epoch_5 reads these 2 bytes; mode 2 of the command table step) */
extern uint16_t desc_sweep_period;  /* b5ab */  /* re-arm argument for task 0x32 */
extern uint32_t desc_expire_ticks;  /* b5ad */  /* /b63f expiry threshold [inferred] */
extern uint8_t desc_sweep_batch;  /* b5b1 */  /* slots examined per sweep run */
extern uint8_t uart1_asci_hook_arg_a;  /* b5b2 */
extern uint8_t uart1_asci_hook_arg_b;  /* b5b3 */
extern uint8_t pchan_endpoint_cmd_ctx_p1[0x24];  /* b5b4 */
extern uint16_t pchan_endpoint_cmd_ctx_p2;  /* b5d8 */
extern struct t3_b42 g_b66a;  /* b5da */
extern struct t3_b42 g_b66d;  /* b5dd */
extern uint8_t pchan_a_session_limit_a;  /* b5e0 */
extern uint8_t pchan_a_session_limit_b;  /* b5e1 */
extern uint16_t pchan_a_window_max;  /* b5e2 */
extern uint8_t pchan_a_window_divisor_a;  /* b5e4 */
extern uint8_t pchan_a_window_divisor_b;  /* b5e5 */
extern uint16_t pchan_a_task_evt_flags_1;  /* b5e6 */
extern uint16_t pchan_a_task_evt_flags_2;  /* b5e8 */
extern uint16_t pchan_a_task_evt_flags_3;  /* b5ea */
extern uint16_t pchan_a_task_evt_flags_4;  /* b5ec */
extern uint8_t pchan_b_rx_count_max;  /* b5ee */
extern uint8_t pchan_b_rx_count_max_alt;  /* b5ef */
extern uint16_t b_data_timeout;  /* b5f0 */  /* deadline constant used by pchan_b_open_request */
extern uint16_t pchan_b_tx_evt_flags;  /* b5f2 */
extern uint16_t pchan_b_rx_evt_flags_2;  /* b5f4 */
extern uint16_t pchan_b_rx_limit;  /* b5f6 */
extern uint16_t pchan_b_rx_evt_flags_4;  /* b5f8 */
extern uint16_t pchan_b_tx_threshold_a;  /* b5fa */
extern uint16_t pchan_b_tx_threshold_b;  /* b5fc */
extern uint16_t pchan_b_rx_threshold;  /* b5fe */
extern uint8_t call_0d_enable_cfg;  /* b67c */  /* new in 2.12: config byte enabling call state 0x0d */
extern uint8_t call_0d_tmr1_ticks;  /* b67d */  /* new in 2.12: config byte, call-state-0x0d timer 1 ticks */
extern uint8_t call_0d_text_suffix;  /* b67e */  /* new in 2.12: config byte, character appended to the call-state-0x0d texts */
extern uint8_t call_0d_param_cfg;  /* b67f */  /* new in 2.12: config byte, two call-state-0x0d parameter nibbles */
extern uint8_t call_0d_tmr2_secs;  /* b680 */  /* new in 2.12: config byte, call-state-0x0d timer 2 seconds */
extern uint8_t call_0d_number_bcd[4];  /* b681 */  /* new in 2.12: config, the 4-byte packed number shown in call state 0x0d step 1 */
extern uint8_t ncc_speed_flag;  /* b910 */  /* selects the timing set */
extern uint16_t cfg_task_evt_flags_1;  /* b911 */  /* / b9a3 config timer values (ticks) */
extern uint16_t cfg_task_evt_flags_2;  /* b913 */  /* b9a1 / b9a3 config timer values (ticks) */
extern uint16_t cfg_line_dial_evt_flags_a;  /* b915 */
extern uint16_t cfg_line_dial_evt_flags_b;  /* b917 */
extern uint16_t cfg_dtmf_evt_flags;  /* b919 */  /* config word, non-zero enables the 2-stage send */
extern uint16_t cfg_line_dial_evt_flags_c;  /* b91d */
extern uint8_t slot_cfg_b9b1[][3];  /* b921 */  /* 3-byte config records indexed by c */
extern uint8_t line_call_status_flags_b9c0;  /* b930 */
extern uint8_t line_call_status_flags_2;  /* b931 */
extern uint8_t cfg_call_retry_limit;  /* b932 */  /* max retries */
extern uint16_t config_checksum_stored_1;  /* b933 */
extern uint16_t config_checksum_stored_2;  /* b935 */
extern uint8_t hook_count_flags_b9c7;  /* b937 */  /* bit0/2 = scheduled DL pending, bit1 = go acknowledged, bit3 = see x1-download-agent.md */
extern uint8_t ncc_record_b9c8_base;  /* b938 */
extern uint16_t ncc_queue_slot_match_word;  /* b93a */  /* b9cf/b9ca: match keys for ncc_queue_slot_matches modes 0 and 4 */
extern uint8_t ncc_queue_slot_match_byte;  /* b93d */  /* match key for mode 3 */
extern uint16_t ncc_queue_slot_match_word2;  /* b93f */  /* /b9ca: match keys for ncc_queue_slot_matches modes 0 and 4 */
extern uint8_t ncc_msg_record_flag_buf[5];  /* b941 */  /* 5-byte field copied in for type 0x0a (RE) */
extern uint8_t ncc_cdr_pending_bits;  /* b94c */
extern uint8_t ncc_ring_record_index;  /* b94d */  /* round-robin index into the 12-entry index table (0..11) */
extern uint8_t ncc_call_idle_counter_b;  /* b94e */
extern uint8_t ncc_call_event_counter;  /* b94f */
extern uint8_t ncc_call_req_active_flag;  /* b950 */  /* Batch2 roled, naming-fidelity */
extern uint8_t ncc_tx_suppress_flag;  /* b951 */  /* flags gating the append (meaning unknown) | Batch2 roled, naming-fidelity */
extern uint16_t ncc_session_timeout_ticks;  /* b952 */
extern uint16_t ncc_provision_rec_len;  /* b954 */  /* running write cursor for the opcode-class record copy (0 = idle) */
extern uint8_t ncc_tx_build_flags;  /* b956 */  /* (session.c: ncc_ack_flags) */
extern uint8_t ncc_next_tx_type;  /* b957 */
extern uint8_t dla_handoff_pending_a;  /* b958 */  /* b? current tx record type (session.c) | see session.c */
extern uint8_t ncc_tx_record_loop_counter;  /* b959 */
extern uint8_t ncc_link_event_code;  /* b95a */
extern uint16_t ncc_link_event_flags;  /* b95b */
extern union dla_handoff_pending_b_u { uint16_t w; struct { uint8_t lo, modem_variant_flags; } b; } dla_handoff_pending_b;  /* b95d */  /* (byte store here) */
extern uint8_t card_c3_shadow;  /* b961 */  /* port 0xc3 shadow */
extern uint8_t card_power_status_flags;  /* b962 */  /* card line output shadow (bit3 = RST/power line) | port 0xc2 shadow */
extern uint8_t card_bus_c1_shadow;  /* b963 */
extern uint8_t port_c0_shadow;  /* b964 */  /* port 0xc0 shadow */
extern uint8_t port63_out_shadow;  /* b965 */
extern uint8_t ctrl43_out_shadow;  /* b966 */  /* port 0x43 output shadow */
extern uint8_t eeprom_ctrl_shadow;  /* b967 */  /* port 0x42 control latch shadow | the 0x42 control-latch shadow */
extern uint8_t port41_out_shadow;  /* b968 */  /* shadow of the shared port 0x41 output latch (modem.c calls it port41_out_shadow) | output latches for 0x40 / 0x41 */
extern uint16_t terminal_cond_msg_id;  /* b969 */  /* Batch2 roled, naming-fidelity */
extern uint8_t craft_install_check_code;  /* b96b */
extern uint8_t event_error_count;  /* b96c */  /* (event.c: error_count) */
extern Tcb *cur_tcb;  /* b96d */  /* the currently-running task's TCB */
extern uint16_t ctx_stack_ptr;  /* b96f */  /* saved context stack pointer (scheduler_loop, asm only) */
extern uint8_t timer_table_base[];  /* b979 */
extern Tcb task_table[0x2e];  /* ba5a */  /* 46 task control blocks (24 B each, span ba5a..bea9) */
/* bb01?  task_table[0].task_order : asm-only member (asm spells it _task_table+23) */
extern uint8_t rtc_epoch_convert_status;  /* beaa */
extern union rtc_date_time_bytes_u rtc_date_time_bytes;  /* beab */  /* six binary date/time bytes (yy mm dd hh mi ss order [inferred]) | 6-byte timestamp copy of the RTC image at c001 */
extern union dl_schedule_timer_arg_u { uint32_t l; int32_t sl; struct { uint16_t lo, hi; } w; } dl_schedule_timer_arg;  /* beb1 */  /* n0_c001: running wall-clock epoch (RTC seconds) | live RTC words snapshotted into the frame */
extern union timer_now_u { uint32_t l; int32_t sl; struct { uint16_t lo, hi; } w; struct { uint8_t b0, b1, b2, b3; } b; uint8_t raw[4]; } timer_now;  /* beb5 */  /* /c007: scheduler scratch words (written by the snapshot setup) | n0_c005: scratch result of the re-arm expiry */
extern evgrp0_t event_grp0;  /* bebb */  /* task event group of the current task: b.ctl_events = control events (bits 0..3), b.line_call_status_flags */
extern evgrp23_t event_grp23;  /* bebd */  /* queue/aux event bits: b.queue_events, b.menu_event_flags */
extern uint8_t cur_task_id;  /* bebf */
extern uint8_t track2_pack_hi_nibble[1];  /* bec0 */
extern uint8_t track2_pack_lo_nibble;  /* bec1 */
extern uint8_t call_charge_update_pending_flag;  /* bec2 */
extern uint8_t call_display_toggle_flag;  /* bec3 */
extern uint16_t stats_counter_tbl_a[3];  /* bec4 */  /* 3 words */
extern uint16_t stats_counter_tbl_b[3];  /* beca */  /* 3 words */
extern uint16_t nv_rec_cnt_by_class[3];  /* bed0 */  /* 3 words */
extern uint16_t nv_rec_cnt_total;  /* bed6 */
extern uint16_t nv_rec_cnt_peak;  /* bed8 */
extern uint16_t stats_weighted_tbl[3];  /* beda */  /* 3 words */
extern uint16_t stats_weighted_total;  /* bee0 */
extern nv_hdr_t nv_hdr;  /* bee2 */  /* NV-store format header (include/nvhdr.h) */
extern uint16_t card_type_match_word;  /* beed */
extern uint8_t apdu_retry;  /* beef */  /* verify retry counter */
extern uint8_t card_sec_idx;  /* bef0 */  /* scan cursor for card_security_next_set_idx */
extern union card_sec_bm_u card_sec_bm;  /* bef1 */  /* 5 x {diff mask, diff-bit values} pairs (8807+2i / 8808+2i) */
extern union card_sec_ref_u card_sec_ref;  /* befb */  /* copy of the 13-byte card context (cells at +8..+12) */
extern uint8_t apdu_sess_ctx[0xd];  /* bf08 */  /* 13-byte session/card context */
extern uint8_t apdu_last_kind;  /* bf15 */  /* last status kind */
extern uint8_t apdu_sess_state;  /* bf16 */  /* 0 idle 1/2/4 see apdu_session_state_machine */
extern apdu_fn apdu_step;  /* bf17 */  /* current template step (0 = fresh) */
extern uint8_t lrec_valid_flag;  /* bf19 */
extern uint8_t cmd_cursor_state_flags;  /* bf1a */  /* bit3 -> cmd_cursor_state_update */
extern uint8_t cmd_busy_flags;  /* bf1b */  /* bit0/1/2/3 = walker/cursor/handler4/queue busy */
extern uint8_t cardslot_block_flag;  /* bf1c */  /* cleared by modreg_state_reset */
extern uint8_t call_end_keep_acct_flag;  /* bf1d */  /* new in 2.12: 0/1 flag, 0 at boot; while 0 the coin link clears the credit snapshot/work on a no-charge phase-1 reply; named: set 1 at call end under dial flag0 (27:call_event_entry), cleared at dispatch start (27/21/30); while set the reset path keeps phase/accounting/swipe state (27:call_reset_to_idle_core) */
extern uint16_t aux_dev_state_flags;  /* bf1e */  /* Batch2 roled, naming-fidelity */
extern uint16_t aux_dev_save_dial_ticks;  /* bf20 */  /* new in 2.12: call-state timer ticks for the number held in dial_digit_save_buf (sibling of aux_dev_dial_ticks) */
extern uint16_t aux_dev_dial_ticks;  /* bf22 */  /* new in 2.12: call-state timer ticks derived from the aux-device number length (0 = use the configured alt-dial ticks) */
extern uint8_t aux_dev_dial_expect_len;  /* bf24 */  /* new in 2.12: digits expected for the dialled number class */
extern uint8_t aux_dev_dial_class;  /* bf25 */  /* new in 2.12: dialled-number class bits (bit7 = classified) */
extern uint16_t call_aux_stage_ticks;  /* bf26 */  /* new in 2.12: tick counter of the timed aux stages (call_aux_stage 8/10/11/0x0c) */
extern uint8_t call_aux_stage_flags;  /* bf28 */  /* new in 2.12: aux-stage flag bits next to call_aux_stage (bit0 = aux-stage wait running) */
extern uint8_t ram_u8_bf29;  /* bf29 */  /* new in 2.12: mode byte, 0 at boot; nonzero selects the 0x21 screen and the 0f-2 message */
extern uint8_t ram_u8_bf2a;  /* bf2a */  /* new in 2.12: byte next to ram_u8_bf29, role unclear */
extern uint8_t call_acct_poll_count;  /* bf2b */  /* Batch2 roled, naming-fidelity */
extern uint16_t call_aux_stage;  /* bf2c */  /* set to 3 on coin path */
extern uint16_t ui_dial_flags;  /* bf2e */  /* option word: bit4 0x10, bit9 0x200, bit10 0x400, bit12 0x1000 | option word; bit0 -> ui_dial_flag0_test, bit1 (505d), bit13 */
extern uint8_t call_dial_stage_flags;  /* bf30 */  /* bit0/bit1 = "stage done" bookkeeping | bit2 set when a key was pending */
extern uint16_t sram_integrity_magic;  /* bf31 */
extern uint8_t terminal_cond;  /* bf33 */  /* terminal condition / boot phase */
extern uint8_t crit_nest;  /* bf34 */
extern union ring_flags_u { uint16_t w; struct { uint8_t lo, craft_error_flags; } b; } ring_flags;  /* bf35 */  /* control flags (bit 0x20 of hi byte = error latched) | -- scheduler/system flag word (OR'd with progress) */
extern uint8_t evt_bcast_pending;  /* bf37 */  /* new in 2.12 (address): pending broadcast-event mask */
extern uint16_t sys_event_word;  /* bf38 */  /* new in 2.12 (address): system event-flag word (low byte bf38, high byte bf39) */
extern uint8_t ctx_nest_level;  /* bf3a */  /* scheduler context nesting level (asm only) */
extern uint8_t int2_active;  /* bf3b */  /* new in 2.12 (address): INT2 handler in progress */
extern uint8_t prt0_prescale;  /* bf3c */  /* new in 2.12 (address): divide-by-8 prescaler of the PRT0 tick */
extern uint8_t tick100_count;  /* bf3d */  /* new in 2.12 (address): sub-tick counter (bits 0-6 count to 100, bit 7 = half-period phase) */
extern uint8_t isr_flag_c03c;  /* bf3e */  /* uptime tick service flag (asm only) */
extern uint16_t os_tick;  /* bf3f */  /* @ 0xC03D -- PRT0 timer ISR increments this | PRT0 tick counter */
extern uint32_t os_tick32;  /* bf41 */  /* 32-bit tick extension (asm-only label) */
extern uint8_t sched_flags_c043;  /* bf45 */  /* scheduler flags (asm only) */
extern uint8_t wdog_kick_flag;  /* bf46 */  /* Batch1 roled singleton (naming-fidelity) */
extern uint8_t wdog_miss_count;  /* bf47 */  /* Batch1 roled singleton (naming-fidelity) */
extern uint8_t nmi_latch;  /* bf48 */  /* new in 2.12 (address): NMI-seen latch */
extern union nvram_time_window_ref_u { uint32_t l; struct { uint16_t lo, hi; } w; } nvram_time_window_ref;  /* bf49 */
extern uint8_t itc_shadow;  /* bf4e */  /* new in 2.12 (address): shadow of the ITC register (INT2 enable bit) */
extern uint8_t craft_error_count_clear;  /* bf4f */
extern uint8_t ncc_rec_tab_a_cursor;  /* bf51 */
extern uint8_t vfd_bringup_stage;  /* bf53 */
extern void (*asci1_rx_vec_c052)(void);  /* bf54 */  /* indirect rx handler; jp (hl) target in the 6e98 trampoline [inferred rx] */
extern void (*asci1_tx_vec_c054)(void);  /* bf56 */  /* indirect tx handler; jp (hl) target in the 6ebc trampoline [inferred tx] */
extern uint8_t uart1_ring_buf_c056[];  /* bf58 */
extern uint8_t uart1_ring_buf_c06a[];  /* bf6c */
extern uint16_t ram_word_c07e;  /* bf80 */
extern uint16_t ram_word_c080;  /* bf82 */
extern uint16_t ram_word_c086;  /* bf88 */
extern uint16_t ram_word_c088;  /* bf8a */
extern uint16_t ram_word_c08c;  /* bf8e */
extern uint16_t ram_word_c08e;  /* bf90 */
extern uint16_t asci1_hook_countdown;  /* bf92 */  /* asci_hook_countdown_call: 16-bit countdown, jumps through ram_word_c08e at zero; ISR reloads its low byte from asci1_hook_reload */
extern uint8_t ram_byte_c092;  /* bf94 */
extern uint8_t *tx_next;  /* bf96 */
extern uint16_t tx_count;  /* bf98 */  /* bytes left in this chunk */
extern uint8_t asci1_rx_err_latched;  /* bf9a */  /* asci1_rx_isr_byte: latched copy of the accumulated ASCI1 error bits; >>4 is the 3rd arg of uart1_rx_ring_put */
extern uint8_t asci1_rx_err_acc;  /* bf9b */  /* asci1_rx_isr_byte: ORs in stat&0x70 per received byte, latched to asci1_rx_err_latched and cleared on a record end */
extern uint8_t asci1_hook_reload;  /* bf9c */  /* asci_hook_table_init stores its argument here; rx ISR copies it into the countdown low byte */
extern uint8_t rx_signalled;  /* bf9d */
extern uint8_t rx_full;  /* bf9e */
extern uint8_t rx_status;  /* bf9f */  /* 0x10 = overflow/errors flagged */
extern union rx_wr_u { uint16_t w; uint8_t *p; } rx_wr;  /* bfa0 */  /* write cursor */
extern union rx_rd_u { uint16_t w; uint8_t *p; } rx_rd;  /* bfa2 */  /* read cursor */
extern uint8_t uart1_buf_base_ptr[0x12c];  /* bfa4 */  /* UART1 receive ring (0x12c bytes; the write/read cursors rx_wr/rx_rd wrap at uart1_tx_buf_ptr) */

/* ===== 0xC000-0xCFFF  kernel/ISR flags, UART1, descriptor pools, pchan, APDU ===== */
extern uint8_t uart1_tx_buf_ptr[0x20];  /* c0d0 */  /* -- 0x20-byte tx chunk staging */
extern uint8_t tx_chunk_len;  /* c0f0 */  /* bytes in the current tx chunk */
extern uint32_t tx_ptr;  /* c0f1 */
extern uint16_t tx_sent;  /* c0f5 */
extern uint16_t tx_remaining;  /* c0f7 */
extern uint8_t uart1_tx_busy;  /* c0f9 */
extern uint8_t uart1_open_cfg_c1f8;  /* c0fa */
extern uint16_t uart1_open_cfg_c1f9;  /* c0fb */
extern uint8_t uart1_open_cfg_c1fb;  /* c0fd */
extern uint16_t uart1_open_cfg_c1fc;  /* c0fe */
extern uint8_t uart1_open_cfg_param;  /* c100 */
extern uint8_t uart1_open_flag_c1ff;  /* c101 */
extern uint8_t uart1_open_options;  /* c102 */
extern uint16_t uart1_open_param_word0;  /* c103 */
extern uint16_t uart1_open_param_word1;  /* c105 */
extern struct b3 n0_c205;  /* c107 */
extern struct b3 n0_c208;  /* c10a */
extern int16_t ring_audit_chunk_pos;  /* c10f */  /* new in 2.12: slot position of the chunked ring scan in the RAM audit */
extern uint8_t craft_alarm_view_idx;  /* c111 */  /* new in 2.12: index of the alarm shown by the Show alarms craft item */
extern uint16_t tariff_code_word;  /* c112 */
extern uint8_t periph_retry_loop_count;  /* c118 */  /* retry-loop counter, saturates at 100 */
extern uint8_t periph_sub_state;  /* c119 */  /* sub-handshake result (0 = idle, 1 = started) | sub-handshake result */
extern uint8_t periph_handshake_retry_count;  /* c11a */  /* sub-handshake attempt counter ('D' does not count) */
extern uint8_t periph_hw_busy_flag;  /* c11b */
extern uint8_t periph_xfer_outbound_flag;  /* c11c */  /* 1 = outbound transfer direction [inferred] */
extern uint8_t periph_link_mode;  /* c11d */  /* link mode 0..3 (3 = failed/recovering) [inferred] */
extern uint8_t ram_u8_c11e;  /* c11e */  /* new in 2.12: digit count of the type-0x10 route record of the current call */
extern uint32_t call_charge_adjust_u32;  /* c11f */
extern uint8_t tone_pulse_seen_flag;  /* c123 */
extern uint8_t tone_gap_ok_flag;  /* c124 */
extern uint8_t tone_gap_active_flag;  /* c125 */
extern uint8_t tone_step_reserved_flag_c017;  /* c126 */
extern uint8_t tone_prev_count_c018;  /* c127 */
extern uint8_t tone_gap_count_small;  /* c128 */
extern uint32_t tone_gap_count_a_u32;  /* c129 */
extern uint32_t tone_gap_count_b_u32;  /* c12d */
extern uint16_t tone_start_tick_c022;  /* c131 */
extern uint16_t tone_gap_start_tick_c024;  /* c133 */
extern uint16_t tone_pulse_elapsed_ticks;  /* c135 */
extern uint16_t tone_gap_elapsed_ticks;  /* c137 */
extern uint8_t card_mult;  /* c139 */  /* unit multiplier {1,5,10,25} (mult_lut[(v&3)]) */
extern uint8_t des_key_c24c[][0x81];  /* c13a */  /* 0x81-byte DES key cache records, byte0 = ready */
extern uint8_t c654;  /* c542 */  /* bit0 = ... [inferred] */
extern uint8_t alt_digit_mode_flag;  /* c543 */
extern uint8_t alt_digit_timer_ticks;  /* c544 */  /* x10 = timer ticks */
extern uint8_t alt_digit_buf[4];  /* c545 */
extern uint8_t call_alt_digit_flag;  /* c549 */
extern uint8_t event_ring_next_slot;  /* c54a */  /* next event-ring slot, 0..99 */
extern uint8_t periph_msg_tx_accepted_flag;  /* c54b */  /* set to 1 after a frame is accepted for tx */
extern struct periph_msg_slot periph_msg_pool[2];  /* c54c */  /* peripheral message pool (PERIPH_MSG_SLOTS slots of 251 B) */
extern uint8_t card_active_family;  /* c742 */  /* 0x0f = none */
extern uint8_t trace_enabled;  /* c743 */
extern uint32_t trace_mark;  /* c744 */  /* saved cursor (set on route error) */
extern uint32_t trace_last;  /* c748 */  /* phys addr of last record */
extern uint32_t trace_start;  /* c74c */  /* phys addr of record 0 */
extern uint32_t trace_cursor;  /* c750 */  /* phys addr of next record */
extern uint16_t trace_idx;  /* c754 */  /* next record index */
extern uint8_t route_pending;  /* c756 */  /* a deferred message is waiting */
extern uint8_t *route_pending_msg;  /* c757 */
extern uint8_t route_cur;  /* c759 */  /* current endpoint, 0xf = none */
extern union route_pair_view route_pair;  /* c75a */  /* {a,b} per endpoint; {0xf,0xf} = unpaired */
extern uint8_t periph_reinit_active;  /* c77a */  /* 1 while periph_stack_reinit runs */
extern uint16_t desc_sweep_cursor;  /* c77b */  /* expire-sweep position */
extern uint8_t desc_cache_victim_rr;  /* c77d */  /* 0/1 round-robin eviction hint */
extern uint8_t b42_busy;  /* c77e */  /* 1 while a "cursor" wrapper runs (offsets come from desc.cursor) | bank_42 busy flag (cleared at init) */
extern uint8_t desc_pool_lock;  /* c77f */  /* nonzero = pool locked (gate fails) */
extern uint8_t bufchain_scratch_buf[];  /* c780 */
extern union class_rec4_view class_rec4;  /* c7e4 */  /* per-owner 4-byte record, template 5f85 */
extern union class_rec2_view class_rec2;  /* c834 */  /* per-owner 2-byte record, template 5f83 */
extern uint16_t desc_free_low_water;  /* c85c */  /* minimum free count seen */
extern uint16_t desc_free_count;  /* c85e */  /* free descriptors left */
extern struct desc_pool_table_s desc_pool_table;  /* c860 */  /* free-id ring head/tail (init 100,100) */
extern uint8_t desc_tag_counter;  /* c9f2 */  /* last allocation tag | rolling tag */
extern uint16_t b42_reply_ptr;  /* c9f3 */
extern uint8_t b42_busy2;  /* c9f5 */
extern uint8_t b42_in_handler;  /* c9f6 */  /* re-entrancy flag */
extern union b42_sess_view b42_sess;  /* c9f7 */  /* bank_42 session block (view struct b42_sess_t = b42_sess_cb07) */
extern a_rx_stash_t a_rxbuf;  /* c9fe */  /* hex-header stash: buf[0x15] + a_rxcount + a_can_run */
extern pchan_outq_t a_outq4;  /* ca15 */  /* queue 4 outbound, deliver = thunk 45:5028 */
extern pchan_outq_t a_outq3;  /* ca1a */  /* queue 3 outbound, deliver = thunk 45:5012 */
extern pchan_inq_t a_dataq_in;  /* ca1f */  /* queue 4 inbound (raw wire bytes), evmask 0x10 */
extern pchan_inq_t a_cmdq_in;  /* ca25 */  /* queue 3 inbound (opcodes f7/f8/f9), evmask 8 */
extern a_sess_blk_t a_session_blk;  /* ca2b */
extern union pchan_a_view pchan_a;  /* ca4d */  /* channel A session record (drivers/pchan_state.h); close_code_a..retry_count = cb5e..cb62 */
extern uint8_t b_rx_state;  /* ca53 */  /* 0 hunt / 1 data / 2 BCC / (else logs 0x1e) */
extern uint8_t b_rx_count;  /* ca54 */  /* raw wire bytes accumulated (limit <=0xfd; asm: incl. escape prefixes) */
extern uint8_t b_esc_pending;  /* ca55 */  /* unescape delay-line holds a byte */
extern uint8_t b_esc_byte;  /* ca56 */
extern uint8_t b_term;  /* ca57 */  /* terminator seen (0x17 / 0x03 / 0x04) */
extern uint8_t b_bcc;  /* ca58 */  /* running XOR checksum */
extern uint8_t b_rx_err;  /* ca59 */  /* frame error flag */
extern union bufh_view b_frame_h;  /* ca5a */  /* frame buffer chain being assembled */
extern pchan_outq_t b_outq4;  /* ca5e */  /* deliver = thunk 4b:5028 */
extern pchan_outq_t b_outq3;  /* ca63 */  /* deliver = thunk 4b:5012 */
extern pchan_inq_t b_dataq_in;  /* ca68 */  /* queue 4 inbound, evmask 4 */
extern pchan_inq_t b_cmdq_in;  /* ca6e */  /* queue 3 inbound, evmask 2 */
extern union b4e_hold_view b4e_hold;  /* ca74 */
extern union b4e_tx_pend_flag_view b4e_tx_pend_flag;  /* ca7e */
extern union pchan_b_view pchan_b;  /* ca88 */  /* channel B session record; tx_aux_flag/rx_state/rx_frame_count = cb9a/cb9c/cb9d */
extern uint16_t plink_tx_queue_record_ptr;  /* ca8e */
extern uint8_t plink_xfer_mode;  /* ca90 */
extern uint8_t plink_abort_state;  /* ca91 */
extern uint8_t plink_reset_phase;  /* ca92 */
extern uint8_t plink_event_counter;  /* ca93 */
extern uint8_t plink_txq_record_len;  /* ca94 */
extern union sm_cba5_dial_ctx_view sm_cba5_dial_ctx;  /* ca95 */  /* dial-string session context (call/dialtype.h) */
extern uint8_t dial_prefix_work_buf[0x18];  /* ca97 */  /* 0x18-byte prefix/number work string */
extern uint8_t dial_string_state;  /* caaf */  /* 0 idle, 1 starting, 2/3 running */
extern uint8_t dial_string_step;  /* cab0 */  /* task-0x28 state 0..0x17 */
extern uint8_t call_0d_substate;  /* cab1 */  /* new in 2.12: step of the call-state-0x0d engine */
extern uint8_t ram_u8_cab2;  /* cab2 */  /* new in 2.12: call-state-0x0d byte, cleared on entry (role unclear) */
extern uint8_t ram_u8_cab3;  /* cab3 */  /* new in 2.12: call-state-0x0d byte, cleared on entry (role unclear) */
extern uint8_t ram_u8_cab4;  /* cab4 */  /* new in 2.12: call-state-0x0d byte (2 while active, 0 after teardown) */
extern uint8_t ram_u8_cab5;  /* cab5 */  /* new in 2.12: call-state-0x0d parameter picked by a config nibble */
extern uint8_t ram_u8_cab6;  /* cab6 */  /* new in 2.12: byte cleared at boot (role unclear; next to dial_string_step) */
extern union card_slot_ctl_ptr_view card_slot_ctl_ptr;  /* cab7 */  /* current card slot control record (bank_5a) */
extern uint8_t card_asci0_rdr_copy;  /* cab9 */
extern uint8_t card_asci0_errmask;  /* caba */  /* STAT0 error bits treated as a good byte (0x20 = PE for inverse conv.) */
extern uint8_t card_asci0_stat_copy;  /* cabb */
extern struct card_ctx *card_atr_ctx;  /* cabc */  /* ATR receive context */
extern struct card_ctx *card_t0_ctx;  /* cabe */  /* T=0 exchange context */
extern struct card_ctx *card_t1_ctx;  /* cac0 */  /* T=1 exchange context */
extern uint8_t lrc_latch_a;  /* cac2 */
extern uint8_t lrc_latch_b;  /* cac3 */
extern uint8_t cardslot_active_flags[8];  /* cac4 */  /* 8 card-slot state bytes, 1 = active */
extern uint8_t lrec_prev_copy_a[0x10];  /* cacc */
extern union lrec_current_record_u lrec_prev_copy_b;  /* cadc */  /* previous line record, copy b (same layout as lrec_current_record) */
extern union lrec_current_record_u lrec_current_record;  /* caec */  /* current line-record (16 bytes) */
extern uint8_t cmd_slot_d_task_group;  /* cafc */
extern uint16_t cmd_slot_d_result;  /* cafd */
extern uint16_t cmd_slot_d_result_default;  /* caff */
extern uint8_t cmd_slot_c_task_group;  /* cb01 */
extern uint16_t cmd_slot_c_result_cc1a;  /* cb0c */
extern uint16_t cmd_slot_c_result_cc1c;  /* cb0e */
extern uint16_t cmd_slot_c_result_cc1e;  /* cb10 */
extern uint8_t cmd_slot_b_task_group;  /* cb12 */
extern uint16_t cmd_slot_b_result_cc21;  /* cb13 */
extern uint16_t cmd_slot_b_result_cc23;  /* cb15 */
extern struct cmd_entry *cmd_cursor;  /* cb17 */  /* current command table entry */
extern uint8_t cmd_req_len;  /* cb19 */  /* queued request length/aux */
extern uint8_t cmd_req_payload_buf[0x20];  /* cb1a */  /* queued request payload (up to 16 bytes) */
extern uint8_t cmd_req_code;  /* cb3a */  /* queued request code */
extern uint8_t cmd_init_mode;  /* cb3b */  /* mode passed to modreg_init_all */
extern uint8_t cmd_bus_lock_bitmap[7];  /* cb3c */
extern apdu_fn apdu_cont;  /* cb43 */  /* pending continuation (0 = none), a function addr */
extern uint8_t apdu_cmd_len;  /* cb45 */
extern struct apdu_cmd_buf_s apdu_cmd_buf;  /* cb46 */  /* copy of the incoming command (len in apdu_cmd_len) */
extern union apdu_u32_lo_u { uint32_t l; struct { uint16_t lo, hi; } w; } apdu_u32_lo;  /* cb6c */  /* /cc7d: 32-bit value stashed by slot5 handler | same 32-bit value as one store */
extern uint16_t sram_magic_cc86;  /* cb76 */
/* cc81?  heap_freelist : asm-only cell (no C access) */
extern uint8_t sys_stack_top;  /* cfc8 */  /* new in 2.12 (address): initial stack pointer; the stack grows down from here and the C heap (__heap_start) starts here */

/* ===== ROM constants (resident 0x0000-0x4FFF) referenced by address; role-neutral floor names ===== */
extern const uint8_t month_abbrev_tbl[];  /* 018e */

#endif /* GLOBALS_RAM_H */
