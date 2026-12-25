/* RAMCELLS.C -- the RAM map 8766-CC80 (BSS), CC85-CC87 (BSSZ).
   Every RAM cell of the range is defined once, in address order, the unused gaps as pad_XXXX arrays.
   The modules that use a cell see its declaration in GLOBALS.H.

   Layout: SLINK places BSS in link order, and with the ROM's link order at most 315 of the 1,010 cells of
   8766-CC80 could sit in a module that uses them, so the original kept its RAM as one map in address
   order (the period ram.c idiom); this unit reproduces it.  Where it lands:
     8766-CC80  the ordinary BSS, right after the C library's (ERRNO, MMU180, MALLOC at 86E6-8765;
                FW.LNK (BSS,start=86E6h)); this object is linked right after ABSSYMS
     CC85-CC87  BSSZ (zero-initialised), right after MALLOC's __freep/__heap_base (CC81-CC84;
                FW.LNK (BSSZ,start=0CC81h))

   SC180 lays a module's BSS out in REVERSE order of first declaration (headers included), so the block
   below declares every object of this file highest address first, before any header that declares it:
   do not reorder it, and keep cell declarations out of the headers included above it.

   Only the headers that define the cells' types are included, not GLOBALS.H: SC180 1.60d holds 3,903
   symbols per file (Fatal error 1027), and the whole map with every cell type already comes close.  A type
   that exists only inside a GLOBALS.H declaration is defined here with its cell.  Cell types are spelled
   by their typedef: `struct Config config_image;` (tag spelled like its typedef) would allocate nothing.
   */
#include "TYPES.H"
#include "APDUFN.H"
#include "NVHDR.H"
#include "PCHANQ.H"
#include "RAMBLKS.H"
#include "TCB.H"

/* early declarations, highest address first (see above) */
extern uint16_t sram_magic_cc86;
extern uint8_t pad_cc85;
extern uint8_t pad_cc7f[2];
extern union apdu_u32_lo_u apdu_u32_lo;
extern struct apdu_cmd_buf_s apdu_cmd_buf;
extern uint8_t apdu_cmd_len;
extern apdu_fn apdu_cont;
extern uint8_t cmd_bus_lock_bitmap[6];
extern uint8_t cmd_init_mode;
extern uint8_t cmd_req_code;
extern uint8_t cmd_req_payload_buf[0x20];
extern uint8_t cmd_req_len;
extern uint8_t cmd_busy_flags;
extern uint8_t cmd_cursor_state_flags;
extern struct cmd_entry *cmd_cursor;
extern uint16_t cmd_slot_b_result_cc23;
extern uint16_t cmd_slot_b_result_cc21;
extern uint8_t cmd_slot_b_task_group;
extern uint16_t cmd_slot_c_result_cc1e;
extern uint16_t cmd_slot_c_result_cc1c;
extern uint16_t cmd_slot_c_result_cc1a;
extern uint8_t pad_cc10[10];
extern uint8_t cmd_slot_c_task_group;
extern uint16_t cmd_slot_d_result_default;
extern uint16_t cmd_slot_d_result;
extern uint8_t cmd_slot_d_task_group;
extern union lrec_current_record_u lrec_current_record;
extern uint32_t cardslot_expiry_ref_u32;
extern uint8_t lrec_number_field[0xa];
extern uint8_t pad_cbeb[1];
extern uint8_t lrec_prev_copy_b[1];
extern uint8_t lrec_prev_copy_a[0x10];
extern uint8_t cardslot_active_flags[8];
extern uint8_t lrec_valid_flag;
extern uint8_t cardslot_timestamp_valid_flag;
extern uint8_t lrc_latch_b;
extern uint8_t lrc_latch_a;
extern uint8_t pad_cbcc[2];
extern struct card_ctx *card_t1_ctx;
extern struct card_ctx *card_t0_ctx;
extern struct card_ctx *card_atr_ctx;
extern uint8_t card_asci0_stat_copy;
extern uint8_t card_asci0_errmask;
extern uint8_t card_asci0_rdr_copy;
extern union card_slot_ctl_ptr_view card_slot_ctl_ptr;
extern uint8_t dial_string_step;
extern uint8_t dial_string_state;
extern uint8_t dial_prefix_work_buf[0x18];
extern union sm_cba5_dial_ctx_view sm_cba5_dial_ctx;
extern uint8_t plink_txq_record_len;
extern uint8_t plink_event_counter;
extern uint8_t plink_reset_phase;
extern uint8_t plink_abort_state;
extern uint8_t plink_xfer_mode;
extern uint16_t plink_tx_queue_record_ptr;
extern union pchan_b_view pchan_b;
extern union b4e_tx_pend_flag_view b4e_tx_pend_flag;
extern union b4e_hold_view b4e_hold;
extern pchan_inq_t b_cmdq_in;
extern pchan_inq_t b_dataq_in;
extern pchan_outq_t b_outq3;
extern pchan_outq_t b_outq4;
extern union bufh_view b_frame_h;
extern uint8_t b_rx_err;
extern uint8_t b_bcc;
extern uint8_t b_term;
extern uint8_t b_esc_byte;
extern uint8_t b_esc_pending;
extern uint8_t b_rx_count;
extern uint8_t b_rx_state;
extern union pchan_a_view pchan_a;
extern a_sess_blk_t a_session_blk;
extern pchan_inq_t a_cmdq_in;
extern pchan_inq_t a_dataq_in;
extern pchan_outq_t a_outq3;
extern pchan_outq_t a_outq4;
extern a_rx_stash_t a_rxbuf;
extern union b42_sess_view b42_sess;
extern uint8_t b42_in_handler;
extern uint8_t b42_busy2;
extern uint16_t b42_reply_ptr;
extern uint8_t desc_tag_counter;
extern struct desc_pool_table_s desc_pool_table;
extern uint16_t desc_free_count;
extern uint16_t desc_free_low_water;
extern union class_rec2_view class_rec2;
extern union class_rec4_view class_rec4;
extern uint8_t bufchain_scratch_buf[100];
extern uint8_t desc_pool_lock;
extern uint8_t b42_busy;
extern uint8_t desc_cache_victim_rr;
extern uint16_t desc_sweep_cursor;
extern uint8_t periph_reinit_active;
extern union route_pair_view route_pair;
extern uint8_t route_cur;
extern uint8_t *route_pending_msg;
extern uint8_t route_pending;
extern uint16_t trace_idx;
extern uint32_t trace_cursor;
extern uint32_t trace_start;
extern uint32_t trace_last;
extern uint32_t trace_mark;
extern uint8_t trace_enabled;
extern uint8_t card_active_family;
extern struct periph_msg_slot periph_msg_pool[2];
extern uint8_t periph_msg_tx_accepted_flag;
extern uint8_t event_ring_next_slot;
extern uint8_t call_alt_digit_flag;
extern uint8_t alt_digit_buf[4];
extern uint8_t alt_digit_timer_ticks;
extern uint8_t alt_digit_mode_flag;
extern uint8_t c654;
extern uint8_t des_key_c24c[8][0x81];
extern uint8_t card_mult;
extern uint32_t call_charge_adjust_u32;
extern uint8_t periph_retry_loop_count;
extern uint16_t tariff_code_word;
extern uint8_t all_clear_pending;
extern uint8_t pad_c241[2];
extern uint8_t b4e_abort_pending_flag;
extern uint8_t ram_u8_c23f;
extern uint8_t ram_u8_c23e;
extern uint8_t b4e_event_flag_c23d;
extern uint8_t ram_u8_c23c;
extern uint8_t ram_u8_c23b;
extern uint8_t ram_u8_c23a;
extern uint8_t b4e_state_c239;
extern uint8_t pad_c237[2];
extern uint8_t ram_u8_c236;
extern uint8_t ram_u8_c235;
extern uint16_t b4e_txq_write_mark;
extern uint16_t ram_u16_c231;
extern uint16_t ram_u16_c22f;
extern uint16_t ram_u16_c22d;
extern uint16_t hook_vec_ptr_1;
extern uint16_t hook_countdown;
extern uint16_t ram_u16_c227;
extern uint16_t ram_u16_c225;
extern uint16_t b4e_txq_pending_bytes;
extern uint16_t ram_u16_c221;
extern uint16_t ram_u16_c21f;
extern uint8_t ram_u8_c21e;
extern uint8_t ram_u8_c21d;
extern uint16_t ram_u16_c21b;
extern uint16_t ram_u16_c219;
extern uint16_t b4e_txq_read_ptr;
extern uint16_t b4e_txq_write_ptr;
extern uint16_t hook_vec_ptr_3;
extern uint16_t ram_u16_c211;
extern uint16_t ram_u16_c20f;
extern uint16_t hook_vec_ptr_2;
extern uint8_t b4e_link_txq_base[2];
extern struct b3 n0_c208;
extern struct b3 n0_c205;
extern uint16_t uart1_open_param_word1;
extern uint16_t uart1_open_param_word0;
extern uint8_t uart1_open_options;
extern uint8_t uart1_open_flag_c1ff;
extern uint8_t uart1_open_cfg_param;
extern uint16_t uart1_open_cfg_c1fc;
extern uint8_t uart1_open_cfg_c1fb;
extern uint16_t uart1_open_cfg_c1f9;
extern uint8_t uart1_open_cfg_c1f8;
extern uint8_t uart1_tx_busy;
extern uint16_t tx_remaining;
extern uint16_t tx_sent;
extern uint32_t tx_ptr;
extern uint8_t tx_chunk_len;
extern uint8_t uart1_tx_buf_ptr[0x20];
extern uint8_t pad_c1a2[44];
extern uint8_t uart1_buf_base_ptr[0x100];
extern union rx_rd_u rx_rd;
extern union rx_wr_u rx_wr;
extern uint8_t rx_status;
extern uint8_t rx_full;
extern uint8_t rx_signalled;
extern uint8_t asci1_hook_reload;
extern uint8_t asci1_rx_err_acc;
extern uint8_t asci1_rx_err_latched;
extern uint16_t tx_count;
extern uint8_t *tx_next;
extern uint8_t pad_c093[1];
extern uint8_t ram_byte_c092;
extern uint16_t asci1_hook_countdown;
extern uint16_t ram_word_c08e;
extern uint16_t ram_word_c08c;
extern uint8_t pad_c08a[2];
extern uint16_t ram_word_c088;
extern uint16_t ram_word_c086;
extern uint8_t pad_c082[4];
extern uint16_t ram_word_c080;
extern uint16_t ram_word_c07e;
extern uint8_t uart1_ring_buf_c06a[20];
extern uint8_t uart1_ring_buf_c056[20];
extern void (*asci1_tx_vec_c054)(void);
extern void (*asci1_rx_vec_c052)(void);
extern uint8_t vfd_bringup_stage;
extern uint8_t pad_c050[1];
extern uint8_t ncc_rec_tab_a_cursor;
extern uint8_t pad_c04e[1];
extern uint8_t craft_error_count_clear;
extern uint8_t pad_c04b[2];
extern union nvram_time_window_ref_u nvram_time_window_ref;
extern uint8_t pad_c046[1];
extern uint8_t wdog_miss_count;
extern uint8_t wdog_kick_flag;
extern uint8_t sched_flags_c043;
extern uint32_t os_tick32;
extern uint16_t os_tick;
extern uint8_t isr_flag_c03c;
extern uint8_t pad_c039[3];
extern uint8_t ctx_nest_level;
extern uint8_t pad_c035[3];
extern union ring_flags_u ring_flags;
extern uint8_t crit_nest;
extern uint8_t terminal_cond;
extern uint16_t sram_integrity_magic;
extern uint8_t periph_xfer_outbound_flag;
extern uint8_t periph_hw_busy_flag;
extern uint8_t periph_link_mode;
extern uint8_t periph_handshake_retry_count;
extern uint8_t periph_sub_state;
extern uint16_t tone_gap_elapsed_ticks;
extern uint16_t tone_pulse_elapsed_ticks;
extern uint16_t tone_gap_start_tick_c024;
extern uint16_t tone_start_tick_c022;
extern uint32_t tone_gap_count_b_u32;
extern uint32_t tone_gap_count_a_u32;
extern uint8_t tone_gap_count_small;
extern uint8_t tone_prev_count_c018;
extern uint8_t tone_step_reserved_flag_c017;
extern uint8_t tone_gap_active_flag;
extern uint8_t tone_gap_ok_flag;
extern uint8_t tone_pulse_seen_flag;
extern uint8_t call_display_toggle_flag;
extern uint8_t call_charge_update_pending_flag;
extern uint8_t track2_pack_lo_nibble;
extern uint8_t track2_pack_hi_nibble[1];
extern uint8_t task_event_handle_c00f;
extern evgrp23_t event_grp23;
extern evgrp0_t event_grp0;
extern uint8_t pad_c009[2];
extern union timer_now_u timer_now;
extern union dl_schedule_timer_arg_u dl_schedule_timer_arg;
extern union rtc_date_time_bytes_u rtc_date_time_bytes;
extern uint8_t rtc_epoch_convert_status;
extern Tcb task_table[0x36];
extern uint8_t timer_table_base[225];
extern uint8_t pad_ba01[8];
extern uint16_t ctx_stack_ptr;
extern Tcb *cur_tcb;
extern uint8_t event_error_count;
extern uint8_t craft_install_check_code;
extern uint16_t terminal_cond_msg_id;
extern uint8_t port41_out_shadow;
extern uint8_t eeprom_ctrl_shadow;
extern uint8_t ctrl43_out_shadow;
extern uint8_t port63_out_shadow;
extern uint8_t card_c0_shadow;
extern uint8_t card_bus_c1_shadow;
extern uint8_t card_power_status_flags;
extern uint8_t card_c3_shadow;
extern uint8_t pad_b9ef[2];
extern union dla_handoff_pending_b_u dla_handoff_pending_b;
extern uint16_t ncc_link_event_flags;
extern uint8_t ncc_link_event_code;
extern uint8_t ncc_tx_record_loop_counter;
extern uint8_t dla_handoff_pending_a;
extern uint8_t ncc_next_tx_type;
extern uint8_t ncc_tx_build_flags;
extern uint16_t ncc_provision_rec_len;
extern uint16_t ncc_session_timeout_ticks;
extern uint8_t ncc_tx_suppress_flag;
extern uint8_t ncc_call_req_active_flag;
extern uint8_t ncc_call_event_counter;
extern uint8_t ncc_call_idle_counter_b;
extern uint8_t ncc_ring_record_index;
extern uint8_t ncc_cdr_pending_bits;
extern uint8_t pad_b9d6[6];
extern uint8_t ncc_msg_record_flag_buf[5];
extern uint16_t ncc_queue_slot_match_word2;
extern uint8_t pad_b9ce[1];
extern uint8_t ncc_queue_slot_match_byte;
extern uint8_t pad_b9cc[1];
extern uint16_t ncc_queue_slot_match_word;
extern uint8_t pad_b9c9[1];
extern uint8_t ncc_record_b9c8_base;
extern uint8_t hook_count_flags_b9c7;
extern uint16_t config_checksum_stored_2;
extern uint16_t config_checksum_stored_1;
extern uint8_t cfg_call_retry_limit;
extern uint8_t line_call_status_flags_2;
extern uint8_t line_call_status_flags_b9c0;
extern uint8_t slot_cfg_b9b1[5][3];
extern uint8_t pad_b9af[2];
extern uint16_t cfg_line_dial_evt_flags_c;
extern uint8_t pad_b9ab[2];
extern uint16_t cfg_dtmf_evt_flags;
extern uint16_t cfg_line_dial_evt_flags_b;
extern uint16_t cfg_line_dial_evt_flags_a;
extern uint16_t cfg_task_evt_flags_2;
extern uint16_t cfg_task_evt_flags_1;
extern uint8_t ncc_speed_flag;
extern uint8_t pad_b690[784];
extern uint16_t pchan_b_rx_threshold;
extern uint16_t pchan_b_tx_threshold_b;
extern uint16_t pchan_b_tx_threshold_a;
extern uint16_t pchan_b_rx_evt_flags_4;
extern uint16_t pchan_b_rx_limit;
extern uint16_t pchan_b_rx_evt_flags_2;
extern uint16_t pchan_b_tx_evt_flags;
extern uint8_t pad_b681[1];
extern uint8_t b_data_timeout;
extern uint8_t pchan_b_rx_count_max_alt;
extern uint8_t pchan_b_rx_count_max;
extern uint16_t pchan_a_task_evt_flags_4;
extern uint16_t pchan_a_task_evt_flags_3;
extern uint16_t pchan_a_task_evt_flags_2;
extern uint16_t pchan_a_task_evt_flags_1;
extern uint8_t pchan_a_window_divisor_b;
extern uint8_t pchan_a_window_divisor_a;
extern uint16_t pchan_a_window_max;
extern uint8_t pchan_a_session_limit_b;
extern uint8_t pchan_a_session_limit_a;
extern struct t3_b42 g_b66d;
extern struct t3_b42 g_b66a;
extern uint16_t pchan_endpoint_cmd_ctx_p2;
extern uint8_t pchan_endpoint_cmd_ctx_p1[0x24];
extern uint8_t uart1_asci_hook_arg_b;
extern uint8_t uart1_asci_hook_arg_a;
extern uint8_t desc_sweep_batch;
extern uint32_t desc_expire_ticks;
extern uint16_t desc_sweep_period;
extern uint8_t pad_b61b[32];
extern uint16_t stat_counter_tab[0xe];
extern uint8_t pad_b5bb[68];
extern uint32_t trn_amount_a;
extern uint8_t pad_b5b1[6];
extern uint8_t desc_sweep_enable;
extern uint8_t dl_settings_field_b590[0x20];
extern uint8_t dl_settings_field_b570[0x20];
extern uint8_t dl_misc_word_b56f;
extern uint8_t dl_misc_pair_buf[2];
extern uint8_t hook_count_limit_b56c;
extern uint8_t dl_settings_field_b566[6];
extern uint8_t dl_settings_field_b55f[7];
extern uint8_t dl_misc_byte_b55e;
extern uint8_t dl_misc_fields_buf[10];
extern uint8_t dl_schedule_base_time[6];
extern uint8_t dl_settings_byte_b54d;
extern uint8_t pad_b549[4];
extern struct rent *audit_rec_cursor;
extern uint32_t provision_table_value_b543;
extern uint8_t timer_event_flags;
extern uint8_t call_record_snapshot_buf[0x17];
extern uint8_t pad_b51e[13];
extern uint16_t call_charge_seq_counter;
extern uint8_t cdr_card_slot_aux_byte;
extern uint8_t cdr_call_mode_code;
extern union cdr_pin_digits_rec_u cdr_pin_digits_rec;
extern uint8_t pad_b516[2];
extern union cdr_card_digits2_rec_u cdr_card_digits2_rec;
extern union cdr_card_bin_rec_u cdr_card_bin_rec;
extern uint8_t cdr_card_const_rec[2];
extern uint8_t cdr_card_digits_rec[0xa];
extern uint8_t cdr_call_record_byte;
extern union dial_digits_u dial_digits;
extern uint8_t cdr_accum_state_flags;
extern uint8_t ram_u8_b4f7;
extern uint8_t pad_b4e9[14];
extern uint8_t auth_stage[8];
extern uint8_t call_setup_sel_index;
extern uint8_t ncc_call_req_pending_flag;
extern uint8_t pad_b4dc[3];
extern struct boot_state_tab_master_s boot_state_tab_master;
extern struct boot_state_tab_copy_c_s boot_state_tab_copy_c;
extern union ncc_input_status_rec_u ncc_input_status_rec;
extern struct boot_state_tab_copy_b_s boot_state_tab_copy_b;
extern uint8_t ncc_req10_timestamp[6];
extern uint8_t ncc_session_flag_b4a9;
extern uint8_t ncc_tx_slot_sel;
extern uint8_t ncc_call_reason_code_copy;
extern uint8_t ncc_req11_timestamp[4];
extern uint8_t ncc_session_flag_b4a2;
extern uint8_t pad_b4a0[2];
extern uint8_t call_rec_pub_flags;
extern uint8_t opt0_latched_flag;
extern uint8_t call_mode_param_b49d[1];
extern uint8_t call_rec_pub_route_index;
extern uint8_t call_rec_pub_date6[6];
extern uint8_t pad_b48e[8];
extern union call_rec_dial_digits_u call_rec_dial_digits;
extern uint8_t call_rec_pub_flag_bit1;
extern uint8_t call_rec_pub_tmp_byte;
extern uint8_t call_rec_pub_const_3f;
extern uint8_t cfg_ram_block[0x60];
extern uint8_t ncc_session_tx_flag;
extern uint16_t cfg_ram_init_magic;
extern union ncc_record_b40a_base_u ncc_record_b40a_base;
extern uint8_t periph_crc16_result[2];
extern uint8_t pad_b407[1];
extern union cdr_call_record_buf_u cdr_call_record_buf;
extern struct cdr_open_record_buf_s cdr_open_record_buf;
extern union call_stats_record_buf_u call_stats_record_buf;
extern uint8_t startup_rec_b2db_buf[0x64];
extern uint8_t index_image_valid;
extern union rec_b2d8_hdr_u rec_b2d8_hdr;
extern union rec_b2d6_hdr_u rec_b2d6_hdr;
extern union call_stats_record_ptr_u call_stats_record_ptr;
extern union rec_b2d2_hdr_u rec_b2d2_hdr;
extern uint8_t pad_b2c0[18];
extern uint32_t plk_tail_result_dword;
extern uint8_t craft_ncc_num2_tail[4];
extern uint8_t craft_ncc_num2_head[6];
extern uint8_t craft_ncc_num1_tail[4];
extern uint8_t craft_ncc_num1_head[6];
extern union craft_tel_number_rec_u craft_tel_number_rec;
extern uint8_t ram_u8_b2a2[1];
extern uint8_t ram_u8_b2a0[2];
extern uint8_t plk_tail_flags;
extern union card_type_tbl_view card_type_tbl;
extern uint16_t card_type_nibble_tbl[0x22];
extern m54_s8 rate_tbl_ad8b[10];
extern uint8_t rate_class_bitfield_tbl[0x10];
extern uint8_t key_tab_ad3b[8][8];
extern uint8_t pad_acc4[119];
extern uint16_t node_acc2_unused;
extern union line_records_view line_records;
extern uint8_t pad_aaf9[4];
extern uint8_t call_tone_step_hold_b;
extern uint8_t call_tone_step_delay_f7;
extern uint8_t call_tone_step_offset_f6;
extern uint8_t call_tone_step_delay_f5;
extern uint8_t call_tone_step_hold_a;
extern uint16_t line_current_loss_limit;
extern uint16_t card_async_timeout_e;
extern uint16_t card_async_timeout_d;
extern uint16_t card_async_timeout_c;
extern uint16_t card_task27_arg_b;
extern uint16_t card_task27_arg_a;
extern uint8_t periph_txq_option_flags;
extern uint8_t dial_class_entry_default;
extern uint8_t latch_limit_aae5;
extern uint8_t latch_limit_aae4;
extern uint8_t dial_number_len_param_a;
extern uint8_t call_alloc_suppress_flags;
extern uint8_t dial_class_entry_type2;
extern uint8_t dial_number_len_param_b;
extern uint8_t call_event_flags;
extern uint8_t ncc_call_event_limit_b;
extern uint8_t ncc_call_event_limit_a;
extern uint8_t dial_flag_interval_cfg;
extern uint8_t line_call_step_retry_limit;
extern uint8_t ncc_tx_gate_enable_cfg;
extern uint16_t call_dispatch_timer_ticks_b;
extern uint16_t call_dispatch_timer_ticks_a;
extern uint8_t call_tone_step_arg_aad5;
extern uint8_t call_event_cnt_limit;
extern uint8_t call_phase_flags_aad3;
extern uint8_t pad_aad2[1];
extern uint16_t periph_txq_frame_checksum_word;
extern uint16_t call_prompt_timer_value;
extern uint8_t prompt_option_flags_aacd;
extern union ledger_aaca_u ledger_aaca;
extern uint8_t ui_call_screen_flags;
extern uint8_t coin_escrow_cfg_bits;
extern uint8_t rate_msg_option_flags;
extern uint8_t pad_aac3[4];
extern uint8_t dial_class_entry_type4;
extern uint8_t dial_class_entry_type3;
extern uint8_t pad_aac0[1];
extern uint8_t call_charge_tick_limit;
extern uint8_t call_mode_flags_aabe;
extern uint8_t config_sel_aabd;
extern uint8_t config_sel_byte_hi_aabc;
extern uint8_t config_sel_byte_lo_aabb;
extern uint8_t call_task26_timer_units;
extern uint8_t call_dial_flags_aab9;
extern uint8_t call_cfg_flag_aab8;
extern uint8_t aab7_mode;
extern uint8_t dial_option_flags_aab6;
extern uint8_t dial_pack_flags_aab5;
extern uint8_t call_event_seq_limit;
extern uint8_t pad_aab3[1];
extern uint8_t menu_gate_cfg_block_cmd;
extern uint8_t menu_gate_crc_in_a;
extern uint8_t pad_aab0[1];
extern uint8_t menu_gate_crc_in_b;
extern uint8_t pad_a9c3[236];
extern uint8_t rate_msg_start_cond_a9c2;
extern uint8_t pad_a8d3[239];
extern uint8_t rate_msg_start_cond_a8d2;
extern uint8_t rate_msg_entries[4];
extern uint8_t pad_a8ca[4];
extern uint16_t call_tone_step_delay_c8;
extern uint16_t aux_dev_threshold_b_cfg;
extern uint16_t call_aux_task10_arg;
extern uint16_t call_task9_default_timeout;
extern uint16_t call_task9_timeout_d;
extern uint8_t pad_a8be[2];
extern uint16_t rate_msg_task_arg_a8bc;
extern uint16_t call_task9_timeout_c;
extern uint16_t call_task9_timeout_b;
extern uint16_t call_alt_dial_ticks_b;
extern int16_t prompt_threshold_a8b4;
extern int16_t prompt_threshold_hi_a8b2;
extern uint16_t ui_call_screen_word_src_b;
extern uint16_t ui_call_screen_word_src_a;
extern uint16_t task1c_flags_arg;
extern uint16_t call_setup_task9_timeout_a;
extern uint16_t ui_call_screen_task_flags_c;
extern uint16_t call_alt_dial_ticks_a;
extern uint8_t pad_a8a4[2];
extern uint16_t ui_call_screen_task_flags_b;
extern uint8_t ui_tick_step_limit;
extern uint16_t ui_call_screen_task_flags_a;
extern uint16_t ui_task_flags_arg;
extern uint16_t service_msg_language_timeout;
extern uint16_t ui_input_timeout_ticks;
extern uint8_t pad_a897[2];
extern uint16_t aux_dev_threshold_a_cfg;
extern uint16_t call_setup_timeout;
extern uint16_t ui_menu_timeout_b_ticks;
extern uint16_t ui_task14_arg_a88f;
extern uint16_t ui_slot_task_arg_a88d;
extern uint16_t ui_menu_timeout_ticks;
extern uint16_t ui_secondary_slot_timeout;
extern uint16_t ui_msg_0f_timeout;
extern uint8_t pad_a87b[12];
extern uint8_t dial_prefix_c_packed[4];
extern uint8_t dial_prefix_b_packed[4];
extern uint8_t dial_prefix_a_packed[4];
extern uint16_t hw_input2_timer_ticks;
extern uint8_t pad_a86c[1];
extern uint8_t dla_handoff_limit_a86b;
extern uint8_t ncc_cfg_param;
extern uint8_t ncc_cfg_asci1_tx_param;
extern uint8_t dial_select_flags;
extern uint8_t pad_a863[5];
extern uint8_t access_code_stored[4];
extern union route_entry_pool_u route_entry_pool;
extern uint8_t tariff_load_flags;
extern uint8_t pad_a5a3[15];
extern uint8_t call_mode_flag_a5a2;
extern uint8_t call_type_gate_flag;
extern uint8_t call_commit_flag;
extern uint8_t call_mode_value_tbl[6];
extern uint16_t dial_length_limit_a598;
extern uint16_t dialstr_task_timeout;
extern uint8_t call_state_fill_byte;
extern uint8_t dial_send_key_code;
extern uint8_t call_dial_match_flags;
extern uint8_t pad_a585[14];
extern uint16_t call_rate_threshold;
extern uint8_t pad_a581[2];
extern int32_t stats_blk_total_limit;
extern uint16_t stats_blk_count_limit;
extern uint16_t stats_counter_limit;
extern uint16_t provision_percent_a577;
extern uint8_t coin_unit_flags_tab[0x10];
extern uint16_t stats_count_increment_table[0x10];
extern int16_t charge_increment_table[0x10];
extern uint8_t pad_a519[14];
extern union rec33_table_view rec33_table;
extern uint8_t rate_triple_2[3];
extern uint8_t rate_triple_1[3];
extern union rate_triple_0_u rate_triple_0;
extern uint8_t pad_a0c7[8];
extern uint8_t msg_record_bytes_a0c6[1];
extern uint8_t ram_u8_a0c5[1];
extern uint8_t ram_u8_a0c3[2];
extern uint8_t pad_a0aa[25];
extern uint8_t call_input_mode_src;
extern uint8_t tariff_cmd_table_buf[0x198];
extern uint8_t ring_big_buf[0x3c9];
extern union table_ack_ring_view table_ack_ring;
extern uint8_t ring_rec_index_image[0x18];
extern union ncc_maint_queue_view ncc_maint_queue;
extern union ncc_alarm_queue_view ncc_alarm_queue;
extern uint8_t ring_rec_pending_class25[0x18];
extern uint8_t ring_rec_pending_class38[0x18];
extern union cdr_list_ring_view cdr_list_ring;
extern uint8_t ncc_slot_table[384];
extern uint8_t cdr_pending_flag_991f;
extern uint8_t pad_98c9[86];
extern uint8_t cdr_flags_98c8;
extern uint8_t call_snapshot_aux_buf[0x19];
extern uint8_t call_card_digits_backup[0x14];
extern uint8_t call_dial_digits_snapshot[0xb];
extern uint8_t cdr_record_snapshot[2];
extern uint8_t call_card_digits_snapshot[0xb];
extern int32_t cardslot_time_rounded;
extern uint8_t call_input_mode;
extern uint8_t call_input_flag_987d;
extern uint8_t ncc_rec_tab_b_cursor;
extern uint16_t craft_install_clear_987a;
extern uint8_t provision_param_9879;
extern uint8_t tone_param_9878;
extern uint8_t ram_u8_9877;
extern uint8_t ram_u8_9876;
extern union ram_9872_u prov_checksum_shadow;
extern uint8_t ncc_provision_flags;
extern uint8_t table_entry_scratch_20[0x14];
extern uint8_t call_mode_flags_985c;
extern uint8_t ui_mode_phase_request;
extern uint8_t call_phase;
extern union ncc_dla_state_flags_u ncc_dla_state_flags;
extern uint8_t terminal_status;
extern uint8_t terminal_status_shadow;
extern union ui_cardslot_flags_u ui_cardslot_flags;
extern union term_fault_word_b_u term_fault_word_b;
extern union term_fault_word_a_u term_fault_word_a;
extern uint16_t cdr_seq_counter;
extern uint8_t ncc_retry_index;
extern uint8_t stats_commit_state;
extern uint8_t call_charge_commit_state;
extern uint8_t hw_input3_sense_level;
extern uint8_t timer_hw_input_sense_level;
extern union craft_status_bytes_u craft_status_bytes;
extern uint8_t dla_handoff_flags;
extern uint8_t config_sel_msg_current;
extern uint8_t config_sel_changed_flag;
extern uint8_t craft_session_active;
extern uint8_t cdr_pending_flags_983c;
extern uint8_t stats_block_dirty_flags;
extern uint16_t stats_backup_commit_seq;
extern union stats_blk_ptr_view stats_blk_ptr;
extern uint8_t stats_block_tail_7b[7];
extern uint8_t tariff_load_state;
extern uint16_t rate_midcall_word_982d;
extern uint16_t msg_w_982b;
extern uint16_t call_msg_offset_unaligned;
extern uint8_t call_tariff_prime_flag;
extern uint16_t rate_midcall_word_9826;
extern uint16_t call_tariff_rate_amount;
extern uint16_t rate_midcall_word_9822;
extern uint8_t tariff_mode;
extern uint16_t rate_midcall_word_981f;
extern struct tar_ctx tariff_ctx;
extern uint16_t rate_midcall_work_word;
extern uint8_t pad_980c[5];
extern uint16_t rate_midcall_word_a;
extern uint16_t call_timing_word_b;
extern uint16_t call_timing_word_a;
extern uint8_t call_timing_block[1];
extern struct tariff_step_work_blk_s tariff_step_work_blk;
extern union tariff_rec_read_view tariff_rec_read;
extern struct rec9 tariff_rec_cur;
extern uint8_t tariff_flag_bits_97e4[1];
extern union b_97e2_u tariff_cmd_code_cur;
extern union rate_elt_cur_view rate_elt_cur;
extern uint8_t rate_adjust_flags;
extern union tariff_blk2_view tariff_blk2;
extern uint8_t rate_last_adj_mode;
extern uint8_t rate_last_adj_b;
extern uint8_t rate_last_adj_a;
extern uint8_t pad_97bc[6];
extern union tariff_blk1_view tariff_blk1;
extern uint8_t ncc_tx_pending_flag;
extern struct config_rec config_image;
extern uint8_t ncc_busy_flag_970b;
extern uint8_t boot_stage_flags;
extern uint8_t terminal_status_phase;
extern uint8_t service_limited_flag;
extern uint8_t service_msg_prev_code;
extern uint8_t service_msg_code;
extern uint8_t svc_fault_clear_due;
extern uint8_t card_async_event_flag;
extern uint8_t line_current_loss_tick_count;
extern union line_current_loss_cnt_u line_current_loss_cnt;
extern uint8_t pad_9700[1];
extern uint8_t swipe_rx_enable_alt;
extern uint8_t ram_96fe;
extern uint8_t swipe_sensor_any;
extern uint8_t swipe_sensor_p40b1;
extern uint8_t card_cmd_enable_flag;
extern uint8_t swipe_rx_err_bits;
extern uint8_t swipe_event_count;
extern uint8_t swipe_rx_validate_flags;
extern uint8_t swipe_rx_fs_idx;
extern uint8_t swipe_rx_es_idx;
extern uint8_t swipe_es_retry_count;
extern uint8_t swipe_validate_flag_a;
extern uint8_t swipe_rx_dir_mode;
extern uint8_t swipe_dma_prev_count;
extern uint8_t swipe_rx_event_class;
extern uint8_t swipe_char_buf_fresh_flag;
extern uint8_t swipe_same_count_agree;
extern uint8_t *swipe_sample_rd_ptr;
extern uint8_t *swipe_char_wr_ptr;
extern uint8_t swipe_sample_buf[0xff];
#ifdef MODS_SLE4442
extern uint8_t sle_card_active;
extern uint8_t sle_card_atr[4];
extern uint8_t pad_95c9[35];
#else
extern uint8_t pad_95c4[40];
#endif
extern uint8_t swipe_char_buf[0x28];
extern uint8_t swipe_rx_status_code;
extern uint8_t swipe_rx_enable;
extern uint8_t pad_9599[1];
extern union rx_9597_state_u rx_9597_state;
extern uint8_t ram_u8_9596;
extern uint8_t card_trailing_digits_4[4];
extern union card_bin_9590_u card_bin_9590;
extern union swipe_expiry_u swipe_expiry_word;
extern union swipe_dma_phys_addr_acc_u swipe_dma_phys_addr_acc;
extern uint8_t call_card_charge_substate;
extern uint8_t swipe_active_flag;
extern uint8_t call_input_wait_flag;
extern uint8_t dial_pack_flags_9586;
extern uint16_t swipe_track2_pack_word;
extern uint8_t line_sub;
extern uint8_t dial_pack_state_9582;
extern uint8_t card_digits[0xa];
extern uint8_t card_status_record_buf[0xa];
extern uint8_t card_swipe_field_buf[0x14];
extern uint8_t call_card_digits_out[0x18];
extern uint8_t card_slot_aux_byte;
extern uint8_t call_flags_9540;
extern uint8_t dial_pack_flag_953f;
extern uint8_t card_digit_field_11[0xc];
extern uint8_t pad_952f[4];
extern uint8_t call_alt_digit_src[1];
extern uint8_t call_period_timer_armed;
extern uint8_t call_flags_952c;
extern uint8_t call_line_rec_in_use;
extern uint8_t call_state;
extern uint8_t dial_digit_save_buf[0x34];
extern uint16_t dial_digit_save_head_ptr;
extern uint8_t call_digit_appended_flag;
extern uint8_t call_coin_route_pending;
extern uint8_t call_dial_digit_flag;
extern uint8_t coin_class_idx;
extern uint8_t *dial_digit_cursor;
extern uint8_t dial_digit_buf[0x34];
extern union route_scratch_a_u route_scratch_a;
extern uint8_t pad_9484[2];
extern uint8_t route_triple_b[3];
extern uint8_t route_triple_a[3];
extern uint8_t call_dial_buf_saved_flag;
extern uint8_t dial_matched_entry_idx;
extern uint8_t ram_947b;
extern uint8_t pad_9477[4];
extern uint8_t dial_valid_flag_9476;
extern uint8_t call_mode_busy_flag;
extern uint8_t call_open_count_a;
extern uint8_t cnt_9473;
extern uint8_t call_phase_valid_flags;
extern uint8_t ui_call_screen_tab_index;
extern uint8_t ui_call_screen_state;
extern uint8_t cdr_field_946e[2];
extern uint8_t cdr_field_ptr_946c[2];
extern uint8_t pad_9469[3];
extern uint8_t cdr_flags_9468;
extern uint8_t call_msg_flags;
extern uint8_t call_flags_9466;
extern uint8_t call_mode_9465;
extern uint8_t call_mode_flags_9464;
extern uint8_t call_flags_a;
extern uint8_t call_sub_state;
extern uint8_t dial_parse_result;
extern uint8_t dial_match_entry_idx;
extern union route_list_u route_list;
extern uint8_t route_list_count;
extern union line_rec_cur_ptr_view line_rec_cur_ptr;
extern uint8_t dial_match_pos;
extern uint8_t dial_match_flags;
extern struct call_route_hdr_s call_route_hdr;
extern struct match_result call_class_a;
extern uint8_t call_digits_fed_count;
extern uint8_t call_state_next_code;
extern uint8_t call_pin_digits_remaining;
extern uint8_t call_hold_pending_flag;
extern uint8_t pin_buf[4];
extern uint8_t ram_9432;
extern uint8_t call_state_m_9431_clear;
extern uint16_t ram_u16_942f;
extern uint8_t call_mode_sel_code;
extern uint8_t call_mode_sel_src;
extern uint8_t dial_class_flags_942c;
extern uint8_t call_mode_arg_942b;
extern uint8_t card_type_idx;
extern uint8_t card_slot_idx;
extern uint8_t dial_class_variant;
extern union carrier_code_nibbles_u carrier_code_nibbles;
extern uint8_t call_route_index_sel;
extern uint8_t dial_class_enable_flag;
extern uint8_t call_dial_rec_byte;
extern uint8_t dialstr_parse_done_flag;
extern uint8_t call_dial_record_type_flag;
extern uint8_t dial_class_entry_copy[0x34];
extern uint8_t pad_93dd[16];
extern struct call_msg_digit_buf_s call_msg_digit_buf;
extern uint8_t call_msg_display_state;
extern uint8_t call_msg_entry_idx;
extern uint8_t call_msg_len_posted_latch;
extern uint8_t dial_class_resolved_flag;
extern uint8_t dial_class_entry_buf[0x34];
extern uint8_t ram_u8_9370;
extern uint8_t ram_u8_936f;
extern uint8_t pad_936e[1];
extern uint8_t ram_u8_936d;
extern uint8_t ram_u8_936c;
extern uint8_t pad_936a[2];
extern uint8_t call_input_pending_cnt;
extern uint8_t periph_txq_empty_flag;
extern uint8_t pad_9367[1];
extern uint8_t ram_u8_9366;
extern uint8_t pad_92c6[160];
extern uint8_t periph_txq_capacity;
extern uint8_t periph_txq_used_count;
extern uint8_t ram_u8_92c3;
extern uint8_t ram_u8_92c2;
extern uint8_t pad_92a2[32];
extern uint8_t periph_txq_count;
extern uint8_t call_input_ringbuf[3];
extern uint8_t periph_main_cmd_flags;
extern uint8_t pad_929c[1];
extern uint8_t call_state_mode_flags;
extern uint16_t periph_main_value_u16;
extern union pm_9297_u pm_9297;
extern uint8_t periph_main_phase;
extern uint8_t periph_sm_state;
extern uint8_t periph_sm_retry_cnt;
extern uint8_t periph_main_event_flags;
extern uint8_t periph_cmd_flag_9292;
extern uint8_t periph_cmd_timeout_count;
extern uint8_t periph_cmd_retry_count;
extern uint8_t periph_cmd_type;
extern uint8_t periph_cmd_read_byte;
extern uint8_t periph_rx_frame_cnt;
extern uint8_t pad_928a[3];
extern uint8_t ncc_call_reason_code;
extern uint8_t stream_guard;
extern uint8_t dla_handoff_pending_flag;
extern uint8_t dla_handoff_idle_flag;
extern uint8_t dla_handoff_retry_limit;
extern uint8_t dla_handoff_block_flag;
extern uint16_t sram_integrity_magic_9282;
extern uint16_t ncc_call_req_pend;
extern union ncc_call_req_cur_u ncc_call_req_cur;
extern uint8_t craft_op_msg_index;
extern uint8_t line_retry_count;
extern uint8_t pad_927b[1];
extern uint8_t ram_927a;
extern uint8_t pad_926c[14];
extern struct slot_ent slot_tab[6];
extern uint8_t slot_any_armed_flag;
extern uint8_t slot_armed_mask;
extern uint8_t modem_signal_sample;
extern uint8_t line_call_state;
extern uint8_t dial_session_string_buf[0x15];
extern uint8_t line_call_retry_count;
extern uint16_t line_call_step_tick;
extern uint16_t line_event_tick_b;
extern uint16_t line_event_tick_a;
extern uint8_t line_event_suppress_flag;
extern uint8_t line_event_flag;
extern uint8_t dla_handoff_status;
extern uint8_t sess_state;
extern uint8_t sess_result;
extern uint8_t dtmf_sess_active_flag;
extern uint8_t dtmf_event_line_state;
extern uint8_t dtmf_event_code;
extern uint8_t dtmf_event_flags;
extern uint8_t dtmf_event_line_poll_cnt;
extern uint8_t line_poll_bit7_tick_cnt;
extern uint8_t call_dial_restart_flag;
extern uint8_t line_poll_p41_2c_latch;
extern uint16_t dtmf_poll_timeout_cnt;
extern uint8_t dtmf_poll_tick_cnt;
extern uint8_t dtmf_poll_pending_flag;
extern uint8_t dtmf_poll_digit_buf[0xc];
extern uint8_t *dtmf_poll_digit_wr_cursor;
extern uint16_t dtmf_poll_timeout_limit;
extern uint8_t pad_91fa[1];
extern uint8_t dtmf_poll_b_pending;
extern uint8_t dtmf_poll_tick_limit;
extern uint8_t dtmf_poll_expect_buf[0x18];
extern uint8_t *dtmf_poll_expect_cursor;
extern uint8_t dtmf_poll_signal_grp_arg;
extern uint8_t aux_dev_capture_active_flag;
extern uint8_t aux_dev_capture_armed_flag;
extern uint16_t aux_dev_capture_tick_count;
extern uint8_t aux_dev_digit_count;
extern uint8_t pad_91bb[29];
extern uint8_t aux_dev_dtmf_buf_d[1];
extern uint8_t *aux_dev_dtmf_wr_ptr_c;
extern uint8_t aux_dev_dtmf_buf_c[0x16];
extern union aux_dev_91a0_u aux_dev_91a0;
extern uint8_t aux_dev_dtmf_buf_b[0x16];
extern uint8_t *aux_dev_dtmf_wr_ptr_b;
extern uint8_t aux_dev_dtmf_buf_a[0x16];
extern uint8_t *aux_dev_dtmf_wr_ptr_a;
extern uint8_t aux_dev_capture_phase;
extern uint16_t aux_dev_number_len_c;
extern uint16_t aux_dev_number_len_b;
extern uint16_t aux_dev_number_len_a;
extern uint16_t aux_dev_capture_threshold_b;
extern uint16_t aux_dev_capture_threshold_a;
extern uint8_t dtmf_poll_a_pending;
extern uint8_t aux_dev_vote_samples;
extern uint8_t aux_dev_vote_bit2_clear;
extern uint8_t pad_9144[30];
extern uint8_t speech_port40_latch_b;
extern uint8_t speech_port40_latch_lo;
extern union msg_table_out_ptr_u msg_table_out_ptr;
extern int32_t *msg_table_expand_ptr;
extern uint8_t ui_msg_state;
extern uint8_t ui_msg_flags;
extern uint8_t periph_ui_task14_busy;
extern uint8_t ui_msg_id;
extern uint16_t ui_msg_word_pending;
extern uint16_t ui_msg_table_select;
extern uint16_t ui_msg_word_current;
extern uint8_t ui_state2_step_counter;
extern int32_t msg_table_default_entry;
extern uint16_t msg_table_base_ptr;
extern uint8_t line_slot_arm_tick;
extern uint8_t sess_reply_task;
extern uint8_t line_relay_seq_state_912a;
extern uint8_t line_relay_seq_state_9129;
extern uint8_t line_relay_seq_state_9128;
extern uint16_t line_timeout_tick_ref;
extern uint8_t pad_9124[2];
extern uint8_t call_tone_state_b;
extern uint8_t pad_9122[1];
extern uint8_t call_tone_state;
extern uint8_t call_tone_step;
extern uint8_t call_tone_pending_flag;
extern uint8_t call_tone_gap_count_a;
extern uint8_t call_tone_gap_count_b;
extern uint8_t call_tone_gap_count_c;
extern uint16_t call_tone_gap_tick;
extern uint8_t call_key_buf[0x1f];
extern uint8_t *call_key_buf_wr_ptr;
extern int16_t call_event_phase;
extern uint16_t call_event_hold_flag;
extern uint8_t ui_input_count;
extern uint8_t ui_input_sub_a;
extern uint8_t ui_key_result_code;
extern uint8_t ui_screen_id;
extern uint8_t ui_input_mode;
extern uint8_t cardslot_waitcard_timer;
extern uint8_t ui_call_fail_state;
extern uint16_t ui_task_flag_arg;
extern uint8_t ui_screen_prev;
extern uint8_t ui_cursor_offset;
extern struct mnode *ram_90e8;
extern uint8_t dial_digits_merge_tab_index;
extern uint8_t dial_digits_merge_flags;
extern uint8_t *dial_digits_merge_out_ptr;
extern uint8_t msgq_buf[0x1e];
extern uint8_t pad_90bb[11];
extern uint8_t ui_slot_b_flag_clear;
extern uint8_t pad_90b7[3];
extern uint8_t ui_slot_b_field_clear;
extern uint8_t ui_slot_b_default_id;
extern uint8_t pad_90b3[2];
extern union slot_b_p24_b_view slot_b_p24_b;
extern uint8_t pad_90af[3];
extern uint8_t ram_u8_90ae;
extern uint8_t pad_90ab[3];
extern uint8_t ram_u8_90aa;
extern uint8_t pad_90a7[3];
extern uint8_t ram_u8_90a6;
extern uint8_t pad_90a3[3];
extern uint8_t ram_u8_90a2;
extern uint8_t ram_u8_90a1;
extern uint8_t pad_909f[2];
extern union ui_slot_ctl_state_a_view ui_slot_ctl_state_a;
extern uint8_t ui_slot_status_flags;
extern uint8_t rate_msg_entry_index;
extern uint8_t rate_msg_char_count;
extern uint8_t rate_msg_active_flag;
extern uint8_t rate_msg_display_state;
extern uint8_t *rate_msg_read_ptr;
extern uint8_t *rate_msg_line_start_ptr;
extern uint8_t rate_msg_cur_char;
extern uint8_t vfd_column;
extern uint8_t vfd_col_saved;
extern uint8_t msgq_cursor_col;
extern uint8_t vfd_last_cmd;
extern uint8_t rate_msg_busy_flag;
extern uint8_t ui_task_aux_state;
extern uint8_t ui_task_phase_counter;
extern union ui_prompt_elapsed_snapshot_u ui_prompt_elapsed_snapshot;
extern union call_credit_snapshot_u call_credit_snapshot;
extern uint32_t ui_template_value_u32;
extern uint16_t call_timing_msg_w;
extern int16_t ui_tariff_period_len_b;
extern int16_t ui_tariff_period_len_a;
extern uint8_t config_sel_tbl_index;
extern uint8_t cmd_table_mode;
extern uint8_t craft_op_step;
extern uint8_t craft_vfd_brightness_level;
extern union craft_install_param_u craft_install_param;
extern union craft_op_answer_flags_u craft_op_answer_flags;
extern uint8_t config_sel_index;
extern uint8_t config_sel_mask_lo;
extern uint8_t config_sel_mask_hi;
extern uint8_t install_wizard_digit_flag;
extern uint8_t call_dial_number_buf[0xa];
extern uint8_t craft_test_mode;
extern uint8_t craft_test_phase;
extern uint8_t craft_display_index;
extern uint8_t craft_install_done_flag;
extern uint16_t craft_display_src;
extern uint16_t craft_display_copy;
extern uint8_t pad_905c[1];
extern uint16_t menu_list_key_entry;
extern uint8_t menu_pin_nibbles[3];
extern uint8_t access_digit_buf[4];
extern uint16_t craft_op_out_of_service_msg;
extern uint16_t craft_task11_flag_arg;
extern uint8_t craft_cardreader_check_flag;
extern struct l0c_grp *menu_cur_group_l0c_grp;
extern union menu_cur_raw_view menu_cur_raw;
extern union menu_list_items_base_view menu_list_items_base;
extern uint8_t craft_install_pending[8];
extern union menu_aux_raw_view menu_aux_raw;
extern uint8_t menu_list_flags;
extern uint8_t menu_item_active;
extern uint8_t menu_list_count;
extern uint16_t menu_list_item_id;
extern uint16_t craft_ncc_number_msg_code;
extern uint16_t craft_op_state_code;
extern uint8_t menu_list_prev_cursor;
extern uint8_t menu_list_cursor;
extern uint8_t menu_group_mode;
extern uint8_t menu_flags;
extern union pm_902f_u pm_902f;
extern union l_902b_u timer_now_adjust;
extern uint8_t startup_state_flags;
extern uint8_t periph_cmd_substep;
extern uint8_t periph_link_phase;
extern uint8_t periph_escrow_step_count;
extern uint8_t ram_u8_9000[39];
extern struct coin_uart_soft_state_s coin_uart_soft_state;
extern uint8_t periph_fault_debounce_cnt[8];
extern uint8_t periph_fault_changed_bits;
extern uint8_t periph_fault_debounced_bits;
extern uint8_t periph_status_bits;
extern uint8_t periph_mode_flag;
extern uint16_t stats_counter_total;
extern uint16_t stats_counter_tab[0x10];
extern int16_t charge_delta;
extern uint8_t stats_blk_scratch[1];
extern uint8_t periph_escrow_retry_count;
extern uint8_t pad_8f94[10];
extern uint8_t coin_task_flag;
extern uint8_t coin_link_ack_flag;
extern uint32_t call_charge_accum_b;
extern uint32_t call_charge_accum_a;
extern uint32_t call_credit_remaining;
extern uint32_t call_charge_work;
extern union call_charge_step_acc_u call_charge_step_acc;
extern uint32_t call_charge_pending;
extern uint16_t call_msg_pending_w;
extern int16_t call_msg_remaining_i16;
extern uint16_t call_acct_countdown_secs;
extern union ui_prompt_elapsed_u ui_prompt_elapsed;
extern uint16_t ui_prompt_mode_flags;
extern uint32_t ui_tariff_period_charge_tmp;
extern uint16_t call_charge_tick;
extern uint8_t call_charge_timer_state;
extern uint8_t dialstr_start_flag;
extern union card_slot_table_view card_slot_table;
extern uint8_t card_slot_scan_state;
extern uint8_t card_slot_sel;
extern uint8_t card_slot2_init_flag;
extern uint8_t card_slot2_init_byte_23;
extern uint8_t pad_8f47[2];
extern union card_op_status_slot_view card_op_status_slot;
extern uint8_t card_slot2_init_byte_c;
extern uint8_t card_slot2_init_byte_b;
extern uint8_t pad_8cc5[2];
extern struct card_slot card_slot_a;
extern union card_cur_slot_view card_cur_slot;
extern uint16_t card_timeout_ticks;
extern uint8_t pad_8a15[46];
extern union card_cb_ctx_view card_cb_ctx;
extern void (*card_ctx)(struct card_ctx *);
extern void (*card_err_cb)(struct card_ctx *, uint8_t, uint8_t);
extern uint16_t (*card_tx_cb)(struct card_ctx *);
extern void (*card_rx_cb)(struct card_ctx *, uint8_t);
extern uint8_t pad_8a09[2];
extern uint16_t card_proto_handler_vector;
extern uint8_t pad_8974[147];
extern uint8_t card_slot_select_index;
extern uint16_t card_op_pending;
extern uint16_t card_op_cont;
extern uint8_t *card_op_reply_buf;
extern uint16_t card_bit_pos;
extern uint16_t card_bit_end;
extern uint8_t *card_wr_src_ptr;
extern union card_op_word_u card_write_bit_index;
extern uint8_t card_prog_ticks;
extern uint8_t pad_8838[300];
extern uint8_t call_dial_stage_flags;
extern uint16_t ui_dial_flags;
extern uint16_t call_aux_stage;
extern uint8_t call_acct_poll_count;
extern uint16_t aux_dev_state_flags;
extern uint8_t cardslot_block_flag;
extern apdu_fn apdu_step;
extern uint8_t apdu_sess_state;
extern uint8_t apdu_last_kind;
extern uint8_t apdu_sess_ctx[0xd];
extern union card_sec_ref_u card_sec_ref;
extern union card_sec_bm_u card_sec_bm;
extern uint8_t card_sec_idx;
extern uint8_t apdu_retry;
extern uint16_t card_type_match_word;
extern uint8_t desc_pool_nodes[51];
extern uint8_t pad_8791[63];
extern nv_hdr_t nv_hdr;
extern uint16_t stats_weighted_total;
extern uint16_t stats_weighted_tbl[3];
extern uint16_t nv_rec_cnt_peak;
extern uint16_t nv_rec_cnt_total;
extern uint16_t nv_rec_cnt_by_class[3];
extern uint16_t stats_counter_tbl_b[3];
extern uint16_t stats_counter_tbl_a[3];
extern uint16_t sram_magic_marker_b;

#include "APDU.H"
#include "CALLBUFS.H"
#include "CARDSEC.H"
#include "CARDSLOT.H"
#include "CARDTYPS.H"
#include "CDRRECT.H"
#include "CFGTYPE.H"
#include "COINUART.H"
#include "DESCBLK.H"
#include "DIALTYPE.H"
#include "KERNEL.H"
#include "NCCRECS.H"
#include "PMSG.H"
#include "RAMVIEWS.H"
#include "SLOTTAB.H"

/* the ordinary BSS: SLINK places it right after the C library's */

/* ===== 0x8000-0x8FFF  low RAM: boot/NCC L2, kernel vars, card/APDU session ===== */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint16_t sram_magic_marker_b;                /* 8766 */

/* --- NV: NV store --- */
uint16_t stats_counter_tbl_a[3];             /* 8768: 3 words */
uint16_t stats_counter_tbl_b[3];             /* 876e: 3 words */
uint16_t nv_rec_cnt_by_class[3];             /* 8774: 3 words */
uint16_t nv_rec_cnt_total;                   /* 877a */
uint16_t nv_rec_cnt_peak;                    /* 877c */
uint16_t stats_weighted_tbl[3];              /* 877e: 3 words */
uint16_t stats_weighted_total;               /* 8784 */
nv_hdr_t nv_hdr;                             /* 8786: NV-store format header (include/nvhdr.h) */
uint8_t pad_8791[63];                        /* 8791: unused RAM 8791-87cf */

/* --- BUF: buffers, rings, chains --- */
uint8_t desc_pool_nodes[51];                 /* 87d0 */

/* --- CRD: smartcard (ASCI0, T=0/T=1, ATR, card ops) --- */
uint16_t card_type_match_word;               /* 8803 */

/* --- APD: APDU protocol (card command layer) --- */
uint8_t apdu_retry;                          /* 8805: verify retry counter */

/* --- CRD: smartcard (ASCI0, T=0/T=1, ATR, card ops) --- */
uint8_t card_sec_idx;                        /* 8806: scan cursor for card_security_next_set_idx */
union card_sec_bm_u card_sec_bm;             /* 8807: 5 x {diff mask, diff-bit values} pairs (8807+2i / 8808+2i) */
union card_sec_ref_u card_sec_ref;           /* 8811: copy of the 13-byte card context (cells at +8..+12) */

/* --- APD: APDU protocol (card command layer) --- */
uint8_t apdu_sess_ctx[0xd];                  /* 881e: 13-byte session/card context */
uint8_t apdu_last_kind;                      /* 882b: last status kind */
uint8_t apdu_sess_state;                     /* 882c: 0 idle 1/2/4 see apdu_session_state_machine */
apdu_fn apdu_step;                           /* 882d: current template step (0 = fresh) */

/* --- CMD: command tables --- */
uint8_t cardslot_block_flag;                 /* 882f: cleared by modreg_state_reset */
uint16_t aux_dev_state_flags;                /* 8830: Batch2 roled, naming-fidelity */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_acct_poll_count;                /* 8832: Batch2 roled, naming-fidelity */
uint16_t call_aux_stage;                     /* 8833: set to 3 on coin path */
uint16_t ui_dial_flags;                      /* 8835: option word: bit4 0x10, bit9 0x200, bit10 0x400, bit12 0x1000 | option word; bit0 -> ui_dial_flag0_test, bit1 (505d), bit13 */
uint8_t call_dial_stage_flags;               /* 8837: bit0/bit1 = "stage done" bookkeeping | bit2 set when a key was pending */
uint8_t pad_8838[300];                       /* 8838: unused RAM 8838-8963 */

/* --- CRD: smartcard (ASCI0, T=0/T=1, ATR, card ops) --- */
uint8_t card_prog_ticks;                     /* 8964: program-pulse length in kernel ticks */
union card_op_word_u { uint16_t w; uint8_t *card_op_data_8965; } card_write_bit_index; /* 8965 */
uint8_t *card_wr_src_ptr;                    /* 8967 */
uint16_t card_bit_end;                       /* 8969 */
uint16_t card_bit_pos;                       /* 896b: SLE4406 bit cursor (16-bit in this bank; sle4406.c says u32) | current bit position in the sync transfer; 0xffff = idle */
uint8_t *card_op_reply_buf;                  /* 896d: reply frame under construction (0 = none) | reply record of the async op */
uint16_t card_op_cont;                       /* 896f: continuation stored into card_op_pending when an op goes async */
uint16_t card_op_pending;                    /* 8971: completion routine of the card op in progress (code address) | completion routine of the card op in progress; 0 = idle */
uint8_t card_slot_select_index;              /* 8973 */
uint8_t pad_8974[147];                       /* 8974: unused RAM 8974-8a06 */
uint16_t card_proto_handler_vector;          /* 8a07: card protocol handler vector (set by bank_5a card_proto_h1) */
uint8_t pad_8a09[2];                         /* 8a09: unused RAM 8a09-8a0a */
void (*card_rx_cb)(struct card_ctx *, uint8_t); /* 8a0b */
uint16_t (*card_tx_cb)(struct card_ctx *);   /* 8a0d: int-return => cleanup pop de (preserves HL) + ld a,l for out0 */
void (*card_err_cb)(struct card_ctx *, uint8_t, uint8_t); /* 8a0f: (ctx, stat&0x70, byte) */
void (*card_ctx)(struct card_ctx *);         /* 8a11 */
union card_cb_ctx_view card_cb_ctx;          /* 8a13: argument handed to the ASCI0 callbacks */
uint8_t pad_8a15[46];                        /* 8a15: unused RAM 8a15-8a42 */
uint16_t card_timeout_ticks;                 /* 8a43 */
union card_cur_slot_view card_cur_slot;      /* 8a45 */
struct card_slot card_slot_a;                /* 8a47: the "current" (cached) slot object */
uint8_t pad_8cc5[2];                         /* 8cc5: unused RAM 8cc5-8cc6 */
uint8_t card_slot2_init_byte_b;              /* 8cc7 */
uint8_t card_slot2_init_byte_c;              /* 8cc8 */
union card_op_status_slot_view card_op_status_slot; /* 8cc9: the "status word" slot object (endpoint 2) */
uint8_t pad_8f47[2];                         /* 8f47: unused RAM 8f47-8f48 */
uint8_t card_slot2_init_byte_23;             /* 8f49 */
uint8_t card_slot2_init_flag;                /* 8f4a */
uint8_t card_slot_sel;                       /* 8f4b */
uint8_t card_slot_scan_state;                /* 8f4c */
union card_slot_table_view card_slot_table;  /* 8f4d: 5 x 5-byte slot entries (slots.c); only its first byte is named: the uses take its address */

/* --- DIA: dialling (digits, strings, parse) --- */
uint8_t dialstr_start_flag;                  /* 8f66 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_charge_timer_state;             /* 8f67 */
uint16_t call_charge_tick;                   /* 8f68 */

/* --- UI: user interface (screens, state, tasks) --- */
uint32_t ui_tariff_period_charge_tmp;        /* 8f6a */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint16_t ui_prompt_mode_flags;               /* 8f6e: bit1/bit2 coin-mode flags, bit4/bit5 (0x3000), 0x20, 0x80 */
union ui_prompt_elapsed_u { uint32_t l; int32_t sl; struct { uint16_t lo, hi; } w; } ui_prompt_elapsed; /* 8f70: Batch2 roled, naming-fidelity */
uint16_t call_acct_countdown_secs;           /* 8f74: Batch2 roled, naming-fidelity */
int16_t call_msg_remaining_i16;              /* 8f76 */
uint16_t call_msg_pending_w;                 /* 8f78 */
uint32_t call_charge_pending;                /* 8f7a */
union call_charge_step_acc_u { uint32_t l; int32_t sl; struct { uint8_t b0, b1, b2, b3; } b; } call_charge_step_acc; /* 8f7e */
uint32_t call_charge_work;                   /* 8f82: Batch1 roled singleton (naming-fidelity) */
uint32_t call_credit_remaining;              /* 8f86: Batch1 roled singleton (naming-fidelity) */
uint32_t call_charge_accum_a;                /* 8f8a */
uint32_t call_charge_accum_b;                /* 8f8e */
uint8_t coin_link_ack_flag;                  /* 8f92 */
uint8_t coin_task_flag;                      /* 8f93: 0x02 = coin task needs servicing */
uint8_t pad_8f94[10];                        /* 8f94: unused RAM 8f94-8f9d */

/* --- PER: peripheral link, queue and tasks --- */
uint8_t periph_escrow_retry_count;           /* 8f9e */

/* --- STA: statistics --- */
uint8_t stats_blk_scratch[1];                /* 8f9f */
int16_t charge_delta;                        /* 8fa0: Batch1 roled singleton (naming-fidelity) */
uint16_t stats_counter_tab[0x10];            /* 8fa2 */
uint16_t stats_counter_total;                /* 8fc2 */

/* --- PER: peripheral link, queue and tasks --- */
uint8_t periph_mode_flag;                    /* 8fc4: 0 = 'z' last sent, 1 = 'a' last sent */
uint8_t periph_status_bits;                  /* 8fc5: |=0x02 'D', |=0x40 'I', |=0x80 'J' (validator fault latches) | |=0x02 on 'D', |=0x40 on 'I', |=0x80 on 'J' */
uint8_t periph_fault_debounced_bits;         /* 8fc6: debounced fault bits (see coin_fault_debounce) */
uint8_t periph_fault_changed_bits;           /* 8fc7: bits that just changed state in the last status build */
uint8_t periph_fault_debounce_cnt[8];        /* 8fc8: per-bit debounce counters */
struct coin_uart_soft_state_s coin_uart_soft_state; /* 8fd0: coin-uart soft state block (indexed by addr-0x8fd0) | views: coin_uart_soft_state_raw (uint8_t) */

/* ===== 0x9000-0x9FFF  UI/menu, call/dialplan, card-swipe state, NCC queues ===== */

/* --- PCH: protocol channels A/B --- */
uint8_t ram_u8_9000[39];                     /* 9000 */

/* --- PER: peripheral link, queue and tasks --- */
uint8_t periph_escrow_step_count;            /* 9027 */
uint8_t periph_link_phase;                   /* 9028: link phase (3 / 5 / 10 meaningful) */
uint8_t periph_cmd_substep;                  /* 9029 */
uint8_t startup_state_flags;                 /* 902a */
union l_902b_u { uint32_t l; int32_t sl; struct { uint8_t b0, b1, b2, b3; } b; } timer_now_adjust; /* 902b */
union pm_902f_u { uint16_t w; struct { uint8_t lo, hi; } b; } pm_902f; /* 902f */

/* --- CRF: craft/installer menu and operations --- */
uint8_t menu_flags;                          /* 9031: bit0 = menu engine armed (gates key dispatch) */
uint8_t menu_group_mode;                     /* 9032: copy of group.mode (1 = list) */
uint8_t menu_list_cursor;                    /* 9033 */
uint8_t menu_list_prev_cursor;               /* 9034 */
uint16_t craft_op_state_code;                /* 9035: current node (group id on entry, then item id) */
uint16_t craft_ncc_number_msg_code;          /* 9037: current item id */
uint16_t menu_list_item_id;                  /* 9039 */
uint8_t menu_list_count;                     /* 903b */
uint8_t menu_item_active;                    /* 903c: 1 while an item's handler is running */
uint8_t menu_list_flags;                     /* 903d */
union menu_aux_raw_view menu_aux_raw;        /* 903e */
uint8_t craft_install_pending[8];            /* 9040: default per-item scratch */
union menu_list_items_base_view menu_list_items_base; /* 9048: views: menu_list_items_base_menu_item (menu_item *) */
union menu_cur_raw_view menu_cur_raw;        /* 904a */
struct l0c_grp *menu_cur_group_l0c_grp;      /* 904c: current menu group */
uint8_t craft_cardreader_check_flag;         /* 904e */
uint16_t craft_task11_flag_arg;              /* 904f */
uint16_t craft_op_out_of_service_msg;        /* 9051 */
uint8_t access_digit_buf[4];                 /* 9053: digits typed so far (packed BCD) */
uint8_t menu_pin_nibbles[3];                 /* 9057 */
uint16_t menu_list_key_entry;                /* 905a */
uint8_t pad_905c[1];                         /* 905c: unused RAM 905c-905c */
uint16_t craft_display_copy;                 /* 905d: last message id shown with timeout */
uint16_t craft_display_src;                  /* 905f: current display state / message id */
uint8_t craft_install_done_flag;             /* 9061 */
uint8_t craft_display_index;                 /* 9062: digits typed so far */
uint8_t craft_test_phase;                    /* 9063 */
uint8_t craft_test_mode;                     /* 9064 */
uint8_t call_dial_number_buf[0xa];           /* 9065 */
uint8_t install_wizard_digit_flag;           /* 906f */

/* --- CFG: configuration and EEPROM config block --- */
uint8_t config_sel_mask_hi;                  /* 9070 */
uint8_t config_sel_mask_lo;                  /* 9071 */
uint8_t config_sel_index;                    /* 9072 */

/* --- CRF: craft/installer menu and operations --- */
union craft_op_answer_flags_u { uint16_t w; struct { uint8_t lo, craft_op_status_flags; } b; } craft_op_answer_flags; /* 9073: bit3 = hook state, bit0, bit6, bit7 used by nodes | 16-bit; bit0/3/6/9 used here */
union craft_install_param_u { uint16_t w; struct { uint8_t lo, hi; } b; } craft_install_param; /* 9075: a working RAM copy staged before a block write */
uint8_t craft_vfd_brightness_level;          /* 9077 */
uint8_t craft_op_step;                       /* 9078: per-handler sub-state | craft state */
uint8_t cmd_table_mode;                      /* 9079 */
uint8_t config_sel_tbl_index;                /* 907a */

/* --- UI: user interface (screens, state, tasks) --- */
int16_t ui_tariff_period_len_a;              /* 907b */
int16_t ui_tariff_period_len_b;              /* 907d */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint16_t call_timing_msg_w;                  /* 907f */
uint32_t ui_template_value_u32;              /* 9081 */

/* --- UI: user interface (screens, state, tasks) --- */
union call_credit_snapshot_u { uint32_t l; struct { uint8_t b0, b1, b2, b3; } b; } call_credit_snapshot; /* 9085 */
union ui_prompt_elapsed_snapshot_u { uint32_t l; int32_t sl; struct { uint8_t b0, b1, b2, b3; } b; } ui_prompt_elapsed_snapshot; /* 9089 */
uint8_t ui_task_phase_counter;               /* 908d */
uint8_t ui_task_aux_state;                   /* 908e */

/* --- RAT: rates and tariff --- */
uint8_t rate_msg_busy_flag;                  /* 908f */

/* --- VFD: VFD driver --- */
uint8_t vfd_last_cmd;                        /* 9090: last char/ctrl sent to the VFD (0xff = none) | last control code sent (de-dup) */
uint8_t msgq_cursor_col;                     /* 9091: display cursor column saved at init */
uint8_t vfd_col_saved;                       /* 9092 */
uint8_t vfd_column;                          /* 9093: current cursor column */

/* --- RAT: rates and tariff --- */
uint8_t rate_msg_cur_char;                   /* 9094 */
uint8_t *rate_msg_line_start_ptr;            /* 9095 */
uint8_t *rate_msg_read_ptr;                  /* 9097 */
uint8_t rate_msg_display_state;              /* 9099 */

/* --- UI: user interface (screens, state, tasks) --- */
uint8_t rate_msg_active_flag;                /* 909a */

/* --- RAT: rates and tariff --- */
uint8_t rate_msg_char_count;                 /* 909b */
uint8_t rate_msg_entry_index;                /* 909c */

/* --- UI: user interface (screens, state, tasks) --- */
uint8_t ui_slot_status_flags;                /* 909d: bit0: slot A live, bit1: slot B live */
union ui_slot_ctl_state_a_view ui_slot_ctl_state_a; /* 909e: slot control state A (first byte of a 0x14-byte slot record; the rest are separate cells) */
uint8_t pad_909f[2];                         /* 909f: unused RAM 909f-90a0 */
uint8_t ram_u8_90a1;                         /* 90a1 */
uint8_t ram_u8_90a2;                         /* 90a2 */
uint8_t pad_90a3[3];                         /* 90a3: unused RAM 90a3-90a5 */
uint8_t ram_u8_90a6;                         /* 90a6 */
uint8_t pad_90a7[3];                         /* 90a7: unused RAM 90a7-90a9 */
uint8_t ram_u8_90aa;                         /* 90aa */
uint8_t pad_90ab[3];                         /* 90ab: unused RAM 90ab-90ad */
uint8_t ram_u8_90ae;                         /* 90ae */
uint8_t pad_90af[3];                         /* 90af: unused RAM 90af-90b1 */
union slot_b_p24_b_view slot_b_p24_b;        /* 90b2: slot control state B (first byte of a 0x14-byte slot record) */
uint8_t pad_90b3[2];                         /* 90b3: unused RAM 90b3-90b4 */
uint8_t ui_slot_b_default_id;                /* 90b5: Batch2 roled, naming-fidelity */
uint8_t ui_slot_b_field_clear;               /* 90b6: Batch2 roled, naming-fidelity */
uint8_t pad_90b7[3];                         /* 90b7: unused RAM 90b7-90b9 */
uint8_t ui_slot_b_flag_clear;                /* 90ba: Batch2 roled, naming-fidelity */
uint8_t pad_90bb[11];                        /* 90bb: unused RAM 90bb-90c5 */
uint8_t msgq_buf[0x1e];                      /* 90c6 */
uint8_t *dial_digits_merge_out_ptr;          /* 90e4: current write pointer into the buffer */
uint8_t dial_digits_merge_flags;             /* 90e6: state bits (bit7 = reset pending) */
uint8_t dial_digits_merge_tab_index;         /* 90e7: cleared at init; role unknown */
struct mnode *ram_90e8;                      /* 90e8 */
uint8_t ui_cursor_offset;                    /* 90ea: DAT_ram_9438 / DAT_ram_90ea */
uint8_t ui_screen_prev;                      /* 90eb */
uint16_t ui_task_flag_arg;                   /* 90ec */
uint8_t ui_call_fail_state;                  /* 90ee: call-fail UI sub-state 0..4 */
uint8_t cardslot_waitcard_timer;             /* 90ef */
uint8_t ui_input_mode;                       /* 90f0 */
uint8_t ui_screen_id;                        /* 90f1: bit3 gates the clear+short timer path | current UI screen id (9, 0xc seen) */
uint8_t ui_key_result_code;                  /* 90f2 */
uint8_t ui_input_sub_a;                      /* 90f3 */
uint8_t ui_input_count;                      /* 90f4 */
uint16_t call_event_hold_flag;               /* 90f5 */

/* --- AUX: auxiliary device --- */
int16_t call_event_phase;                    /* 90f7 */
uint8_t *call_key_buf_wr_ptr;                /* 90f9 */
uint8_t call_key_buf[0x1f];                  /* 90fb */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint16_t call_tone_gap_tick;                 /* 911a */
uint8_t call_tone_gap_count_c;               /* 911c */
uint8_t call_tone_gap_count_b;               /* 911d */
uint8_t call_tone_gap_count_a;               /* 911e */
uint8_t call_tone_pending_flag;              /* 911f: cleared at the end */
uint8_t call_tone_step;                      /* 9120: progress marker 2..6 */
uint8_t call_tone_state;                     /* 9121: 1 or 2 selects the event-handler branch */
uint8_t pad_9122[1];                         /* 9122: unused RAM 9122-9122 */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint8_t call_tone_state_b;                   /* 9123 */
uint8_t pad_9124[2];                         /* 9124: unused RAM 9124-9125 */

/* --- LIN: line control and line events --- */
uint16_t line_timeout_tick_ref;              /* 9126: tick reference for the 200-tick check */
uint8_t line_relay_seq_state_9128;           /* 9128 */
uint8_t line_relay_seq_state_9129;           /* 9129 */
uint8_t line_relay_seq_state_912a;           /* 912a */

/* --- DTM: DTMF --- */
uint8_t sess_reply_task;                     /* 912b: task id that receives the done/abort group-signal */
uint8_t line_slot_arm_tick;                  /* 912c */

/* --- MSG: UI messages and queue --- */
uint16_t msg_table_base_ptr;                 /* 912d */
int32_t msg_table_default_entry;             /* 912f */

/* --- UI: user interface (screens, state, tasks) --- */
uint8_t ui_state2_step_counter;              /* 9133: step counter in state 2 */
uint16_t ui_msg_word_current;                /* 9134 */
uint16_t ui_msg_table_select;                /* 9136 */
uint16_t ui_msg_word_pending;                /* 9138 */
uint8_t ui_msg_id;                           /* 913a */
uint8_t periph_ui_task14_busy;               /* 913b */
uint8_t ui_msg_flags;                        /* 913c */
uint8_t ui_msg_state;                        /* 913d */

/* --- MSG: UI messages and queue --- */
int32_t *msg_table_expand_ptr;               /* 913e */

/* --- SPC: speech --- */
union msg_table_out_ptr_u { uint16_t w; uint8_t *p; } msg_table_out_ptr; /* 9140: Batch2 roled, naming-fidelity */
uint8_t speech_port40_latch_lo;              /* 9142: Batch2 roled, naming-fidelity */
uint8_t speech_port40_latch_b;               /* 9143: Batch2 roled, naming-fidelity */
uint8_t pad_9144[30];                        /* 9144: unused RAM 9144-9161 */

/* --- AUX: auxiliary device --- */
uint8_t aux_dev_vote_bit2_clear;             /* 9162 */
uint8_t aux_dev_vote_samples;                /* 9163 */
uint8_t dtmf_poll_a_pending;                 /* 9164 */
uint16_t aux_dev_capture_threshold_a;        /* 9165 */
uint16_t aux_dev_capture_threshold_b;        /* 9167 */
uint16_t aux_dev_number_len_a;               /* 9169 */
uint16_t aux_dev_number_len_b;               /* 916b: Batch2 roled, naming-fidelity */
uint16_t aux_dev_number_len_c;               /* 916d */
uint8_t aux_dev_capture_phase;               /* 916f: Batch2 roled, naming-fidelity */
uint8_t *aux_dev_dtmf_wr_ptr_a;              /* 9170 */
uint8_t aux_dev_dtmf_buf_a[0x16];            /* 9172 */
uint8_t *aux_dev_dtmf_wr_ptr_b;              /* 9188 */
uint8_t aux_dev_dtmf_buf_b[0x16];            /* 918a */
union aux_dev_91a0_u { uint16_t w; uint8_t *p; } aux_dev_91a0; /* 91a0: Batch2 roled, naming-fidelity */
uint8_t aux_dev_dtmf_buf_c[0x16];            /* 91a2 */
uint8_t *aux_dev_dtmf_wr_ptr_c;              /* 91b8 */
uint8_t aux_dev_dtmf_buf_d[1];               /* 91ba */
uint8_t pad_91bb[29];                        /* 91bb: unused RAM 91bb-91d7 */
uint8_t aux_dev_digit_count;                 /* 91d8: Batch2 roled, naming-fidelity */
uint16_t aux_dev_capture_tick_count;         /* 91d9: Batch2 roled, naming-fidelity */
uint8_t aux_dev_capture_armed_flag;          /* 91db: Batch2 roled, naming-fidelity */
uint8_t aux_dev_capture_active_flag;         /* 91dc: Batch2 roled, naming-fidelity */

/* --- DTM: DTMF --- */
uint8_t dtmf_poll_signal_grp_arg;            /* 91dd */
uint8_t *dtmf_poll_expect_cursor;            /* 91de */
uint8_t dtmf_poll_expect_buf[0x18];          /* 91e0 */
uint8_t dtmf_poll_tick_limit;                /* 91f8 */
uint8_t dtmf_poll_b_pending;                 /* 91f9 */
uint8_t pad_91fa[1];                         /* 91fa: unused RAM 91fa-91fa */
uint16_t dtmf_poll_timeout_limit;            /* 91fb */
uint8_t *dtmf_poll_digit_wr_cursor;          /* 91fd */
uint8_t dtmf_poll_digit_buf[0xc];            /* 91ff */
uint8_t dtmf_poll_pending_flag;              /* 920b */
uint8_t dtmf_poll_tick_cnt;                  /* 920c */
uint16_t dtmf_poll_timeout_cnt;              /* 920d */
uint8_t line_poll_p41_2c_latch;              /* 920f */
uint8_t call_dial_restart_flag;              /* 9210 */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint8_t line_poll_bit7_tick_cnt;             /* 9211 */
uint8_t dtmf_event_line_poll_cnt;            /* 9212 */
uint8_t dtmf_event_flags;                    /* 9213 */
uint8_t dtmf_event_code;                     /* 9214 */
uint8_t dtmf_event_line_state;               /* 9215 */
uint8_t dtmf_sess_active_flag;               /* 9216 */

/* --- DTM: DTMF --- */
uint8_t sess_result;                         /* 9217: 1 = completed, 2 = aborted/error */
uint8_t sess_state;                          /* 9218: poll state 0..5 (see dtmf_sess_poll) */
uint8_t dla_handoff_status;                  /* 9219: 3 = line seized by this session */
uint8_t line_event_flag;                     /* 921a */
uint8_t line_event_suppress_flag;            /* 921b */

/* --- LIN: line control and line events --- */
uint16_t line_event_tick_a;                  /* 921c */
uint16_t line_event_tick_b;                  /* 921e */
uint16_t line_call_step_tick;                /* 9220: tick stamp of last tone activity */
uint8_t line_call_retry_count;               /* 9222: retry counter */
uint8_t dial_session_string_buf[0x15];       /* 9223: 21-byte working string for a session */
uint8_t line_call_state;                     /* 9238: nonzero while a call/hook cycle is active (RE) */

/* --- MDM: modem chip --- */
uint8_t modem_signal_sample;                 /* 9239: modem_signal_debounce_tick: result of the signal read X645b(2), ANDed with each slot entry mask byte */
uint8_t slot_armed_mask;                     /* 923a: bit i = slot i armed */
uint8_t slot_any_armed_flag;                 /* 923b: 1 while any slot armed */
struct slot_ent slot_tab[6];                 /* 923c: 6 x 8-byte timer/tone slot entries (struct slot_ent, call/slottab.h); entries 4/5 cfg6/cfg7 = the dial-string state-machine tx/seq bytes */
uint8_t pad_926c[14];                        /* 926c: unused RAM 926c-9279 */
uint8_t ram_927a;                            /* 927a */
uint8_t pad_927b[1];                         /* 927b: unused RAM 927b-927b */
uint8_t line_retry_count;                    /* 927c: retry counter for refused/hung-up results (0..2) [inferred] */
uint8_t craft_op_msg_index;                  /* 927d: call outcome 1..6 (dialplan_env.h) | call outcome 1..6 */
union ncc_call_req_cur_u { uint16_t w; struct { uint8_t lo, hi; } b; } ncc_call_req_cur; /* 927e: call-reason bit currently being served (0 = none) */
uint16_t ncc_call_req_pend;                  /* 9280: pending call-reason bitmap (0x2000 = force-download call, ...) */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint16_t sram_integrity_magic_9282;          /* 9282 */
uint8_t dla_handoff_block_flag;              /* 9284 */

/* --- DLA: DLA hand-off --- */
uint8_t dla_handoff_retry_limit;             /* 9285 */
uint8_t dla_handoff_idle_flag;               /* 9286 */
uint8_t dla_handoff_pending_flag;            /* 9287 */
uint8_t stream_guard;                        /* 9288 */
uint8_t ncc_call_reason_code;                /* 9289: NCC call reason code derived from 927e/9280 (0x24 = force download) */
uint8_t pad_928a[3];                         /* 928a: unused RAM 928a-928c */
uint8_t periph_rx_frame_cnt;                 /* 928d */

/* --- PER: peripheral link, queue and tasks --- */
uint8_t periph_cmd_read_byte;                /* 928e */
uint8_t periph_cmd_type;                     /* 928f */
uint8_t periph_cmd_retry_count;              /* 9290 */
uint8_t periph_cmd_timeout_count;            /* 9291 */
uint8_t periph_cmd_flag_9292;                /* 9292 */
uint8_t periph_main_event_flags;             /* 9293 */
uint8_t periph_sm_retry_cnt;                 /* 9294 */
uint8_t periph_sm_state;                     /* 9295 */
uint8_t periph_main_phase;                   /* 9296 */
union pm_9297_u { uint16_t w; struct { uint8_t lo, hi; } b; } pm_9297; /* 9297 */
uint16_t periph_main_value_u16;              /* 9299 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_state_mode_flags;               /* 929b */
uint8_t pad_929c[1];                         /* 929c: unused RAM 929c-929c */
uint8_t periph_main_cmd_flags;               /* 929d */
uint8_t call_input_ringbuf[3];               /* 929e */
uint8_t periph_txq_count;                    /* 92a1 */
uint8_t pad_92a2[32];                        /* 92a2: unused RAM 92a2-92c1 */
uint8_t ram_u8_92c2;                         /* 92c2 */

/* --- CN: coin hardware --- */
uint8_t ram_u8_92c3;                         /* 92c3 */
uint8_t periph_txq_used_count;               /* 92c4 */
uint8_t periph_txq_capacity;                 /* 92c5 */
uint8_t pad_92c6[160];                       /* 92c6: unused RAM 92c6-9365 */
uint8_t ram_u8_9366;                         /* 9366 */
uint8_t pad_9367[1];                         /* 9367: unused RAM 9367-9367 */
uint8_t periph_txq_empty_flag;               /* 9368 */
uint8_t call_input_pending_cnt;              /* 9369 */
uint8_t pad_936a[2];                         /* 936a: unused RAM 936a-936b */
uint8_t ram_u8_936c;                         /* 936c */
uint8_t ram_u8_936d;                         /* 936d */
uint8_t pad_936e[1];                         /* 936e: unused RAM 936e-936e */
uint8_t ram_u8_936f;                         /* 936f */
uint8_t ram_u8_9370;                         /* 9370 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t dial_class_entry_buf[0x34];          /* 9371: the dial string, NUL-terminated key codes (1..9,10=0) | outpulse dial string (call/routing.c) */
uint8_t dial_class_resolved_flag;            /* 93a5 */
uint8_t call_msg_len_posted_latch;           /* 93a6: latch (set when the message length has been posted) */
uint8_t call_msg_entry_idx;                  /* 93a7: current line / entry index (0..7 used, step on key 4) */
uint8_t call_msg_display_state;              /* 93a8: display state machine 0..5 */
struct call_msg_digit_buf_s call_msg_digit_buf; /* 93a9: collected digit string (NUL-terminated) */
uint8_t pad_93dd[16];                        /* 93dd: unused RAM 93dd-93ec */
uint8_t dial_class_entry_copy[0x34];         /* 93ed */
uint8_t call_dial_record_type_flag;          /* 9421 */
uint8_t dialstr_parse_done_flag;             /* 9422: 1 = a complete match was found, stop scanning */
uint8_t call_dial_rec_byte;                  /* 9423 */
uint8_t dial_class_enable_flag;              /* 9424 */
uint8_t call_route_index_sel;                /* 9425 */
union carrier_code_nibbles_u { uint16_t w; struct { uint8_t lo, call_dial_marker_byte; } b; } carrier_code_nibbles; /* 9426 */
uint8_t dial_class_variant;                  /* 9428: rate-mode override (0 = by call type) */
uint8_t card_slot_idx;                       /* 9429 */
uint8_t card_type_idx;                       /* 942a: card-type / issuer table index */
uint8_t call_mode_arg_942b;                  /* 942b: index of the matched class record */
uint8_t dial_class_flags_942c;               /* 942c: class flags (class record +0x1c) */
uint8_t call_mode_sel_src;                   /* 942d */
uint8_t call_mode_sel_code;                  /* 942e: route code (0xff = none yet) */

/* --- SWP: card swipe --- */
uint16_t ram_u16_942f;                       /* 942f */
uint8_t call_state_m_9431_clear;             /* 9431 */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint8_t ram_9432;                            /* 9432 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t pin_buf[4];                          /* 9433: collected PIN keys */
uint8_t call_hold_pending_flag;              /* 9437: nonzero = hold/transfer pending [inferred] */
uint8_t call_pin_digits_remaining;           /* 9438: DAT_ram_9438 / DAT_ram_90ea */
uint8_t call_state_next_code;                /* 9439 */
uint8_t call_digits_fed_count;               /* 943a: number of digits fed so far */
struct match_result call_class_a;            /* 943b: dial-plan match record: .status 0 none / 1 full / 2 partial, .flags, .type, .b3, .w4, .mode, .idx (call/dialtype.h) */
struct call_route_hdr_s call_route_hdr;      /* 9443 */
uint8_t dial_match_flags;                    /* 944b: bit0 skip-optional, bit1 accept, bit2 pending-op, bit3 alt-accept, bit4 conflict */

/* --- DIA: dialling (digits, strings, parse) --- */
uint8_t dial_match_pos;                      /* 944c: position inside the current entry's class bytes */

/* --- CAL: call engine (state, phase, route, charge) --- */
union line_rec_cur_ptr_view line_rec_cur_ptr; /* 944d */
uint8_t route_list_count;                    /* 944f: number of route-list items | match-stack depth, max 8 */
union route_list_u { uint8_t raw[0x10]; uint8_t a0[8][2]; } route_list; /* 9450: 8 frames of [entry_index, flags] | [entry_index, list_flags] pairs */

/* --- DIA: dialling (digits, strings, parse) --- */
uint8_t dial_match_entry_idx;                /* 9460: current entry index */
uint8_t dial_parse_result;                   /* 9461: last dialstr_parse_prefix() verdict (1..4) */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_sub_state;                      /* 9462: (asm alias) | (alias) */
uint8_t call_flags_a;                        /* 9463: bit2 = [inferred] message display enabled | multi-alias canonical (naming-fidelity) */
uint8_t call_mode_flags_9464;                /* 9464: bit0 stage dial buf, bit4/bit5 call-mode bits */
uint8_t call_mode_9465;                      /* 9465: payment/call-type byte of the call being closed */
uint8_t call_flags_9466;                     /* 9466: bit2 = alt line table, bit6 = alt route/progress */
uint8_t call_msg_flags;                      /* 9467: bit6 = supervision seen */
uint8_t cdr_flags_9468;                      /* 9468 */
uint8_t pad_9469[3];                         /* 9469: unused RAM 9469-946b */

/* --- CDR: call detail records --- */
uint8_t cdr_field_ptr_946c[2];               /* 946c */
uint8_t cdr_field_946e[2];                   /* 946e */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t ui_call_screen_state;                /* 9470: supervision sub-state 0..3 */
uint8_t ui_call_screen_tab_index;            /* 9471 */
uint8_t call_phase_valid_flags;              /* 9472 */
uint8_t cnt_9473;                            /* 9473: per-call counter incremented at call open */
uint8_t call_open_count_a;                   /* 9474: per-call counter incremented at call open */
uint8_t call_mode_busy_flag;                 /* 9475: sub-state of the call-progress driver (0..5) | 1 = alt route committed */
uint8_t dial_valid_flag_9476;                /* 9476: alt-dial sub-state 0..9 */
uint8_t pad_9477[4];                         /* 9477: unused RAM 9477-947a */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint8_t ram_947b;                            /* 947b */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t dial_matched_entry_idx;              /* 947c: pool index of the matched entry */
uint8_t call_dial_buf_saved_flag;            /* 947d */
uint8_t route_triple_a[3];                   /* 947e: 3-byte copy target for sub-type 1 */
uint8_t route_triple_b[3];                   /* 9481: 3-byte copy target for sub-type 2 */
uint8_t pad_9484[2];                         /* 9484: unused RAM 9484-9485 */
union route_scratch_a_u route_scratch_a;     /* 9486: second output buffer (memset by _parse) */
uint8_t dial_digit_buf[0x34];                /* 94ba: typed digits (key codes), NUL terminated */
uint8_t *dial_digit_cursor;                  /* 94ee: write cursor into the typed-digit buffer 94ba */
uint8_t coin_class_idx;                      /* 94f0 */
uint8_t call_dial_digit_flag;                /* 94f1 */
uint8_t call_coin_route_pending;             /* 94f2: nonzero = a coin-class route is waiting to be dialed */
uint8_t call_digit_appended_flag;            /* 94f3 */
uint16_t dial_digit_save_head_ptr;           /* 94f4 */
uint8_t dial_digit_save_buf[0x34];           /* 94f6: saved copy of the digit buffer | dialed-number string */
uint8_t call_state;                          /* 952a: call-state byte; 0x0D compared in service_display_select | call-processing state (0 = idle) */
uint8_t call_line_rec_in_use;                /* 952b: line-record table is in use */
uint8_t call_flags_952c;                     /* 952c: Batch2 roled, naming-fidelity */
uint8_t call_period_timer_armed;             /* 952d: Batch2 roled, naming-fidelity */
uint8_t call_alt_digit_src[1];               /* 952e */
uint8_t pad_952f[4];                         /* 952f: unused RAM 952f-9532 */
uint8_t card_digit_field_11[0xc];            /* 9533: 11-digit field (type 9) */
uint8_t dial_pack_flag_953f;                 /* 953f */
uint8_t call_flags_9540;                     /* 9540: bit6 = pending supervision [inferred] | bit0 = coin-box flag */
uint8_t card_slot_aux_byte;                  /* 9541 */
uint8_t call_card_digits_out[0x18];          /* 9542: unpacked digits for the call layer */
uint8_t card_swipe_field_buf[0x14];          /* 955a */

/* --- CRD: smartcard (ASCI0, T=0/T=1, ATR, card ops) --- */
uint8_t card_status_record_buf[0xa];         /* 956e: 10-byte record built by card_rec_build_match_type */
uint8_t card_digits[0xa];                    /* 9578: card number (RE) */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t dial_pack_state_9582;                /* 9582: 1 = bad swipe, 2 = good swipe (mode2 flag) | 2 = coin/line "type 2" condition */
uint8_t line_sub;                            /* 9583: 9 = special line sub-type (coin refused path) | issuer/type class of the swiped card */

/* --- SWP: card swipe --- */
uint16_t swipe_track2_pack_word;             /* 9584 */
uint8_t dial_pack_flags_9586;                /* 9586: per-type flag byte (copied from table +7) | bit2/bit3 gate rating & route paths */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_input_wait_flag;                /* 9587 */
uint8_t swipe_active_flag;                   /* 9588 */
uint8_t call_card_charge_substate;           /* 9589 */

/* --- SWP: card swipe --- */
union swipe_dma_phys_addr_acc_u { uint32_t v; struct { uint8_t raw_0[1]; uint8_t swipe_dma_cbr_lo_shifted; uint8_t swipe_dma_cbr_hi_shifted; uint8_t raw_3[1]; } m; } swipe_dma_phys_addr_acc; /* 958a: physical-address accumulator for the DMA setup */
union swipe_expiry_u { uint16_t w; struct { uint8_t lo, swipe_session_rec_byte_a; } b; } swipe_expiry_word; /* 958e: 9590 / 958e decoded expiry words (yy<<8|mm) */
union card_bin_9590_u { uint16_t w; struct { uint8_t lo, swipe_session_rec_byte_b; } b; uint8_t raw[2]; } card_bin_9590; /* 9590: / 958e decoded expiry words (yy<<8|mm) */
uint8_t card_trailing_digits_4[4];           /* 9592: 4 trailing digits (e.g. last-4 / PIN offset) */
uint8_t ram_u8_9596;                         /* 9596 */
union rx_9597_state_u { uint16_t w; struct { uint8_t lo, hi; } b; } rx_9597_state; /* 9597: 0 / 0x11 / 0x19 capture-profile selector */
uint8_t pad_9599[1];                         /* 9599: unused RAM 9599-9599 */
uint8_t swipe_rx_enable;                     /* 959a: 1 = receiver armed */
uint8_t swipe_rx_status_code;                /* 959b */
uint8_t swipe_char_buf[0x28];                /* 959c: decoded 5-bit chars (4 data + parity) */
#ifdef MODS_SLE4442
uint8_t sle_card_active;                     /* 95c4: SLE4442 mod: 1 = an SLE4442 answered the last read-region probe */
uint8_t sle_card_atr[4];                     /* 95c5: SLE4442 mod: its answer-to-reset */
uint8_t pad_95c9[35];                        /* 95c9: unused RAM 95c9-95eb */
#else
uint8_t pad_95c4[40];                        /* 95c4: unused RAM 95c4-95eb */
#endif
uint8_t swipe_sample_buf[0xff];              /* 95ec: DMA destination: 1 sample per byte (bit0) */
uint8_t *swipe_char_wr_ptr;                  /* 96eb: cursor into swipe_char_buf */
uint8_t *swipe_sample_rd_ptr;                /* 96ed: cursor into swipe_sample_buf */
uint8_t swipe_same_count_agree;              /* 96ef: consecutive "same count" counter (max 4) */
uint8_t swipe_char_buf_fresh_flag;           /* 96f0: 1 = char buffer was cleared (nothing decoded yet) */
uint8_t swipe_rx_event_class;                /* 96f1: last classified event code (1,2,3,4,5,6,0x10) */
uint8_t swipe_dma_prev_count;                /* 96f2: previous DMA remaining-count reading */
uint8_t swipe_rx_dir_mode;                   /* 96f3: 1 = forward capture, 3 = reverse/read-out mode */
uint8_t swipe_validate_flag_a;               /* 96f4: 96f5 ES retry count, 96f4, 96f8 validate flags */
uint8_t swipe_es_retry_count;                /* 96f5: ES retry count, 96f4, 96f8 validate flags */
uint8_t swipe_rx_es_idx;                     /* 96f6: 1-based index of end sentinel (0x1F) */
uint8_t swipe_rx_fs_idx;                     /* 96f7: 1-based index of field separator (0x0D) / end */
uint8_t swipe_rx_validate_flags;             /* 96f8: 96f5 ES retry count, 96f4, 96f8 validate flags */
uint8_t swipe_event_count;                   /* 96f9: event counter */
uint8_t swipe_rx_err_bits;                   /* 96fa: decode error bits: 1 parity,2 LRC,4 bad SS/char,8 length,0x10 latched,0x20 field */
uint8_t card_cmd_enable_flag;                /* 96fb: decoded port-0x40 status bits (see swipe_sensors_read) | periph status bit2 (decoded by far_b30_60ea) */
uint8_t swipe_sensor_p40b1;                  /* 96fc: decoded port-0x40 status bits (see swipe_sensors_read) */
uint8_t swipe_sensor_any;                    /* 96fd: decoded port-0x40 status bits (see swipe_sensors_read) */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint8_t ram_96fe;                            /* 96fe */
uint8_t swipe_rx_enable_alt;                 /* 96ff */
uint8_t pad_9700[1];                         /* 9700: unused RAM 9700-9700 */
union line_current_loss_cnt_u { uint16_t w; struct { uint8_t lo, hi; } b; } line_current_loss_cnt; /* 9701 */
uint8_t line_current_loss_tick_count;        /* 9703 */
uint8_t card_async_event_flag;               /* 9704 */
uint8_t svc_fault_clear_due;                 /* 9705: zeroed when event 0x198 clears (meaning unknown) */
uint8_t service_msg_code;                    /* 9706 */

/* --- SVM: service mode UI --- */
uint8_t service_msg_prev_code;               /* 9707 */
uint8_t service_limited_flag;                /* 9708 */
uint8_t terminal_status_phase;               /* 9709 */
uint8_t boot_stage_flags;                    /* 970a */
uint8_t ncc_busy_flag_970b;                  /* 970b */
struct config_rec config_image;              /* 970c: the 156-byte provisioning image (include/config_type.h) */

/* --- DLA: DLA hand-off --- */
uint8_t ncc_tx_pending_flag;                 /* 97a8 */

/* --- RAT: rates and tariff --- */
union tariff_blk1_view tariff_blk1;          /* 97a9 */
uint8_t pad_97bc[6];                         /* 97bc: unused RAM 97bc-97c1 */
uint8_t rate_last_adj_a;                     /* 97c2 */
uint8_t rate_last_adj_b;                     /* 97c3 */
uint8_t rate_last_adj_mode;                  /* 97c4 */
union tariff_blk2_view tariff_blk2;          /* 97c5: tariff block 2 (19 B); bank_54 views it as m54_s19 / m54_s9, bank_1b as tar_blk / tar9_wtail */
uint8_t rate_adjust_flags;                   /* 97d8 */
union rate_elt_cur_view rate_elt_cur;        /* 97d9 */
union b_97e2_u { uint16_t w; struct { uint8_t lo, tariff_cmd_flags_byte; } b; } tariff_cmd_code_cur; /* 97e2 */
uint8_t tariff_flag_bits_97e4[1];            /* 97e4 */
struct rec9 tariff_rec_cur;                  /* 97e5 */
union tariff_rec_read_view tariff_rec_read;  /* 97ee */
struct tariff_step_work_blk_s tariff_step_work_blk; /* 97f7 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_timing_block[1];                /* 9805 */
uint16_t call_timing_word_a;                 /* 9806 */
uint16_t call_timing_word_b;                 /* 9808 */

/* --- RAT: rates and tariff --- */
uint16_t rate_midcall_word_a;                /* 980a */
uint8_t pad_980c[5];                         /* 980c: unused RAM 980c-9810 */
uint16_t rate_midcall_work_word;             /* 9811 */
struct tar_ctx tariff_ctx;                   /* 9813: tariff context (12 B) */
uint16_t rate_midcall_word_981f;             /* 981f */
uint8_t tariff_mode;                         /* 9821 */
uint16_t rate_midcall_word_9822;             /* 9822 */
uint16_t call_tariff_rate_amount;            /* 9824 */
uint16_t rate_midcall_word_9826;             /* 9826 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_tariff_prime_flag;              /* 9828 */
uint16_t call_msg_offset_unaligned;          /* 9829: (unaligned word) */

/* --- RAT: rates and tariff --- */
uint16_t msg_w_982b;                         /* 982b */
uint16_t rate_midcall_word_982d;             /* 982d */
uint8_t tariff_load_state;                   /* 982f */
uint8_t stats_block_tail_7b[7];              /* 9830 */

/* --- STA: statistics --- */
union stats_blk_ptr_view stats_blk_ptr;      /* 9837 */
uint16_t stats_backup_commit_seq;            /* 9839 */
uint8_t stats_block_dirty_flags;             /* 983b */
uint8_t cdr_pending_flags_983c;              /* 983c */
uint8_t craft_session_active;                /* 983d: call/mode selector (1 = card?) [unresolved] | =1 enables the "latch" block in update */
uint8_t config_sel_changed_flag;             /* 983e */
uint8_t config_sel_msg_current;              /* 983f */
uint8_t dla_handoff_flags;                   /* 9840: bit1 = dial session active */
union craft_status_bytes_u craft_status_bytes; /* 9841: per-priority pending request bytes (bit7 = in progress, low 7 = id) */
uint8_t timer_hw_input_sense_level;          /* 9849 */
uint8_t hw_input3_sense_level;               /* 984a */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_charge_commit_state;            /* 984b */
uint8_t stats_commit_state;                  /* 984c: cleared when > 4 */
uint8_t ncc_retry_index;                     /* 984d */
uint16_t cdr_seq_counter;                    /* 984e: last TCDR sequence number */
union term_fault_word_a_u { uint16_t w; struct { uint8_t lo, craft_oos_flags; } b; } term_fault_word_a; /* 9850 */
union term_fault_word_b_u { uint16_t w; struct { uint8_t lo, craft_change_flags; } b; } term_fault_word_b; /* 9852: maintenance/status latches | low byte */
union ui_cardslot_flags_u { uint16_t w; struct { uint8_t lo, ncc_call_req_flags; } b; } ui_cardslot_flags; /* 9854: low byte (declared u16 in boot.c; only the low byte is tested here) | bank_3c accesses it 8-bit (ld a,(9854); and 0dfh); matches bank_3c.c */
uint8_t terminal_status_shadow;              /* 9856 */
uint8_t terminal_status;                     /* 9857: bit7: fault event 23 (RAM defective) sticky latch; guards the non-config branches | 0x80 = fault event 23 (RAM defective, public Nortel alarm table) */
union ncc_dla_state_flags_u { uint16_t w; struct { uint8_t lo, craft_call_mode_flags; } b; uint8_t term_aux_a; } ncc_dla_state_flags; /* 9858: status bits: 1 = reset-cause seen, 2 = record fault noted | bit2 cleared by type 0x33; bits5/6 = alarm/maint hold */
uint8_t call_phase;                          /* 985a: 1/3/0x10 line/link kind (0x10 = coin-seen marker) | 2 or 3 = a mode in which keys go to task 0x1a */
uint8_t ui_mode_phase_request;               /* 985b */
uint8_t call_mode_flags_985c;                /* 985c */

/* --- OPC: opcode buffer --- */
uint8_t table_entry_scratch_20[0x14];        /* 985d */
uint8_t ncc_provision_flags;                 /* 9871 */
union ram_9872_u { uint32_t l; struct { uint16_t lo, hi; } w; } prov_checksum_shadow; /* 9872 */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint8_t ram_u8_9876;                         /* 9876 */
uint8_t ram_u8_9877;                         /* 9877 */
uint8_t tone_param_9878;                     /* 9878 */
uint8_t provision_param_9879;                /* 9879 */

/* --- CRF: craft/installer menu and operations --- */
uint16_t craft_install_clear_987a;           /* 987a */

/* --- PRV: provisioning --- */
uint8_t ncc_rec_tab_b_cursor;                /* 987c */
uint8_t call_input_flag_987d;                /* 987d */
uint8_t call_input_mode;                     /* 987e: 1 or 2 suppresses a leading 'a' */
int32_t cardslot_time_rounded;               /* 987f */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_card_digits_snapshot[0xb];      /* 9883 */
uint8_t cdr_record_snapshot[2];              /* 988e */
uint8_t call_dial_digits_snapshot[0xb];      /* 9890 */
uint8_t call_card_digits_backup[0x14];       /* 989b */
uint8_t call_snapshot_aux_buf[0x19];         /* 98af */
uint8_t cdr_flags_98c8;                      /* 98c8 */
uint8_t pad_98c9[86];                        /* 98c9: unused RAM 98c9-991e */
uint8_t cdr_pending_flag_991f;               /* 991f */

/* --- PRV: provisioning --- */
uint8_t ncc_slot_table[384];                 /* 9920 */
union cdr_list_ring_view cdr_list_ring;      /* 9aa0: CDR list ring (id 0x35) */
uint8_t ring_rec_pending_class38[0x18];      /* 9ab8 */
uint8_t ring_rec_pending_class25[0x18];      /* 9ad0 */
union ncc_alarm_queue_view ncc_alarm_queue;  /* 9ae8 */
union ncc_maint_queue_view ncc_maint_queue;  /* 9b00 */
uint8_t ring_rec_index_image[0x18];          /* 9b18 */
union table_ack_ring_view table_ack_ring;    /* 9b30: table-update-ack ring */

/* --- RAT: rates and tariff --- */
uint8_t ring_big_buf[0x3c9];                 /* 9b48 */
uint8_t tariff_cmd_table_buf[0x198];         /* 9f11 */

/* ===== 0xA000-0xAFFF  rate/config tables, ledger, line records ===== */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_input_mode_src;                 /* a0a9 */
uint8_t pad_a0aa[25];                        /* a0aa: unused RAM a0aa-a0c2 */
uint8_t ram_u8_a0c3[2];                      /* a0c3 */
uint8_t ram_u8_a0c5[1];                      /* a0c5 */
uint8_t msg_record_bytes_a0c6[1];            /* a0c6 */
uint8_t pad_a0c7[8];                         /* a0c7: unused RAM a0c7-a0ce */
union rate_triple_0_u rate_triple_0;         /* a0cf */
uint8_t rate_triple_1[3];                    /* a0d2 */
uint8_t rate_triple_2[3];                    /* a0d5 */
union rec33_table_view rec33_table;          /* a0d8: 33 call-class records of 0x21 bytes (i < 0x21 loops; ends a519, next cell a527) */
uint8_t pad_a519[14];                        /* a519: unused RAM a519-a526 */

/* --- STA: statistics --- */
int16_t charge_increment_table[0x10];        /* a527 */
uint16_t stats_count_increment_table[0x10];  /* a547 */
uint8_t coin_unit_flags_tab[0x10];           /* a567 */
uint16_t provision_percent_a577;             /* a577 */
uint16_t stats_counter_limit;                /* a579 */
uint16_t stats_blk_count_limit;              /* a57b */
int32_t stats_blk_total_limit;               /* a57d */
uint8_t pad_a581[2];                         /* a581: unused RAM a581-a582 */

/* --- UI: user interface (screens, state, tasks) --- */
uint16_t call_rate_threshold;                /* a583 */
uint8_t pad_a585[14];                        /* a585: unused RAM a585-a592 */
uint8_t call_dial_match_flags;               /* a593 */

/* --- DIA: dialling (digits, strings, parse) --- */
uint8_t dial_send_key_code;                  /* a594 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_state_fill_byte;                /* a595 */

/* --- DIA: dialling (digits, strings, parse) --- */
uint16_t dialstr_task_timeout;               /* a596 */
uint16_t dial_length_limit_a598;             /* a598 */
uint8_t call_mode_value_tbl[6];              /* a59a */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_commit_flag;                    /* a5a0 */
uint8_t call_type_gate_flag;                 /* a5a1 */
uint8_t call_mode_flag_a5a2;                 /* a5a2: distinguishes call type 6 variants */
uint8_t pad_a5a3[15];                        /* a5a3: unused RAM a5a3-a5b1 */

/* --- RAT: rates and tariff --- */
uint8_t tariff_load_flags;                   /* a5b2 */
union route_entry_pool_u route_entry_pool;   /* a5b3: entry = pool + index (index is a BYTE OFFSET) | route-entry pool (see layout above) */

/* --- CRF: craft/installer menu and operations --- */
uint8_t access_code_stored[4];               /* a85f: 4-byte packed-BCD craft access code (default "2727378" = official INSTSV default, used when no assigned code in memory / */
uint8_t pad_a863[5];                         /* a863: unused RAM a863-a867 */
uint8_t dial_select_flags;                   /* a868: option bits 0x10/0x20/0x40 = which prefix to prepend | option bits (bit0 selects the prefix variant) */

/* --- NCC: NCC network link --- */
uint8_t ncc_cfg_asci1_tx_param;              /* a869 */
uint8_t ncc_cfg_param;                       /* a86a */

/* --- DLA: DLA hand-off --- */
uint8_t dla_handoff_limit_a86b;              /* a86b */
uint8_t pad_a86c[1];                         /* a86c: unused RAM a86c-a86c */

/* --- EVT: events and event log --- */
uint16_t hw_input2_timer_ticks;              /* a86d */
uint8_t dial_prefix_a_packed[4];             /* a86f: ram tables of packed prefix digits */
uint8_t dial_prefix_b_packed[4];             /* a873: ram tables of packed prefix digits */
uint8_t dial_prefix_c_packed[4];             /* a877: ram tables of packed prefix digits */
uint8_t pad_a87b[12];                        /* a87b: unused RAM a87b-a886 */

/* --- UI: user interface (screens, state, tasks) --- */
uint16_t ui_msg_0f_timeout;                  /* a887 */
uint16_t ui_secondary_slot_timeout;          /* a889 */
uint16_t ui_menu_timeout_ticks;              /* a88b: configured menu timeout (ticks), floor 200 | timeout (ticks) used in states 3/4 */
uint16_t ui_slot_task_arg_a88d;              /* a88d */
uint16_t ui_task14_arg_a88f;                 /* a88f */
uint16_t ui_menu_timeout_b_ticks;            /* a891: timeout (ticks) for the CF_EV_TMO_B timer */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint16_t call_setup_timeout;                 /* a893 */

/* --- AUX: auxiliary device --- */
uint16_t aux_dev_threshold_a_cfg;            /* a895 */
uint8_t pad_a897[2];                         /* a897: unused RAM a897-a898 */

/* --- UI: user interface (screens, state, tasks) --- */
uint16_t ui_input_timeout_ticks;             /* a899 */
uint16_t service_msg_language_timeout;       /* a89b */
uint16_t ui_task_flags_arg;                  /* a89d */
uint16_t ui_call_screen_task_flags_a;        /* a89f */
uint8_t ui_tick_step_limit;                  /* a8a1: step limit */
uint16_t ui_call_screen_task_flags_b;        /* a8a2 */
uint8_t pad_a8a4[2];                         /* a8a4: unused RAM a8a4-a8a5 */

/* --- DIA: dialling (digits, strings, parse) --- */
uint16_t call_alt_dial_ticks_a;              /* a8a6 */
uint16_t ui_call_screen_task_flags_c;        /* a8a8 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint16_t call_setup_task9_timeout_a;         /* a8aa */
uint16_t task1c_flags_arg;                   /* a8ac */

/* --- UI: user interface (screens, state, tasks) --- */
uint16_t ui_call_screen_word_src_a;          /* a8ae */
uint16_t ui_call_screen_word_src_b;          /* a8b0 */
int16_t prompt_threshold_hi_a8b2;            /* a8b2 */
int16_t prompt_threshold_a8b4;               /* a8b4 */

/* --- DIA: dialling (digits, strings, parse) --- */
uint16_t call_alt_dial_ticks_b;              /* a8b6 */
uint16_t call_task9_timeout_b;               /* a8b8: a8c0 / a8ba / a8b8: timeouts passed to task_set_flags(9,..) */
uint16_t call_task9_timeout_c;               /* a8ba: a8c0 / a8ba / a8b8: timeouts passed to task_set_flags(9,..) */

/* --- RAT: rates and tariff --- */
uint16_t rate_msg_task_arg_a8bc;             /* a8bc */
uint8_t pad_a8be[2];                         /* a8be: unused RAM a8be-a8bf */
uint16_t call_task9_timeout_d;               /* a8c0: / a8ba / a8b8: timeouts passed to task_set_flags(9,..) */
uint16_t call_task9_default_timeout;         /* a8c2: default timer value */

/* --- AUX: auxiliary device --- */
uint16_t call_aux_task10_arg;                /* a8c4 */
uint16_t aux_dev_threshold_b_cfg;            /* a8c6 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint16_t call_tone_step_delay_c8;            /* a8c8 */
uint8_t pad_a8ca[4];                         /* a8ca: unused RAM a8ca-a8cd */

/* --- RAT: rates and tariff --- */
uint8_t rate_msg_entries[4];                 /* a8ce */
uint8_t rate_msg_start_cond_a8d2;            /* a8d2 */
uint8_t pad_a8d3[239];                       /* a8d3: unused RAM a8d3-a9c1 */
uint8_t rate_msg_start_cond_a9c2;            /* a9c2 */
uint8_t pad_a9c3[236];                       /* a9c3: unused RAM a9c3-aaae */

/* --- CRF: craft/installer menu and operations --- */
uint8_t menu_gate_crc_in_b;                  /* aaaf */
uint8_t pad_aab0[1];                         /* aab0: unused RAM aab0-aab0 */
uint8_t menu_gate_crc_in_a;                  /* aab1 */
uint8_t menu_gate_cfg_block_cmd;             /* aab2 */
uint8_t pad_aab3[1];                         /* aab3: unused RAM aab3-aab3 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_event_seq_limit;                /* aab4 */
uint8_t dial_pack_flags_aab5;                /* aab5 */
uint8_t dial_option_flags_aab6;              /* aab6: bit5 = free/special-rate override */
uint8_t aab7_mode;                           /* aab7: 0..3 selector read by dtmf_sess_reset_state */
uint8_t call_cfg_flag_aab8;                  /* aab8 */
uint8_t call_dial_flags_aab9;                /* aab9: bit6 selects the UI-vs-rating end action | (bit0 gates one hard-fault input) */

/* --- AUX: auxiliary device --- */
uint8_t call_task26_timer_units;             /* aaba */
uint8_t config_sel_byte_lo_aabb;             /* aabb */
uint8_t config_sel_byte_hi_aabc;             /* aabc */
uint8_t config_sel_aabd;                     /* aabd */
uint8_t call_mode_flags_aabe;                /* aabe */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_charge_tick_limit;              /* aabf */
uint8_t pad_aac0[1];                         /* aac0: unused RAM aac0-aac0 */

/* --- DIA: dialling (digits, strings, parse) --- */
uint8_t dial_class_entry_type3;              /* aac1 */
uint8_t dial_class_entry_type4;              /* aac2 */
uint8_t pad_aac3[4];                         /* aac3: unused RAM aac3-aac6 */
uint8_t rate_msg_option_flags;               /* aac7 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t coin_escrow_cfg_bits;                /* aac8 */

/* --- UI: user interface (screens, state, tasks) --- */
uint8_t ui_call_screen_flags;                /* aac9 */
union ledger_aaca_u { uint16_t w; struct { uint8_t lo, hi; } b; struct { uint8_t raw_0; union ledger_aacb_u { uint16_t w; struct { uint8_t lo, hi; } b; } ledger_aacb; } v1; } ledger_aaca; /* aaca */
uint8_t prompt_option_flags_aacd;            /* aacd */
uint16_t call_prompt_timer_value;            /* aace */

/* --- PER: peripheral link, queue and tasks --- */
uint16_t periph_txq_frame_checksum_word;     /* aad0 */
uint8_t pad_aad2[1];                         /* aad2: unused RAM aad2-aad2 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_phase_flags_aad3;               /* aad3 */
uint8_t call_event_cnt_limit;                /* aad4 */
uint8_t call_tone_step_arg_aad5;             /* aad5 */
uint16_t call_dispatch_timer_ticks_a;        /* aad6 */
uint16_t call_dispatch_timer_ticks_b;        /* aad8 */
uint8_t ncc_tx_gate_enable_cfg;              /* aada: flags gating the append (meaning unknown) */
uint8_t line_call_step_retry_limit;          /* aadb: configured failure limit (0 = off) */
uint8_t dial_flag_interval_cfg;              /* aadc */

/* --- DLA: DLA hand-off --- */
uint8_t ncc_call_event_limit_a;              /* aadd */
uint8_t ncc_call_event_limit_b;              /* aade */
uint8_t call_event_flags;                    /* aadf */

/* --- DIA: dialling (digits, strings, parse) --- */
uint8_t dial_number_len_param_b;             /* aae0 */
uint8_t dial_class_entry_type2;              /* aae1 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_alloc_suppress_flags;           /* aae2 */

/* --- DIA: dialling (digits, strings, parse) --- */
uint8_t dial_number_len_param_a;             /* aae3 */

/* --- LRC: line record state --- */
uint8_t latch_limit_aae4;                    /* aae4 */
uint8_t latch_limit_aae5;                    /* aae5 */

/* --- DIA: dialling (digits, strings, parse) --- */
uint8_t dial_class_entry_default;            /* aae6 */
uint8_t periph_txq_option_flags;             /* aae7 */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint16_t card_task27_arg_a;                  /* aae8 */
uint16_t card_task27_arg_b;                  /* aaea */
uint16_t card_async_timeout_c;               /* aaec */
uint16_t card_async_timeout_d;               /* aaee */
uint16_t card_async_timeout_e;               /* aaf0 */

/* --- SWP: card swipe --- */
uint16_t line_current_loss_limit;            /* aaf2 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_tone_step_hold_a;               /* aaf4 */
uint8_t call_tone_step_delay_f5;             /* aaf5 */
uint8_t call_tone_step_offset_f6;            /* aaf6 */
uint8_t call_tone_step_delay_f7;             /* aaf7 */
uint8_t call_tone_step_hold_b;               /* aaf8 */
uint8_t pad_aaf9[4];                         /* aaf9: unused RAM aaf9-aafc */
union line_records_view line_records;        /* aafd: line record table, rows of 0x39 up to node_acc2_unused at acc2 (typed views per TU: line_records_rows / _aafd / _rec39 ...) */
uint16_t node_acc2_unused;                   /* acc2 */
uint8_t pad_acc4[119];                       /* acc4: unused RAM acc4-ad3a */

/* --- CRD: smartcard (ASCI0, T=0/T=1, ATR, card ops) --- */
uint8_t key_tab_ad3b[8][8];                  /* ad3b: 8-byte key slots */

/* --- RAT: rates and tariff --- */
uint8_t rate_class_bitfield_tbl[0x10];       /* ad7b */
m54_s8 rate_tbl_ad8b[10];                    /* ad8b: rate table rows (8 B), indexed by class-1 */

/* --- CRD: smartcard (ASCI0, T=0/T=1, ATR, card ops) --- */
uint16_t card_type_nibble_tbl[0x22];         /* addb: 2-byte entries */
union card_type_tbl_view card_type_tbl;      /* ae1f: RAM issuer table (NCC-provisioned), 0x24-byte entries */

/* ===== 0xB000-0xBFFF  records, CDR/call staging, stats, task table ===== */

/* --- PLK: protocol link layer (bank 4E) --- */
uint8_t plk_tail_flags;                      /* b29f */

/* --- CRF: craft/installer menu and operations --- */
uint8_t ram_u8_b2a0[2];                      /* b2a0 */
uint8_t ram_u8_b2a2[1];                      /* b2a2 */
union craft_tel_number_rec_u craft_tel_number_rec; /* b2a3 */
uint8_t craft_ncc_num1_head[6];              /* b2a8 */
uint8_t craft_ncc_num1_tail[4];              /* b2ae */
uint8_t craft_ncc_num2_head[6];              /* b2b2 */
uint8_t craft_ncc_num2_tail[4];              /* b2b8 */

/* --- PLK: protocol link layer (bank 4E) --- */
uint32_t plk_tail_result_dword;              /* b2bc */
uint8_t pad_b2c0[18];                        /* b2c0: unused RAM b2c0-b2d1 */
union rec_b2d2_hdr_u { uint16_t w; uint8_t *p; } rec_b2d2_hdr; /* b2d2: diag-counter checksum byte pointer; 0 = diagnostics off [inferred] */
union call_stats_record_ptr_u { uint16_t w; uint8_t *p; } call_stats_record_ptr; /* b2d4: scheduler-snapshot enable/arg; 0 = off */
union rec_b2d6_hdr_u { uint16_t w; uint8_t *p; } rec_b2d6_hdr; /* b2d6 */
union rec_b2d8_hdr_u { uint16_t w; uint8_t *p; } rec_b2d8_hdr; /* b2d8 */
uint8_t index_image_valid;                   /* b2da */
uint8_t startup_rec_b2db_buf[0x64];          /* b2db */
union call_stats_record_buf_u call_stats_record_buf; /* b33f */
struct cdr_open_record_buf_s cdr_open_record_buf; /* b391 */
union cdr_call_record_buf_u cdr_call_record_buf; /* b3cc: checksum + 0x36 TCDR + 4 spare bytes */
uint8_t pad_b407[1];                         /* b407: unused RAM b407-b407 */

/* --- PER: peripheral link, queue and tasks --- */
uint8_t periph_crc16_result[2];              /* b408: /b409: crc16 result */
union ncc_record_b40a_base_u ncc_record_b40a_base; /* b40a: data CRC'd by the init handshake */

/* --- ERR: error counters --- */
uint16_t cfg_ram_init_magic;                 /* b426: 0xa55a = config RAM initialised */

/* --- NCC: NCC network link --- */
uint8_t ncc_session_tx_flag;                 /* b428 */
uint8_t cfg_ram_block[0x60];                 /* b429 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_rec_pub_const_3f;               /* b489 */
uint8_t call_rec_pub_tmp_byte;               /* b48a */
uint8_t call_rec_pub_flag_bit1;              /* b48b */
union call_rec_dial_digits_u call_rec_dial_digits; /* b48c */
uint8_t pad_b48e[8];                         /* b48e: unused RAM b48e-b495 */
uint8_t call_rec_pub_date6[6];               /* b496 */
uint8_t call_rec_pub_route_index;            /* b49c */
uint8_t call_mode_param_b49d[1];             /* b49d: current mode/phase high-nibble image */

/* --- AUX: auxiliary device --- */
uint8_t opt0_latched_flag;                   /* b49e: latched when the provisioning option flag0 test passes (set by opt0_latched_set_if_on) */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_rec_pub_flags;                  /* b49f */
uint8_t pad_b4a0[2];                         /* b4a0: unused RAM b4a0-b4a1 */
uint8_t ncc_session_flag_b4a2;               /* b4a2 */

/* --- NCC: NCC network link --- */
uint8_t ncc_req11_timestamp[4];              /* b4a3 */
uint8_t ncc_call_reason_code_copy;           /* b4a7 */
uint8_t ncc_tx_slot_sel;                     /* b4a8 */
uint8_t ncc_session_flag_b4a9;               /* b4a9 */
uint8_t ncc_req10_timestamp[6];              /* b4aa */
struct boot_state_tab_copy_b_s boot_state_tab_copy_b; /* b4b0 */
union ncc_input_status_rec_u ncc_input_status_rec; /* b4bb */
struct boot_state_tab_copy_c_s boot_state_tab_copy_c; /* b4c6 */
struct boot_state_tab_master_s boot_state_tab_master; /* b4d1 */
uint8_t pad_b4dc[3];                         /* b4dc: unused RAM b4dc-b4de */

/* --- DLA: DLA hand-off --- */
uint8_t ncc_call_req_pending_flag;           /* b4df */
uint8_t call_setup_sel_index;                /* b4e0 */

/* --- CDR: call detail records --- */
uint8_t auth_stage[8];                       /* b4e1: auth code staging (RE) */
uint8_t pad_b4e9[14];                        /* b4e9: unused RAM b4e9-b4f6 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t ram_u8_b4f7;                         /* b4f7 */
uint8_t cdr_accum_state_flags;               /* b4f8 */
union dial_digits_u dial_digits;             /* b4f9: dialed number, packed BCD, 0xEE-filled when unused */
uint8_t cdr_call_record_byte;                /* b503 */
uint8_t cdr_card_digits_rec[0xa];            /* b504 */

/* --- SWP: card swipe --- */
uint8_t cdr_card_const_rec[2];               /* b50e */
union cdr_card_bin_rec_u cdr_card_bin_rec;   /* b510 */
union cdr_card_digits2_rec_u cdr_card_digits2_rec; /* b514 */
uint8_t pad_b516[2];                         /* b516: unused RAM b516-b517 */

/* --- CAL: call engine (state, phase, route, charge) --- */
union cdr_pin_digits_rec_u cdr_pin_digits_rec; /* b518 */
uint8_t cdr_call_mode_code;                  /* b51a */
uint8_t cdr_card_slot_aux_byte;              /* b51b */

/* --- CDR: call detail records --- */
uint16_t call_charge_seq_counter;            /* b51c */
uint8_t pad_b51e[13];                        /* b51e: unused RAM b51e-b52a */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_record_snapshot_buf[0x17];      /* b52b */
uint8_t timer_event_flags;                   /* b542: bit7 = suppress deadline timer */

/* --- NCC: NCC network link --- */
uint32_t provision_table_value_b543;         /* b543 */

/* --- PRV: provisioning --- */
struct rent *audit_rec_cursor;               /* b547 */
uint8_t pad_b549[4];                         /* b549: unused RAM b549-b54c */
uint8_t dl_settings_byte_b54d;               /* b54d */

/* --- NCC: NCC network link --- */
uint8_t dl_schedule_base_time[6];            /* b54e */

/* --- DLA: DLA hand-off --- */
uint8_t dl_misc_fields_buf[10];              /* b554 */
uint8_t dl_misc_byte_b55e;                   /* b55e */
uint8_t dl_settings_field_b55f[7];           /* b55f */
uint8_t dl_settings_field_b566[6];           /* b566 */

/* --- HK: hook tables --- */
uint8_t hook_count_limit_b56c;               /* b56c */

/* --- DLA: DLA hand-off --- */
uint8_t dl_misc_pair_buf[2];                 /* b56d */
uint8_t dl_misc_word_b56f;                   /* b56f */
uint8_t dl_settings_field_b570[0x20];        /* b570 */
uint8_t dl_settings_field_b590[0x20];        /* b590 */

/* --- DSC: descriptor pool/vtables --- */
uint8_t desc_sweep_enable;                   /* b5b0: bit 7 gates the sweep [inferred] */
uint8_t pad_b5b1[6];                         /* b5b1: unused RAM b5b1-b5b6 */

/* --- CDR: call detail records --- */
uint32_t trn_amount_a;                       /* b5b7: amount added by the mode-1 ("TRN") accumulate */
uint8_t pad_b5bb[68];                        /* b5bb: unused RAM b5bb-b5fe */

/* --- TRC: trace ring --- */
uint16_t stat_counter_tab[0xe];              /* b5ff: 14 u16 counters */
uint8_t pad_b61b[32];                        /* b61b: unused RAM b61b-b63a */

/* --- DSC: descriptor pool/vtables --- */
uint16_t desc_sweep_period;                  /* b63b: re-arm argument for task 0x32 */
uint32_t desc_expire_ticks;                  /* b63d: /b63f expiry threshold [inferred] */
uint8_t desc_sweep_batch;                    /* b641: slots examined per sweep run */

/* --- SIO: serial I/O (ASCI, CSIO) --- */
uint8_t uart1_asci_hook_arg_a;               /* b642 */
uint8_t uart1_asci_hook_arg_b;               /* b643 */

/* --- PCH: protocol channels A/B --- */
uint8_t pchan_endpoint_cmd_ctx_p1[0x24];     /* b644 */
uint16_t pchan_endpoint_cmd_ctx_p2;          /* b668 */
struct t3_b42 g_b66a;                        /* b66a */
struct t3_b42 g_b66d;                        /* b66d */
uint8_t pchan_a_session_limit_a;             /* b670 */
uint8_t pchan_a_session_limit_b;             /* b671 */
uint16_t pchan_a_window_max;                 /* b672 */
uint8_t pchan_a_window_divisor_a;            /* b674 */
uint8_t pchan_a_window_divisor_b;            /* b675 */
uint16_t pchan_a_task_evt_flags_1;           /* b676 */
uint16_t pchan_a_task_evt_flags_2;           /* b678 */
uint16_t pchan_a_task_evt_flags_3;           /* b67a */
uint16_t pchan_a_task_evt_flags_4;           /* b67c */

/* --- PLK: protocol link layer (bank 4E) --- */
uint8_t pchan_b_rx_count_max;                /* b67e */
uint8_t pchan_b_rx_count_max_alt;            /* b67f */
uint8_t b_data_timeout;                      /* b680: deadline constant used by pchan_b_open_request */
uint8_t pad_b681[1];                         /* b681: unused RAM b681-b681 */
uint16_t pchan_b_tx_evt_flags;               /* b682 */
uint16_t pchan_b_rx_evt_flags_2;             /* b684 */
uint16_t pchan_b_rx_limit;                   /* b686 */
uint16_t pchan_b_rx_evt_flags_4;             /* b688 */
uint16_t pchan_b_tx_threshold_a;             /* b68a */
uint16_t pchan_b_tx_threshold_b;             /* b68c */
uint16_t pchan_b_rx_threshold;               /* b68e */
uint8_t pad_b690[784];                       /* b690: unused RAM b690-b99f */

/* --- NCC: NCC network link --- */
uint8_t ncc_speed_flag;                      /* b9a0: selects the timing set */
uint16_t cfg_task_evt_flags_1;               /* b9a1: / b9a3 config timer values (ticks) */
uint16_t cfg_task_evt_flags_2;               /* b9a3: b9a1 / b9a3 config timer values (ticks) */
uint16_t cfg_line_dial_evt_flags_a;          /* b9a5 */
uint16_t cfg_line_dial_evt_flags_b;          /* b9a7 */

/* --- DTM: DTMF --- */
uint16_t cfg_dtmf_evt_flags;                 /* b9a9: config word, non-zero enables the 2-stage send */
uint8_t pad_b9ab[2];                         /* b9ab: unused RAM b9ab-b9ac */
uint16_t cfg_line_dial_evt_flags_c;          /* b9ad */
uint8_t pad_b9af[2];                         /* b9af: unused RAM b9af-b9b0 */
uint8_t slot_cfg_b9b1[5][3];                 /* b9b1: 3-byte config records indexed by c */

/* --- LIN: line control and line events --- */
uint8_t line_call_status_flags_b9c0;         /* b9c0 */

/* --- DLA: DLA hand-off --- */
uint8_t line_call_status_flags_2;            /* b9c1 */
uint8_t cfg_call_retry_limit;                /* b9c2: max retries */
uint16_t config_checksum_stored_1;           /* b9c3 */
uint16_t config_checksum_stored_2;           /* b9c5 */
uint8_t hook_count_flags_b9c7;               /* b9c7: bit0/2 = scheduled DL pending, bit1 = go acknowledged, bit3 = see x1-download-agent.md */

/* --- NCC: NCC network link --- */
uint8_t ncc_record_b9c8_base;                /* b9c8 */
uint8_t pad_b9c9[1];                         /* b9c9: unused RAM b9c9-b9c9 */
uint16_t ncc_queue_slot_match_word;          /* b9ca: b9cf/b9ca: match keys for ncc_queue_slot_matches modes 0 and 4 */
uint8_t pad_b9cc[1];                         /* b9cc: unused RAM b9cc-b9cc */
uint8_t ncc_queue_slot_match_byte;           /* b9cd: match key for mode 3 */
uint8_t pad_b9ce[1];                         /* b9ce: unused RAM b9ce-b9ce */
uint16_t ncc_queue_slot_match_word2;         /* b9cf: /b9ca: match keys for ncc_queue_slot_matches modes 0 and 4 */
uint8_t ncc_msg_record_flag_buf[5];          /* b9d1: 5-byte field copied in for type 0x0a (RE) */
uint8_t pad_b9d6[6];                         /* b9d6: unused RAM b9d6-b9db */
uint8_t ncc_cdr_pending_bits;                /* b9dc */
uint8_t ncc_ring_record_index;               /* b9dd: round-robin index into the 12-entry index table (0..11) */
uint8_t ncc_call_idle_counter_b;             /* b9de */
uint8_t ncc_call_event_counter;              /* b9df */
uint8_t ncc_call_req_active_flag;            /* b9e0: Batch2 roled, naming-fidelity */
uint8_t ncc_tx_suppress_flag;                /* b9e1: flags gating the append (meaning unknown) | Batch2 roled, naming-fidelity */
uint16_t ncc_session_timeout_ticks;          /* b9e2 */
uint16_t ncc_provision_rec_len;              /* b9e4: running write cursor for the opcode-class record copy (0 = idle) */
uint8_t ncc_tx_build_flags;                  /* b9e6: (session.c: ncc_ack_flags) */
uint8_t ncc_next_tx_type;                    /* b9e7 */
uint8_t dla_handoff_pending_a;               /* b9e8: b? current tx record type (session.c) | see session.c */
uint8_t ncc_tx_record_loop_counter;          /* b9e9 */
uint8_t ncc_link_event_code;                 /* b9ea */
uint16_t ncc_link_event_flags;               /* b9eb */
union dla_handoff_pending_b_u { uint16_t w; struct { uint8_t lo, modem_variant_flags; } b; } dla_handoff_pending_b; /* b9ed: (byte store here) */
uint8_t pad_b9ef[2];                         /* b9ef: unused RAM b9ef-b9f0 */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint8_t card_c3_shadow;                      /* b9f1: port 0xc3 shadow */

/* --- CRD: smartcard (ASCI0, T=0/T=1, ATR, card ops) --- */
uint8_t card_power_status_flags;             /* b9f2: card line output shadow (bit3 = RST/power line) | port 0xc2 shadow */
uint8_t card_bus_c1_shadow;                  /* b9f3 */
uint8_t card_c0_shadow;                      /* b9f4: port 0xc0 shadow */
uint8_t port63_out_shadow;                   /* b9f5 */
uint8_t ctrl43_out_shadow;                   /* b9f6: port 0x43 output shadow */
uint8_t eeprom_ctrl_shadow;                  /* b9f7: port 0x42 control latch shadow | the 0x42 control-latch shadow */
uint8_t port41_out_shadow;                   /* b9f8: shadow of the shared port 0x41 output latch (modem.c calls it port41_out_shadow) | output latches for 0x40 / 0x41 */

/* --- HK: hook tables --- */
uint16_t terminal_cond_msg_id;               /* b9f9: Batch2 roled, naming-fidelity */
uint8_t craft_install_check_code;            /* b9fb */
uint8_t event_error_count;                   /* b9fc: (event.c: error_count) */
Tcb *cur_tcb;                                /* b9fd: the currently-running task's TCB */
uint16_t ctx_stack_ptr;                      /* b9ff: saved context stack pointer (scheduler_loop, asm only) */
uint8_t pad_ba01[8];                         /* ba01: unused RAM ba01-ba08 */

/* --- TMR: timers --- */
uint8_t timer_table_base[225];               /* ba09 */
Tcb task_table[0x36];                        /* baea: 54 task control blocks (24 B each, span baea..bffa) */
uint8_t rtc_epoch_convert_status;            /* bffa */
union rtc_date_time_bytes_u rtc_date_time_bytes; /* bffb: six binary date/time bytes (yy mm dd hh mi ss order [inferred]) | 6-byte timestamp copy of the RTC image at c001 */

/* ===== 0xC000-0xCFFF  kernel/ISR flags, UART1, descriptor pools, pchan, APDU ===== */
union dl_schedule_timer_arg_u { uint32_t l; int32_t sl; struct { uint16_t lo, hi; } w; } dl_schedule_timer_arg; /* c001: n0_c001: running wall-clock epoch (RTC seconds) | live RTC words snapshotted into the frame */
union timer_now_u { uint32_t l; int32_t sl; struct { uint16_t lo, hi; } w; struct { uint8_t b0, b1, b2, b3; } b; uint8_t raw[4]; } timer_now; /* c005: /c007: scheduler scratch words (written by the snapshot setup) | n0_c005: scratch result of the re-arm expiry */
uint8_t pad_c009[2];                         /* c009: unused RAM c009-c00a */
evgrp0_t event_grp0;                         /* c00b: task event group of the current task: b.ctl_events = control events (bits 0..3), b.line_call_status_flags */
evgrp23_t event_grp23;                       /* c00d: queue/aux event bits: b.queue_events, b.menu_event_flags */
uint8_t task_event_handle_c00f;              /* c00f */

/* --- SWP: card swipe --- */
uint8_t track2_pack_hi_nibble[1];            /* c010 */
uint8_t track2_pack_lo_nibble;               /* c011 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_charge_update_pending_flag;     /* c012 */
uint8_t call_display_toggle_flag;            /* c013 */
uint8_t tone_pulse_seen_flag;                /* c014 */
uint8_t tone_gap_ok_flag;                    /* c015 */
uint8_t tone_gap_active_flag;                /* c016 */
uint8_t tone_step_reserved_flag_c017;        /* c017 */
uint8_t tone_prev_count_c018;                /* c018 */
uint8_t tone_gap_count_small;                /* c019 */
uint32_t tone_gap_count_a_u32;               /* c01a */
uint32_t tone_gap_count_b_u32;               /* c01e */
uint16_t tone_start_tick_c022;               /* c022 */
uint16_t tone_gap_start_tick_c024;           /* c024 */
uint16_t tone_pulse_elapsed_ticks;           /* c026 */
uint16_t tone_gap_elapsed_ticks;             /* c028 */

/* --- PER: peripheral link, queue and tasks --- */
uint8_t periph_sub_state;                    /* c02a: sub-handshake result (0 = idle, 1 = started) | sub-handshake result */
uint8_t periph_handshake_retry_count;        /* c02b: sub-handshake attempt counter ('D' does not count) */
uint8_t periph_link_mode;                    /* c02c: link mode 0..3 (3 = failed/recovering) [inferred] */
uint8_t periph_hw_busy_flag;                 /* c02d */
uint8_t periph_xfer_outbound_flag;           /* c02e: 1 = outbound transfer direction [inferred] */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint16_t sram_integrity_magic;               /* c02f */
uint8_t terminal_cond;                       /* c031: terminal condition / boot phase */
uint8_t crit_nest;                           /* c032 */
union ring_flags_u { uint16_t w; struct { uint8_t lo, craft_error_flags; } b; } ring_flags; /* c033: control flags (bit 0x20 of hi byte = error latched) | -- scheduler/system flag word (OR'd with progress) */
uint8_t pad_c035[3];                         /* c035: unused RAM c035-c037 */
uint8_t ctx_nest_level;                      /* c038: scheduler context nesting level (asm only) */
uint8_t pad_c039[3];                         /* c039: unused RAM c039-c03b */

/* --- TMR: timers --- */
uint8_t isr_flag_c03c;                       /* c03c: uptime tick service flag (asm only) */
uint16_t os_tick;                            /* c03d: @ 0xC03D -- PRT0 timer ISR increments this | PRT0 tick counter */
uint32_t os_tick32;                          /* c03f: 32-bit tick extension (asm-only label) */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint8_t sched_flags_c043;                    /* c043: scheduler flags (asm only) */

/* --- TMR: timers --- */
uint8_t wdog_kick_flag;                      /* c044: Batch1 roled singleton (naming-fidelity) */
uint8_t wdog_miss_count;                     /* c045: Batch1 roled singleton (naming-fidelity) */
uint8_t pad_c046[1];                         /* c046: unused RAM c046-c046 */
union nvram_time_window_ref_u { uint32_t l; struct { uint16_t lo, hi; } w; } nvram_time_window_ref; /* c047 */
uint8_t pad_c04b[2];                         /* c04b: unused RAM c04b-c04c */
uint8_t craft_error_count_clear;             /* c04d */
uint8_t pad_c04e[1];                         /* c04e: unused RAM c04e-c04e */

/* --- PRV: provisioning --- */
uint8_t ncc_rec_tab_a_cursor;                /* c04f */
uint8_t pad_c050[1];                         /* c050: unused RAM c050-c050 */
uint8_t vfd_bringup_stage;                   /* c051 */

/* --- SIO: serial I/O (ASCI, CSIO) --- */
void (*asci1_rx_vec_c052)(void);             /* c052: indirect rx handler; jp (hl) target in the 6e98 trampoline [inferred rx] */
void (*asci1_tx_vec_c054)(void);             /* c054: indirect tx handler; jp (hl) target in the 6ebc trampoline [inferred tx] */
uint8_t uart1_ring_buf_c056[20];             /* c056 */
uint8_t uart1_ring_buf_c06a[20];             /* c06a */
uint16_t ram_word_c07e;                      /* c07e */
uint16_t ram_word_c080;                      /* c080 */
uint8_t pad_c082[4];                         /* c082: unused RAM c082-c085 */
uint16_t ram_word_c086;                      /* c086 */
uint16_t ram_word_c088;                      /* c088 */
uint8_t pad_c08a[2];                         /* c08a: unused RAM c08a-c08b */
uint16_t ram_word_c08c;                      /* c08c */
uint16_t ram_word_c08e;                      /* c08e */
uint16_t asci1_hook_countdown;               /* c090: asci_hook_countdown_call: 16-bit countdown, jumps through ram_word_c08e at zero; ISR reloads its low byte from Xc09a */
uint8_t ram_byte_c092;                       /* c092 */
uint8_t pad_c093[1];                         /* c093: unused RAM c093-c093 */
uint8_t *tx_next;                            /* c094 */
uint16_t tx_count;                           /* c096: bytes left in this chunk */
uint8_t asci1_rx_err_latched;                /* c098: asci1_rx_isr_byte: latched copy of the accumulated ASCI1 error bits; >>4 is the 3rd arg of far_b00_751c */
uint8_t asci1_rx_err_acc;                    /* c099: asci1_rx_isr_byte: ORs in stat&0x70 per received byte, latched to Xc098 and cleared on a record end */
uint8_t asci1_hook_reload;                   /* c09a: asci_hook_table_init stores its argument here; rx ISR copies it into the countdown low byte */
uint8_t rx_signalled;                        /* c09b */
uint8_t rx_full;                             /* c09c */
uint8_t rx_status;                           /* c09d: 0x10 = overflow/errors flagged */
union rx_wr_u { uint16_t w; uint8_t *p; } rx_wr; /* c09e: write cursor */
union rx_rd_u { uint16_t w; uint8_t *p; } rx_rd; /* c0a0: read cursor */
uint8_t uart1_buf_base_ptr[0x100];           /* c0a2 */
uint8_t pad_c1a2[44];                        /* c1a2: unused RAM c1a2-c1cd */
uint8_t uart1_tx_buf_ptr[0x20];              /* c1ce: -- 0x20-byte tx chunk staging */
uint8_t tx_chunk_len;                        /* c1ee: bytes in the current tx chunk */
uint32_t tx_ptr;                             /* c1ef */
uint16_t tx_sent;                            /* c1f3 */
uint16_t tx_remaining;                       /* c1f5 */
uint8_t uart1_tx_busy;                       /* c1f7 */
uint8_t uart1_open_cfg_c1f8;                 /* c1f8 */
uint16_t uart1_open_cfg_c1f9;                /* c1f9 */
uint8_t uart1_open_cfg_c1fb;                 /* c1fb */
uint16_t uart1_open_cfg_c1fc;                /* c1fc */
uint8_t uart1_open_cfg_param;                /* c1fe */
uint8_t uart1_open_flag_c1ff;                /* c1ff */
uint8_t uart1_open_options;                  /* c200 */
uint16_t uart1_open_param_word0;             /* c201 */
uint16_t uart1_open_param_word1;             /* c203 */
struct b3 n0_c205;                           /* c205 */
struct b3 n0_c208;                           /* c208 */

/* --- HK: hook tables --- */
uint8_t b4e_link_txq_base[2];                /* c20b */
uint16_t hook_vec_ptr_2;                     /* c20d */
uint16_t ram_u16_c20f;                       /* c20f */
uint16_t ram_u16_c211;                       /* c211 */
uint16_t hook_vec_ptr_3;                     /* c213 */

/* --- PLK: protocol link layer (bank 4E) --- */
uint16_t b4e_txq_write_ptr;                  /* c215 */

/* --- HK: hook tables --- */
uint16_t b4e_txq_read_ptr;                   /* c217 */
uint16_t ram_u16_c219;                       /* c219 */
uint16_t ram_u16_c21b;                       /* c21b */
uint8_t ram_u8_c21d;                         /* c21d */
uint8_t ram_u8_c21e;                         /* c21e */
uint16_t ram_u16_c21f;                       /* c21f */
uint16_t ram_u16_c221;                       /* c221 */

/* --- PLK: protocol link layer (bank 4E) --- */
uint16_t b4e_txq_pending_bytes;              /* c223 */

/* --- HK: hook tables --- */
uint16_t ram_u16_c225;                       /* c225 */
uint16_t ram_u16_c227;                       /* c227 */
uint16_t hook_countdown;                     /* c229: hook_countdown_call: 16-bit countdown, jumps through hook_vec_ptr_1 (c22b) at zero */
uint16_t hook_vec_ptr_1;                     /* c22b */
uint16_t ram_u16_c22d;                       /* c22d */
uint16_t ram_u16_c22f;                       /* c22f */
uint16_t ram_u16_c231;                       /* c231 */
uint16_t b4e_txq_write_mark;                 /* c233 */
uint8_t ram_u8_c235;                         /* c235 */
uint8_t ram_u8_c236;                         /* c236 */
uint8_t pad_c237[2];                         /* c237: unused RAM c237-c238 */
uint8_t b4e_state_c239;                      /* c239 */
uint8_t ram_u8_c23a;                         /* c23a */
uint8_t ram_u8_c23b;                         /* c23b */
uint8_t ram_u8_c23c;                         /* c23c */
uint8_t b4e_event_flag_c23d;                 /* c23d */
uint8_t ram_u8_c23e;                         /* c23e */
uint8_t ram_u8_c23f;                         /* c23f */

/* --- PLK: protocol link layer (bank 4E) --- */
uint8_t b4e_abort_pending_flag;              /* c240 */
uint8_t pad_c241[2];                         /* c241: unused RAM c241-c242 */

/* --- SVM: service mode UI --- */
uint8_t all_clear_pending;                   /* c243: pending flag: the next function (bank_09:599e) tests it, posts * func_0x4930(0x63, 1, 0) and clears it. Role beyond that */
uint16_t tariff_code_word;                   /* c244 */

/* --- PER: peripheral link, queue and tasks --- */
uint8_t periph_retry_loop_count;             /* c246: retry-loop counter, saturates at 100 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint32_t call_charge_adjust_u32;             /* c247 */

/* --- CRD: smartcard (ASCI0, T=0/T=1, ATR, card ops) --- */
uint8_t card_mult;                           /* c24b: unit multiplier {1,5,10,25} (mult_lut[(v&3)]) */
uint8_t des_key_c24c[8][0x81];               /* c24c: 0x81-byte DES key cache records, byte0 = ready */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t c654;                                /* c654: bit0 = ... [inferred] */
uint8_t alt_digit_mode_flag;                 /* c655 */
uint8_t alt_digit_timer_ticks;               /* c656: x10 = timer ticks */
uint8_t alt_digit_buf[4];                    /* c657 */
uint8_t call_alt_digit_flag;                 /* c65b */

/* --- EVT: events and event log --- */
uint8_t event_ring_next_slot;                /* c65c: next event-ring slot, 0..99 */

/* --- PER: peripheral link, queue and tasks --- */
uint8_t periph_msg_tx_accepted_flag;         /* c65d: set to 1 after a frame is accepted for tx */
struct periph_msg_slot periph_msg_pool[2];   /* c65e: peripheral message pool (PERIPH_MSG_SLOTS slots of 251 B) */
uint8_t card_active_family;                  /* c854: 0x0f = none */

/* --- TRC: trace ring --- */
uint8_t trace_enabled;                       /* c855 */
uint32_t trace_mark;                         /* c856: saved cursor (set on route error) */
uint32_t trace_last;                         /* c85a: phys addr of last record */
uint32_t trace_start;                        /* c85e: phys addr of record 0 */
uint32_t trace_cursor;                       /* c862: phys addr of next record */
uint16_t trace_idx;                          /* c866: next record index */
uint8_t route_pending;                       /* c868: a deferred message is waiting */
uint8_t *route_pending_msg;                  /* c869 */
uint8_t route_cur;                           /* c86b: current endpoint, 0xf = none */
union route_pair_view route_pair;            /* c86c: {a,b} per endpoint; {0xf,0xf} = unpaired */
uint8_t periph_reinit_active;                /* c88a: 1 while periph_stack_reinit runs */

/* --- DSC: descriptor pool/vtables --- */
uint16_t desc_sweep_cursor;                  /* c88b: expire-sweep position */
uint8_t desc_cache_victim_rr;                /* c88d: 0/1 round-robin eviction hint */
uint8_t b42_busy;                            /* c88e: 1 while a "cursor" wrapper runs (offsets come from desc.cursor) | bank_42 busy flag (cleared at init) */
uint8_t desc_pool_lock;                      /* c88f: nonzero = pool locked (gate fails) */

/* --- BUF: buffers, rings, chains --- */
uint8_t bufchain_scratch_buf[100];           /* c890 */
union class_rec4_view class_rec4;            /* c8f4: per-owner 4-byte record, template 5f85 */

/* --- SVC: service handles --- */
union class_rec2_view class_rec2;            /* c944: per-owner 2-byte record, template 5f83 */

/* --- DSC: descriptor pool/vtables --- */
uint16_t desc_free_low_water;                /* c96c: minimum free count seen */
uint16_t desc_free_count;                    /* c96e: free descriptors left */
struct desc_pool_table_s desc_pool_table;    /* c970: free-id ring head/tail (init 100,100) */
uint8_t desc_tag_counter;                    /* cb02: last allocation tag | rolling tag */

/* --- PCH: protocol channels A/B --- */
uint16_t b42_reply_ptr;                      /* cb03 */
uint8_t b42_busy2;                           /* cb05 */
uint8_t b42_in_handler;                      /* cb06: re-entrancy flag */
union b42_sess_view b42_sess;                /* cb07: bank_42 session block (view struct b42_sess_t = b42_sess_cb07) */
a_rx_stash_t a_rxbuf;                        /* cb0e: hex-header stash: buf[0x15] + a_rxcount + a_can_run */
pchan_outq_t a_outq4;                        /* cb25: queue 4 outbound, deliver = thunk 45:5028 */
pchan_outq_t a_outq3;                        /* cb2a: queue 3 outbound, deliver = thunk 45:5012 */
pchan_inq_t a_dataq_in;                      /* cb2f: queue 4 inbound (raw wire bytes), evmask 0x10 */
pchan_inq_t a_cmdq_in;                       /* cb35: queue 3 inbound (opcodes f7/f8/f9), evmask 8 */
a_sess_blk_t a_session_blk;                  /* cb3b */
union pchan_a_view pchan_a;                  /* cb5d: channel A session record (drivers/pchan_state.h); close_code_a..retry_count = cb5e..cb62 */
uint8_t b_rx_state;                          /* cb63: 0 hunt / 1 data / 2 BCC / (else logs 0x1e) */
uint8_t b_rx_count;                          /* cb64: raw wire bytes accumulated (limit <=0xfd; asm: incl. escape prefixes) */
uint8_t b_esc_pending;                       /* cb65: unescape delay-line holds a byte */
uint8_t b_esc_byte;                          /* cb66 */
uint8_t b_term;                              /* cb67: terminator seen (0x17 / 0x03 / 0x04) */
uint8_t b_bcc;                               /* cb68: running XOR checksum */
uint8_t b_rx_err;                            /* cb69: frame error flag */
union bufh_view b_frame_h;                   /* cb6a: frame buffer chain being assembled */
pchan_outq_t b_outq4;                        /* cb6e: deliver = thunk 4b:5028 */
pchan_outq_t b_outq3;                        /* cb73: deliver = thunk 4b:5012 */
pchan_inq_t b_dataq_in;                      /* cb78: queue 4 inbound, evmask 4 */
pchan_inq_t b_cmdq_in;                       /* cb7e: queue 3 inbound, evmask 2 */
union b4e_hold_view b4e_hold;                /* cb84 */
union b4e_tx_pend_flag_view b4e_tx_pend_flag; /* cb8e */
union pchan_b_view pchan_b;                  /* cb98: channel B session record; tx_aux_flag/rx_state/rx_frame_count = cb9a/cb9c/cb9d */

/* --- PLK: protocol link layer (bank 4E) --- */
uint16_t plink_tx_queue_record_ptr;          /* cb9e */
uint8_t plink_xfer_mode;                     /* cba0 */
uint8_t plink_abort_state;                   /* cba1 */
uint8_t plink_reset_phase;                   /* cba2 */
uint8_t plink_event_counter;                 /* cba3 */
uint8_t plink_txq_record_len;                /* cba4 */

/* --- DIA: dialling (digits, strings, parse) --- */
union sm_cba5_dial_ctx_view sm_cba5_dial_ctx; /* cba5: dial-string session context (call/dialtype.h) */
uint8_t dial_prefix_work_buf[0x18];          /* cba7: 0x18-byte prefix/number work string */
uint8_t dial_string_state;                   /* cbbf: 0 idle, 1 starting, 2/3 running */
uint8_t dial_string_step;                    /* cbc0: task-0x28 state 0..0x17 */

/* --- CRD: smartcard (ASCI0, T=0/T=1, ATR, card ops) --- */
union card_slot_ctl_ptr_view card_slot_ctl_ptr; /* cbc1: current card slot control record (bank_5a) */
uint8_t card_asci0_rdr_copy;                 /* cbc3 */
uint8_t card_asci0_errmask;                  /* cbc4: STAT0 error bits treated as a good byte (0x20 = PE for inverse conv.) */
uint8_t card_asci0_stat_copy;                /* cbc5 */
struct card_ctx *card_atr_ctx;               /* cbc6: ATR receive context */
struct card_ctx *card_t0_ctx;                /* cbc8: T=0 exchange context */
struct card_ctx *card_t1_ctx;                /* cbca: T=1 exchange context */
uint8_t pad_cbcc[2];                         /* cbcc: unused RAM cbcc-cbcd */

/* --- LRC: line record state --- */
uint8_t lrc_latch_a;                         /* cbce */
uint8_t lrc_latch_b;                         /* cbcf */
uint8_t cardslot_timestamp_valid_flag;       /* cbd0 */
uint8_t lrec_valid_flag;                     /* cbd1 */
uint8_t cardslot_active_flags[8];            /* cbd2: 8 card-slot state bytes, 1 = active */
uint8_t lrec_prev_copy_a[0x10];              /* cbda */
uint8_t lrec_prev_copy_b[1];                 /* cbea */
uint8_t pad_cbeb[1];                         /* cbeb: unused RAM cbeb-cbeb */
uint8_t lrec_number_field[0xa];              /* cbec */
uint32_t cardslot_expiry_ref_u32;            /* cbf6 */
union lrec_current_record_u lrec_current_record; /* cbfa: current line-record (16 bytes) */

/* --- CMD: command tables --- */
uint8_t cmd_slot_d_task_group;               /* cc0a */
uint16_t cmd_slot_d_result;                  /* cc0b */
uint16_t cmd_slot_d_result_default;          /* cc0d */
uint8_t cmd_slot_c_task_group;               /* cc0f */
uint8_t pad_cc10[10];                        /* cc10: unused RAM cc10-cc19 */
uint16_t cmd_slot_c_result_cc1a;             /* cc1a */
uint16_t cmd_slot_c_result_cc1c;             /* cc1c */
uint16_t cmd_slot_c_result_cc1e;             /* cc1e */
uint8_t cmd_slot_b_task_group;               /* cc20 */
uint16_t cmd_slot_b_result_cc21;             /* cc21 */
uint16_t cmd_slot_b_result_cc23;             /* cc23 */
struct cmd_entry *cmd_cursor;                /* cc25: current command table entry */
uint8_t cmd_cursor_state_flags;              /* cc27: bit3 -> cmd_cursor_state_update */
uint8_t cmd_busy_flags;                      /* cc28: bit0/1/2/3 = walker/cursor/handler4/queue busy */
uint8_t cmd_req_len;                         /* cc29: queued request length/aux */
uint8_t cmd_req_payload_buf[0x20];           /* cc2a: queued request payload (up to 16 bytes) */
uint8_t cmd_req_code;                        /* cc4a: queued request code */
uint8_t cmd_init_mode;                       /* cc4b: mode passed to modreg_init_all */

/* --- BMP: bitmap and bus-lock --- */
uint8_t cmd_bus_lock_bitmap[6];              /* cc4c */

/* --- APD: APDU protocol (card command layer) --- */
apdu_fn apdu_cont;                           /* cc52: pending continuation (0 = none), a function addr */
uint8_t apdu_cmd_len;                        /* cc54 */
struct apdu_cmd_buf_s apdu_cmd_buf;          /* cc55: copy of the incoming command (len in apdu_cmd_len) */
union apdu_u32_lo_u { uint32_t l; struct { uint16_t lo, hi; } w; } apdu_u32_lo; /* cc7b: /cc7d: 32-bit value stashed by slot5 handler | same 32-bit value as one store */
uint8_t pad_cc7f[2];                         /* cc7f: unused RAM cc7f-cc80 */

/* BSSZ: zero-initialised cells, placed by SLINK right after MALLOC's (__freep/__heap_base at CC81-CC84) */
uint8_t pad_cc85 = 0;                        /* cc85: unused RAM cc85-cc85 */
uint16_t sram_magic_cc86 = 0;                /* cc86 */
