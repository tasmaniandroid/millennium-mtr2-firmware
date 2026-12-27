/* RAMCELLS.C -- the RAM map 8766-CB71 (BSS), CB76-CB77 (BSSZ).
   Every RAM cell of the range is defined once, in address order, the unused gaps as pad_XXXX arrays.
   The modules that use a cell see its declaration in GLOBALS.H.

   Layout: SLINK places BSS in link order, which does not follow the address order of the cells of
   8766-CB71 and the modules that use them, so the original kept its RAM as one map in address
   order (the period ram.c idiom); this unit reproduces it.  Where it lands:
     8766-CB71  the ordinary BSS, right after the C library's (ERRNO, MMU180, MALLOC at 86E6-8765;
                FW.LNK (BSS,start=86E6h)); this object is linked right after ABSSYMS
     CB76-CB77  BSSZ (zero-initialised), right after MALLOC's __freep/__heap_base (CB72-CB75;
                FW.LNK (BSSZ,start=0CB72h))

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
extern uint8_t pad_cb70[2];
extern union apdu_u32_lo_u apdu_u32_lo;
extern struct apdu_cmd_buf_s apdu_cmd_buf;
extern uint8_t apdu_cmd_len;
extern apdu_fn apdu_cont;
extern uint8_t cmd_bus_lock_bitmap[7];
extern uint8_t cmd_init_mode;
extern uint8_t cmd_req_code;
extern uint8_t cmd_req_payload_buf[0x20];
extern uint8_t cmd_req_len;
extern struct cmd_entry *cmd_cursor;
extern uint16_t cmd_slot_b_result_cc23;
extern uint16_t cmd_slot_b_result_cc21;
extern uint8_t cmd_slot_b_task_group;
extern uint16_t cmd_slot_c_result_cc1e;
extern uint16_t cmd_slot_c_result_cc1c;
extern uint16_t cmd_slot_c_result_cc1a;
extern uint8_t pad_cb02[10];
extern uint8_t cmd_slot_c_task_group;
extern uint16_t cmd_slot_d_result_default;
extern uint16_t cmd_slot_d_result;
extern uint8_t cmd_slot_d_task_group;
extern union lrec_current_record_u lrec_current_record;
extern union lrec_current_record_u lrec_prev_copy_b;
extern uint8_t lrec_prev_copy_a[0x10];
extern uint8_t cardslot_active_flags[8];
extern uint8_t lrc_latch_b;
extern uint8_t lrc_latch_a;
extern struct card_ctx *card_t1_ctx;
extern struct card_ctx *card_t0_ctx;
extern struct card_ctx *card_atr_ctx;
extern uint8_t card_asci0_stat_copy;
extern uint8_t card_asci0_errmask;
extern uint8_t card_asci0_rdr_copy;
extern union card_slot_ctl_ptr_view card_slot_ctl_ptr;
extern uint8_t ram_u8_cab6;
extern uint8_t ram_u8_cab5;
extern uint8_t ram_u8_cab4;
extern uint8_t ram_u8_cab3;
extern uint8_t ram_u8_cab2;
extern uint8_t call_0d_substate;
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
extern uint32_t call_charge_adjust_u32;
extern uint8_t ram_u8_c11e;
extern uint8_t periph_link_mode;
extern uint8_t periph_xfer_outbound_flag;
extern uint8_t periph_hw_busy_flag;
extern uint8_t periph_handshake_retry_count;
extern uint8_t periph_sub_state;
extern uint8_t periph_retry_loop_count;
extern uint8_t pad_c114[4];
extern uint16_t tariff_code_word;
extern uint8_t craft_alarm_view_idx;
extern int16_t ring_audit_chunk_pos;
extern uint8_t pad_c10d[2];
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
extern uint8_t uart1_buf_base_ptr[0x12c];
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
extern uint8_t pad_bf95[1];
extern uint8_t ram_byte_c092;
extern uint16_t asci1_hook_countdown;
extern uint16_t ram_word_c08e;
extern uint16_t ram_word_c08c;
extern uint8_t pad_bf8c[2];
extern uint16_t ram_word_c088;
extern uint16_t ram_word_c086;
extern uint8_t pad_bf84[4];
extern uint16_t ram_word_c080;
extern uint16_t ram_word_c07e;
extern uint8_t uart1_ring_buf_c06a[20];
extern uint8_t uart1_ring_buf_c056[20];
extern void (*asci1_tx_vec_c054)(void);
extern void (*asci1_rx_vec_c052)(void);
extern uint8_t vfd_bringup_stage;
extern uint8_t pad_bf52[1];
extern uint8_t ncc_rec_tab_a_cursor;
extern uint8_t pad_bf50[1];
extern uint8_t craft_error_count_clear;
extern uint8_t itc_shadow;
extern uint8_t pad_bf4d[1];
extern union nvram_time_window_ref_u nvram_time_window_ref;
extern uint8_t nmi_latch;
extern uint8_t wdog_miss_count;
extern uint8_t wdog_kick_flag;
extern uint8_t sched_flags_c043;
extern uint32_t os_tick32;
extern uint16_t os_tick;
extern uint8_t isr_flag_c03c;
extern uint8_t tick100_count;
extern uint8_t prt0_prescale;
extern uint8_t int2_active;
extern uint8_t ctx_nest_level;
extern uint16_t sys_event_word;
extern uint8_t evt_bcast_pending;
extern union ring_flags_u ring_flags;
extern uint8_t crit_nest;
extern uint8_t terminal_cond;
extern uint16_t sram_integrity_magic;
extern uint8_t call_dial_stage_flags;
extern uint16_t ui_dial_flags;
extern uint16_t call_aux_stage;
extern uint8_t call_acct_poll_count;
extern uint8_t ram_u8_bf2a;
extern uint8_t ram_u8_bf29;
extern uint8_t call_aux_stage_flags;
extern uint16_t call_aux_stage_ticks;
extern uint8_t aux_dev_dial_class;
extern uint8_t aux_dev_dial_expect_len;
extern uint16_t aux_dev_dial_ticks;
extern uint16_t aux_dev_save_dial_ticks;
extern uint16_t aux_dev_state_flags;
extern uint8_t call_end_keep_acct_flag;
extern uint8_t cardslot_block_flag;
extern uint8_t cmd_busy_flags;
extern uint8_t cmd_cursor_state_flags;
extern uint8_t lrec_valid_flag;
extern apdu_fn apdu_step;
extern uint8_t apdu_sess_state;
extern uint8_t apdu_last_kind;
extern uint8_t apdu_sess_ctx[0xd];
extern union card_sec_ref_u card_sec_ref;
extern union card_sec_bm_u card_sec_bm;
extern uint8_t card_sec_idx;
extern uint8_t apdu_retry;
extern uint16_t card_type_match_word;
extern nv_hdr_t nv_hdr;
extern uint16_t stats_weighted_total;
extern uint16_t stats_weighted_tbl[3];
extern uint16_t nv_rec_cnt_peak;
extern uint16_t nv_rec_cnt_total;
extern uint16_t nv_rec_cnt_by_class[3];
extern uint16_t stats_counter_tbl_b[3];
extern uint16_t stats_counter_tbl_a[3];
extern uint8_t call_display_toggle_flag;
extern uint8_t call_charge_update_pending_flag;
extern uint8_t track2_pack_lo_nibble;
extern uint8_t track2_pack_hi_nibble[1];
extern uint8_t cur_task_id;
extern evgrp23_t event_grp23;
extern evgrp0_t event_grp0;
extern uint8_t pad_beb9[2];
extern union timer_now_u timer_now;
extern union dl_schedule_timer_arg_u dl_schedule_timer_arg;
extern union rtc_date_time_bytes_u rtc_date_time_bytes;
extern uint8_t rtc_epoch_convert_status;
extern Tcb task_table[0x2e];
extern uint8_t timer_table_base[225];
extern uint8_t pad_b971[8];
extern uint16_t ctx_stack_ptr;
extern Tcb *cur_tcb;
extern uint8_t event_error_count;
extern uint8_t craft_install_check_code;
extern uint16_t terminal_cond_msg_id;
extern uint8_t port41_out_shadow;
extern uint8_t eeprom_ctrl_shadow;
extern uint8_t ctrl43_out_shadow;
extern uint8_t port63_out_shadow;
extern uint8_t port_c0_shadow;
extern uint8_t card_bus_c1_shadow;
extern uint8_t card_power_status_flags;
extern uint8_t card_c3_shadow;
extern uint8_t pad_b95f[2];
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
extern uint8_t pad_b946[6];
extern uint8_t ncc_msg_record_flag_buf[5];
extern uint16_t ncc_queue_slot_match_word2;
extern uint8_t pad_b93e[1];
extern uint8_t ncc_queue_slot_match_byte;
extern uint8_t pad_b93c[1];
extern uint16_t ncc_queue_slot_match_word;
extern uint8_t pad_b939[1];
extern uint8_t ncc_record_b9c8_base;
extern uint8_t hook_count_flags_b9c7;
extern uint16_t config_checksum_stored_2;
extern uint16_t config_checksum_stored_1;
extern uint8_t cfg_call_retry_limit;
extern uint8_t line_call_status_flags_2;
extern uint8_t line_call_status_flags_b9c0;
extern uint8_t slot_cfg_b9b1[5][3];
extern uint8_t pad_b91f[2];
extern uint16_t cfg_line_dial_evt_flags_c;
extern uint8_t pad_b91b[2];
extern uint16_t cfg_dtmf_evt_flags;
extern uint16_t cfg_line_dial_evt_flags_b;
extern uint16_t cfg_line_dial_evt_flags_a;
extern uint16_t cfg_task_evt_flags_2;
extern uint16_t cfg_task_evt_flags_1;
extern uint8_t ncc_speed_flag;
extern uint8_t pad_b685[651];
extern uint8_t call_0d_number_bcd[4];
extern uint8_t call_0d_tmr2_secs;
extern uint8_t call_0d_param_cfg;
extern uint8_t call_0d_text_suffix;
extern uint8_t call_0d_tmr1_ticks;
extern uint8_t call_0d_enable_cfg;
extern uint8_t pad_b600[124];
extern uint16_t pchan_b_rx_threshold;
extern uint16_t pchan_b_tx_threshold_b;
extern uint16_t pchan_b_tx_threshold_a;
extern uint16_t pchan_b_rx_evt_flags_4;
extern uint16_t pchan_b_rx_limit;
extern uint16_t pchan_b_rx_evt_flags_2;
extern uint16_t pchan_b_tx_evt_flags;
extern uint16_t b_data_timeout;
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
extern uint8_t cardslot_tmr_rtc_field[2];
extern uint8_t pad_b58b[30];
extern uint16_t stat_counter_tab[0xe];
extern uint8_t pad_b52b[68];
extern uint32_t trn_amount_a;
extern uint8_t pad_b521[6];
extern uint8_t desc_sweep_enable;
extern struct dl_settings_blk dl_settings_block;
extern uint16_t dl_settings_crc;
extern uint8_t pad_b4b9[1];
extern struct rent *audit_rec_cursor;
extern uint32_t provision_table_value_b543;
extern uint8_t timer_event_flags;
extern uint8_t call_record_snapshot_buf[0x17];
extern uint8_t pad_b48e[13];
extern uint16_t call_charge_seq_counter;
extern uint8_t cdr_card_slot_aux_byte;
extern uint8_t cdr_call_mode_code;
extern union cdr_pin_digits_rec_u cdr_pin_digits_rec;
extern uint8_t pad_b486[2];
extern union cdr_card_digits2_rec_u cdr_card_digits2_rec;
extern union cdr_card_bin_rec_u cdr_card_bin_rec;
extern uint8_t cdr_card_const_rec[2];
extern uint8_t cdr_card_digits_rec[0xa];
extern uint8_t cdr_call_record_byte;
extern union dial_digits_u dial_digits;
extern uint8_t cdr_accum_state_flags;
extern uint8_t ram_u8_b4f7;
extern uint8_t pad_b459[14];
extern uint8_t auth_stage[8];
extern uint8_t call_setup_sel_index;
extern uint8_t ncc_call_req_pending_flag;
extern uint8_t pad_b44c[3];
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
extern uint8_t pad_b410[2];
extern uint8_t call_rec_pub_flags;
extern uint8_t opt0_latched_flag;
extern uint8_t call_mode_param_b49d[1];
extern uint8_t call_rec_pub_route_index;
extern uint8_t call_rec_pub_date6[6];
extern uint8_t pad_b3fe[8];
extern union call_rec_dial_digits_u call_rec_dial_digits;
extern uint8_t call_rec_pub_flag_bit1;
extern uint8_t call_rec_pub_tmp_byte;
extern uint8_t call_rec_pub_const_3f;
extern uint8_t cfg_ram_block[0x60];
extern uint8_t ncc_session_tx_flag;
extern uint16_t cfg_ram_init_magic;
extern union ncc_record_b40a_base_u ncc_record_b40a_base;
extern uint8_t periph_crc16_result[2];
extern uint8_t pad_b377[1];
extern union cdr_call_record_buf_u cdr_call_record_buf;
extern struct cdr_open_record_buf_s cdr_open_record_buf;
extern union call_stats_record_buf_u call_stats_record_buf;
extern uint8_t startup_rec_b2db_buf[0x64];
extern uint8_t index_image_valid;
extern union rec_b2d8_hdr_u rec_b2d8_hdr;
extern union rec_b2d6_hdr_u rec_b2d6_hdr;
extern union call_stats_record_ptr_u call_stats_record_ptr;
extern union rec_b2d2_hdr_u rec_b2d2_hdr;
extern uint8_t pad_b230[18];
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
extern uint8_t pad_ac32[121];
extern union line_records_view line_records;
extern uint8_t pad_aa69[4];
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
extern uint8_t pad_aa42[1];
extern uint16_t periph_txq_frame_checksum_word;
extern uint16_t call_prompt_timer_value;
extern uint8_t prompt_option_flags_aacd;
extern union ledger_aaca_u ledger_aaca;
extern uint8_t ui_call_screen_flags;
extern uint8_t coin_escrow_cfg_bits;
extern uint8_t rate_msg_option_flags;
extern uint8_t route_auto_entry_t5;
extern uint8_t route_auto_entry_t4;
extern uint8_t auto_dial_hold_secs;
extern uint8_t ram_u8_aa33;
extern uint8_t dial_class_entry_type4;
extern uint8_t dial_class_entry_type3;
extern uint8_t route_auto_entry_t6;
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
extern uint8_t pad_aa23[1];
extern uint8_t menu_gate_cfg_block_cmd;
extern uint8_t menu_gate_crc_in_a;
extern uint8_t pad_aa20[1];
extern uint8_t menu_gate_crc_in_b;
extern uint8_t pad_a933[236];
extern uint8_t rate_msg_start_cond_a9c2;
extern uint8_t pad_a843[239];
extern uint8_t rate_msg_start_cond_a8d2;
extern uint8_t rate_msg_entries[4];
extern uint8_t pad_a83a[4];
extern uint16_t call_tone_step_delay_c8;
extern uint16_t aux_dev_threshold_b_cfg;
extern uint16_t call_aux_task10_arg;
extern uint16_t call_task9_default_timeout;
extern uint16_t call_task9_timeout_d;
extern uint8_t pad_a82e[2];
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
extern uint8_t pad_a814[2];
extern uint16_t ui_call_screen_task_flags_b;
extern uint8_t ui_tick_step_limit;
extern uint16_t ui_call_screen_task_flags_a;
extern uint16_t ui_task_flags_arg;
extern uint16_t service_msg_language_timeout;
extern uint16_t ui_input_timeout_ticks;
extern uint8_t pad_a807[2];
extern uint16_t aux_dev_threshold_a_cfg;
extern uint16_t call_setup_timeout;
extern uint16_t ui_menu_timeout_b_ticks;
extern uint16_t ui_task14_arg_a88f;
extern uint16_t ui_slot_task_arg_a88d;
extern uint16_t ui_menu_timeout_ticks;
extern uint16_t ui_secondary_slot_timeout;
extern uint16_t ui_msg_0f_timeout;
extern uint8_t pad_a7ee[9];
extern uint8_t maint_queue_opt_flags;
extern uint8_t pad_a7eb[2];
extern uint8_t dial_prefix_c_packed[4];
extern uint8_t dial_prefix_b_packed[4];
extern uint8_t dial_prefix_a_packed[4];
extern uint16_t hw_input2_timer_ticks;
extern uint8_t craft_menu_opt_flags;
extern uint8_t dla_handoff_limit_a86b;
extern uint8_t ncc_cfg_param;
extern uint8_t ncc_cfg_asci1_tx_param;
extern uint8_t dial_select_flags;
extern uint8_t pad_a7d3[5];
extern uint8_t access_code_stored[4];
extern union route_entry_pool_u route_entry_pool;
extern uint8_t tariff_load_flags;
extern uint8_t pad_a513[15];
extern uint8_t call_mode_flag_a5a2;
extern uint8_t call_type_gate_flag;
extern uint8_t call_commit_flag;
extern uint8_t call_mode_value_tbl[6];
extern uint16_t dial_length_limit_a598;
extern uint16_t dialstr_task_timeout;
extern uint8_t call_state_fill_byte;
extern uint8_t dial_send_key_code;
extern uint8_t call_dial_match_flags;
extern uint8_t pad_a4f5[14];
extern union rec33_table_view rec33_table;
extern uint8_t rate_triple_2[3];
extern uint8_t rate_triple_1[3];
extern union rate_triple_0_u rate_triple_0;
extern uint8_t pad_a0a7[4];
extern uint8_t msg_record_bytes_a0c6[5];
extern uint8_t ram_u8_a0c5[1];
extern uint8_t ram_u8_a0c3[2];
extern uint8_t pad_a086[25];
extern uint8_t call_input_mode_src;
extern uint8_t tariff_cmd_table_buf[0x198];
extern uint8_t tariff_time_window_tbl[0x25f];
extern uint8_t pad_9c84[10];
extern uint16_t call_rate_threshold;
extern uint8_t pad_9c80[2];
extern int32_t stats_blk_total_limit;
extern uint16_t stats_blk_count_limit;
extern uint16_t stats_counter_limit;
extern uint16_t provision_percent_a577;
extern uint8_t coin_unit_flags_tab[0x10];
extern uint16_t stats_count_increment_table[0x10];
extern int16_t charge_increment_table[0x10];
extern struct ring_big_buf_s ring_big_buf;
extern union table_ack_ring_view table_ack_ring;
extern uint8_t ring_rec_index_image[0x18];
extern union ncc_maint_queue_view ncc_maint_queue;
extern union ncc_alarm_queue_view ncc_alarm_queue;
extern uint8_t ring_rec_pending_class25[0x18];
extern uint8_t ring_rec_pending_class38[0x18];
extern union cdr_list_ring_view cdr_list_ring;
extern uint8_t pad_98e3[301];
extern uint8_t ram_u8_98e2;
extern uint8_t ncc_slot_table[82];
extern uint8_t cdr_pending_flag_991f;
extern uint8_t cdr_flags_98c8;
extern uint8_t call_snapshot_aux_buf[0x19];
extern uint8_t call_card_digits_backup[0x14];
extern uint8_t call_dial_digits_snapshot[0xb];
extern uint8_t cdr_record_snapshot[2];
extern uint8_t call_card_digits_snapshot[0xb];
extern uint8_t call_card_aux_snapshot;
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
extern uint8_t ram_u8_9804;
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
extern uint8_t pad_97d0[5];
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
extern uint8_t pad_9780[6];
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
extern uint8_t pad_96c4[1];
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
extern uint8_t swipe_sample_buf[0x200];
extern uint8_t pad_9487[40];
extern uint8_t swipe_char_buf[0x28];
extern uint8_t swipe_rx_status_code;
extern uint8_t swipe_rx_enable;
extern uint8_t pad_945c[1];
extern union rx_9597_state_u rx_9597_state;
extern uint8_t ram_u8_9459;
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
extern uint8_t card_swipe_field_buf[0x14];
extern uint8_t call_card_digits_out[0x18];
extern uint8_t card_slot_aux_byte;
extern uint8_t call_flags_9540;
extern uint8_t dial_pack_flag_953f;
extern uint8_t card_digit_field_11[0xc];
extern uint8_t call_alt_digit_src[5];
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
extern uint8_t pad_9384[2];
extern uint8_t route_triple_b[3];
extern uint8_t route_triple_a[3];
extern uint8_t call_dial_buf_saved_flag;
extern uint8_t dial_matched_entry_idx;
extern uint8_t ram_947b;
extern uint8_t pad_9377[4];
extern uint8_t dial_valid_flag_9476;
extern uint8_t call_mode_busy_flag;
extern uint8_t call_open_count_a;
extern uint8_t cnt_9473;
extern uint8_t call_phase_valid_flags;
extern uint8_t ui_call_screen_tab_index;
extern uint8_t ui_call_screen_state;
extern uint8_t cdr_field_946e[2];
extern uint8_t cdr_field_ptr_946c[2];
extern uint8_t pad_9369[3];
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
extern uint8_t pad_92dd[16];
extern struct call_msg_digit_buf_s call_msg_digit_buf;
extern uint8_t call_msg_entry_idx;
extern uint8_t call_msg_len_posted_latch;
extern uint8_t dial_class_resolved_flag;
extern uint8_t dial_class_entry_buf[0x34];
extern uint8_t ram_u8_9370;
extern uint8_t ram_u8_936f;
extern uint8_t ram_u8_926f;
extern uint8_t ram_u8_936d;
extern uint8_t ram_u8_936c;
extern uint8_t ram_u8_926c;
extern uint8_t ram_u8_926b;
extern uint8_t call_input_pending_cnt;
extern uint8_t periph_txq_empty_flag;
extern uint8_t ram_u8_9268;
extern uint8_t ram_u8_9366;
extern uint8_t pad_91c7[160];
extern uint8_t periph_txq_capacity;
extern uint8_t periph_txq_used_count;
extern uint8_t ram_u8_92c3;
extern uint8_t ram_u8_92c2;
extern uint8_t pad_91a3[32];
extern uint8_t periph_txq_count;
extern uint8_t call_input_ringbuf[3];
extern uint8_t periph_main_cmd_flags;
extern uint8_t pad_919d[1];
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
extern uint8_t pad_918b[3];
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
extern uint8_t pad_917c[1];
extern uint8_t ram_927a;
extern uint8_t pad_916d[14];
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
extern uint8_t aux_dev_capture_active_flag;
extern uint8_t aux_dev_capture_armed_flag;
extern uint16_t aux_dev_capture_tick_count;
extern uint8_t aux_dev_digit_count;
extern uint8_t pad_90ee[29];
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
extern uint8_t pad_9077[30];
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
extern uint8_t * tone_seq_digit_ptr;
extern uint8_t call_tone_state_b;
extern uint8_t tone_dial_mode;
extern uint8_t tone_seq_countdown;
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
extern uint8_t pad_8fed[11];
extern uint8_t ui_slot_b_flag_clear;
extern uint8_t pad_8fe9[3];
extern uint8_t ui_slot_b_field_clear;
extern uint8_t ui_slot_b_default_id;
extern uint8_t pad_8fe5[2];
extern union slot_b_p24_b_view slot_b_p24_b;
extern uint8_t pad_8fe1[3];
extern uint8_t ram_u8_90ae;
extern uint8_t pad_8fdd[3];
extern uint8_t ram_u8_90aa;
extern uint8_t pad_8fd9[3];
extern uint8_t ram_u8_90a6;
extern uint8_t pad_8fd5[3];
extern uint8_t ram_u8_90a2;
extern uint8_t ram_u8_90a1;
extern uint8_t pad_8fd1[2];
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
extern uint8_t pad_8f8e[1];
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
extern uint8_t periph_escrow_retry_count;
extern uint8_t pad_8eeb[10];
extern uint8_t coin_task_flag;
extern uint8_t coin_link_ack_flag;
extern uint16_t stats_counter_total;
extern uint16_t stats_counter_tab[0x10];
extern int16_t charge_delta;
extern uint8_t stats_blk_scratch[1];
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
extern uint8_t idle_notice_state;
extern uint8_t idle_notice_countdown;
extern uint8_t dialstr_start_flag;
extern union card_slot_table_view card_slot_table;
extern uint8_t card_slot_scan_state;
extern uint8_t card_slot_sel;
extern uint8_t card_slot2_init_flag;
extern uint8_t card_slot2_init_byte_23;
extern uint8_t pad_8e77[2];
extern union card_op_status_slot_view card_op_status_slot;
extern uint8_t card_slot2_init_byte_c;
extern uint8_t card_slot2_init_byte_b;
extern uint8_t pad_8bf5[2];
extern struct card_slot card_slot_a;
extern union card_cur_slot_view card_cur_slot;
extern uint16_t card_timeout_ticks;
extern uint8_t pad_8945[46];
extern union card_cb_ctx_view card_cb_ctx;
extern void (*card_ctx)(struct card_ctx *);
extern void (*card_err_cb)(struct card_ctx *, uint8_t, uint8_t);
extern uint16_t (*card_tx_cb)(struct card_ctx *);
extern void (*card_rx_cb)(struct card_ctx *, uint8_t);
extern uint8_t pad_893a[1];
extern uint8_t ram_u8_8939;
extern uint16_t card_proto_handler_vector;
extern uint8_t pad_88a4[147];
extern uint8_t card_slot_select_index;
extern uint16_t card_op_pending;
extern uint16_t card_op_cont;
extern uint8_t *card_op_reply_buf;
extern uint16_t card_bit_pos;
extern uint16_t card_bit_end;
extern uint8_t *card_wr_src_ptr;
extern union card_op_word_u card_write_bit_index;
extern uint8_t card_prog_ticks;
extern uint8_t desc_pool_nodes[196];
extern uint8_t pad_8768[104];
extern uint16_t sram_magic_marker_b;

#include "APDU.H"
#include "CALL.H"
#include "CALLBUFS.H"
#include "CARDSEC.H"
#include "CARDSLOT.H"
#include "CARDTYPS.H"
#include "CDRRECT.H"
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CRAFT.H"
#include "DESCBLK.H"
#include "DIALTYPE.H"
#include "NCCRECS.H"
#include "NCCRING.H"
#include "PMSG.H"
#include "RAMVIEWS.H"
#include "SLOTTAB.H"

/* the ordinary BSS: SLINK places it right after the C library's */

/* ===== 0x8000-0x8FFF  low RAM: boot/NCC L2, kernel vars, card/APDU session ===== */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint16_t sram_magic_marker_b;                /* 8766 */
uint8_t pad_8768[104];                       /* 8768: unused RAM 8768-87cf */

/* --- BUF: buffers, rings, chains --- */
uint8_t desc_pool_nodes[196];                /* 87d0 */

/* --- CRD: smartcard (ASCI0, T=0/T=1, ATR, card ops) --- */
uint8_t card_prog_ticks;                     /* 8894: program-pulse length in kernel ticks */
union card_op_word_u { uint16_t w; uint8_t *card_op_data_8965; } card_write_bit_index; /* 8895 */
uint8_t *card_wr_src_ptr;                    /* 8897 */
uint16_t card_bit_end;                       /* 8899 */
uint16_t card_bit_pos;                       /* 889b: SLE4406 bit cursor (16-bit in this bank; sle4406.c says u32) | current bit position in the sync transfer; 0xffff = idle */
uint8_t *card_op_reply_buf;                  /* 889d: reply frame under construction (0 = none) | reply record of the async op */
uint16_t card_op_cont;                       /* 889f: continuation stored into card_op_pending when an op goes async */
uint16_t card_op_pending;                    /* 88a1: completion routine of the card op in progress (code address) | completion routine of the card op in progress; 0 = idle */
uint8_t card_slot_select_index;              /* 88a3 */
uint8_t pad_88a4[147];                       /* 88a4: unused RAM 88a4-8936 */
uint16_t card_proto_handler_vector;          /* 8937: card protocol handler vector (set by bank_5a card_proto_h1) */
uint8_t ram_u8_8939;                         /* 8939: S1 floor: card slot-2 buffer (2.11 8a09); no cell in the 2.11 tables either */
uint8_t pad_893a[1];                         /* 893a: unused RAM 893a-893a */
void (*card_rx_cb)(struct card_ctx *, uint8_t); /* 893b */
uint16_t (*card_tx_cb)(struct card_ctx *);   /* 893d: int-return => cleanup pop de (preserves HL) + ld a,l for out0 */
void (*card_err_cb)(struct card_ctx *, uint8_t, uint8_t); /* 893f: (ctx, stat&0x70, byte) */
void (*card_ctx)(struct card_ctx *);         /* 8941 */
union card_cb_ctx_view card_cb_ctx;          /* 8943: argument handed to the ASCI0 callbacks */
uint8_t pad_8945[46];                        /* 8945: unused RAM 8945-8972 */
uint16_t card_timeout_ticks;                 /* 8973 */
union card_cur_slot_view card_cur_slot;      /* 8975 */
struct card_slot card_slot_a;                /* 8977: the "current" (cached) slot object */
uint8_t pad_8bf5[2];                         /* 8bf5: unused RAM 8bf5-8bf6 */
uint8_t card_slot2_init_byte_b;              /* 8bf7 */
uint8_t card_slot2_init_byte_c;              /* 8bf8 */
union card_op_status_slot_view card_op_status_slot; /* 8bf9: the "status word" slot object (endpoint 2) */
uint8_t pad_8e77[2];                         /* 8e77: unused RAM 8e77-8e78 */
uint8_t card_slot2_init_byte_23;             /* 8e79 */
uint8_t card_slot2_init_flag;                /* 8e7a */
uint8_t card_slot_sel;                       /* 8e7b */
uint8_t card_slot_scan_state;                /* 8e7c */
union card_slot_table_view card_slot_table;  /* 8e7d: 5 x 5-byte slot entries (slots.c); only its first byte is named: the uses take its address */

/* --- DIA: dialling (digits, strings, parse) --- */
uint8_t dialstr_start_flag;                  /* 8e96 */
uint8_t idle_notice_countdown;               /* 8e97: new in 2.12: tick countdown of the idle notice screen sequence (byte after card_slot_table) */
uint8_t idle_notice_state;                   /* 8e98: new in 2.12: state of the idle notice screen sequence */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_charge_timer_state;             /* 8e99 */
uint16_t call_charge_tick;                   /* 8e9a */

/* --- UI: user interface (screens, state, tasks) --- */
uint32_t ui_tariff_period_charge_tmp;        /* 8e9c */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint16_t ui_prompt_mode_flags;               /* 8ea0: bit1/bit2 coin-mode flags, bit4/bit5 (0x3000), 0x20, 0x80 */
union ui_prompt_elapsed_u { uint32_t l; int32_t sl; struct { uint16_t lo, hi; } w; } ui_prompt_elapsed; /* 8ea2: Batch2 roled, naming-fidelity */
uint16_t call_acct_countdown_secs;           /* 8ea6: Batch2 roled, naming-fidelity */
int16_t call_msg_remaining_i16;              /* 8ea8 */
uint16_t call_msg_pending_w;                 /* 8eaa */
uint32_t call_charge_pending;                /* 8eac */
union call_charge_step_acc_u { uint32_t l; int32_t sl; struct { uint8_t b0, b1, b2, b3; } b; } call_charge_step_acc; /* 8eb0 */
uint32_t call_charge_work;                   /* 8eb4: Batch1 roled singleton (naming-fidelity) */
uint32_t call_credit_remaining;              /* 8eb8: Batch1 roled singleton (naming-fidelity) */
uint32_t call_charge_accum_a;                /* 8ebc */
uint32_t call_charge_accum_b;                /* 8ec0 */

/* --- STA: statistics --- */
uint8_t stats_blk_scratch[1];                /* 8ec4 */
int16_t charge_delta;                        /* 8ec5: Batch1 roled singleton (naming-fidelity) */
uint16_t stats_counter_tab[0x10];            /* 8ec7 */
uint16_t stats_counter_total;                /* 8ee7 */
uint8_t coin_link_ack_flag;                  /* 8ee9 */
uint8_t coin_task_flag;                      /* 8eea: 0x02 = coin task needs servicing */
uint8_t pad_8eeb[10];                        /* 8eeb: unused RAM 8eeb-8ef4 */

/* --- PER: peripheral link, queue and tasks --- */
uint8_t periph_escrow_retry_count;           /* 8ef5 */
uint8_t periph_mode_flag;                    /* 8ef6: 0 = 'z' last sent, 1 = 'a' last sent */
uint8_t periph_status_bits;                  /* 8ef7: |=0x02 'D', |=0x40 'I', |=0x80 'J' (validator fault latches) | |=0x02 on 'D', |=0x40 on 'I', |=0x80 on 'J' */
uint8_t periph_fault_debounced_bits;         /* 8ef8: debounced fault bits (see coin_fault_debounce) */
uint8_t periph_fault_changed_bits;           /* 8ef9: bits that just changed state in the last status build */
uint8_t periph_fault_debounce_cnt[8];        /* 8efa: per-bit debounce counters */
struct coin_uart_soft_state_s coin_uart_soft_state; /* 8f02: coin-uart soft state block (indexed by addr-0x8fd0) | views: coin_uart_soft_state_raw (uint8_t) */
uint8_t ram_u8_9000[39];                     /* 8f32 */
uint8_t periph_escrow_step_count;            /* 8f59 */
uint8_t periph_link_phase;                   /* 8f5a: link phase (3 / 5 / 10 meaningful) */
uint8_t periph_cmd_substep;                  /* 8f5b */
uint8_t startup_state_flags;                 /* 8f5c */
union l_902b_u { uint32_t l; int32_t sl; struct { uint8_t b0, b1, b2, b3; } b; } timer_now_adjust; /* 8f5d */
union pm_902f_u { uint16_t w; struct { uint8_t lo, hi; } b; } pm_902f; /* 8f61 */

/* --- CRF: craft/installer menu and operations --- */
uint8_t menu_flags;                          /* 8f63: bit0 = menu engine armed (gates key dispatch) */
uint8_t menu_group_mode;                     /* 8f64: copy of group.mode (1 = list) */
uint8_t menu_list_cursor;                    /* 8f65 */
uint8_t menu_list_prev_cursor;               /* 8f66 */
uint16_t craft_op_state_code;                /* 8f67: current node (group id on entry, then item id) */
uint16_t craft_ncc_number_msg_code;          /* 8f69: current item id */
uint16_t menu_list_item_id;                  /* 8f6b */
uint8_t menu_list_count;                     /* 8f6d */
uint8_t menu_item_active;                    /* 8f6e: 1 while an item's handler is running */
uint8_t menu_list_flags;                     /* 8f6f */
union menu_aux_raw_view menu_aux_raw;        /* 8f70 */
uint8_t craft_install_pending[8];            /* 8f72: default per-item scratch */
union menu_list_items_base_view menu_list_items_base; /* 8f7a: views: menu_list_items_base_menu_item (menu_item *) */
union menu_cur_raw_view menu_cur_raw;        /* 8f7c */
struct l0c_grp *menu_cur_group_l0c_grp;      /* 8f7e: current menu group */
uint8_t craft_cardreader_check_flag;         /* 8f80 */
uint16_t craft_task11_flag_arg;              /* 8f81 */
uint16_t craft_op_out_of_service_msg;        /* 8f83 */
uint8_t access_digit_buf[4];                 /* 8f85: digits typed so far (packed BCD) */
uint8_t menu_pin_nibbles[3];                 /* 8f89 */
uint16_t menu_list_key_entry;                /* 8f8c */
uint8_t pad_8f8e[1];                         /* 8f8e: unused RAM 8f8e-8f8e */
uint16_t craft_display_copy;                 /* 8f8f: last message id shown with timeout */
uint16_t craft_display_src;                  /* 8f91: current display state / message id */
uint8_t craft_install_done_flag;             /* 8f93 */
uint8_t craft_display_index;                 /* 8f94: digits typed so far */
uint8_t craft_test_phase;                    /* 8f95 */
uint8_t craft_test_mode;                     /* 8f96 */
uint8_t call_dial_number_buf[0xa];           /* 8f97 */
uint8_t install_wizard_digit_flag;           /* 8fa1 */

/* --- CFG: configuration and EEPROM config block --- */
uint8_t config_sel_mask_hi;                  /* 8fa2 */
uint8_t config_sel_mask_lo;                  /* 8fa3 */
uint8_t config_sel_index;                    /* 8fa4 */

/* --- CRF: craft/installer menu and operations --- */
union craft_op_answer_flags_u { uint16_t w; struct { uint8_t lo, craft_op_status_flags; } b; } craft_op_answer_flags; /* 8fa5: bit3 = hook state, bit0, bit6, bit7 used by nodes | 16-bit; bit0/3/6/9 used here */
union craft_install_param_u { uint16_t w; struct { uint8_t lo, hi; } b; } craft_install_param; /* 8fa7: a working RAM copy staged before a block write */
uint8_t craft_vfd_brightness_level;          /* 8fa9 */
uint8_t craft_op_step;                       /* 8faa: per-handler sub-state | craft state */
uint8_t cmd_table_mode;                      /* 8fab */
uint8_t config_sel_tbl_index;                /* 8fac */

/* --- UI: user interface (screens, state, tasks) --- */
int16_t ui_tariff_period_len_a;              /* 8fad */
int16_t ui_tariff_period_len_b;              /* 8faf */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint16_t call_timing_msg_w;                  /* 8fb1 */
uint32_t ui_template_value_u32;              /* 8fb3 */
union call_credit_snapshot_u { uint32_t l; struct { uint8_t b0, b1, b2, b3; } b; } call_credit_snapshot; /* 8fb7 */
union ui_prompt_elapsed_snapshot_u { uint32_t l; int32_t sl; struct { uint8_t b0, b1, b2, b3; } b; } ui_prompt_elapsed_snapshot; /* 8fbb */
uint8_t ui_task_phase_counter;               /* 8fbf */

/* --- UI: user interface (screens, state, tasks) --- */
uint8_t ui_task_aux_state;                   /* 8fc0 */

/* --- RAT: rates and tariff --- */
uint8_t rate_msg_busy_flag;                  /* 8fc1 */

/* --- VFD: VFD driver --- */
uint8_t vfd_last_cmd;                        /* 8fc2: last char/ctrl sent to the VFD (0xff = none) | last control code sent (de-dup) */
uint8_t msgq_cursor_col;                     /* 8fc3: display cursor column saved at init */
uint8_t vfd_col_saved;                       /* 8fc4 */
uint8_t vfd_column;                          /* 8fc5: current cursor column */

/* --- RAT: rates and tariff --- */
uint8_t rate_msg_cur_char;                   /* 8fc6 */
uint8_t *rate_msg_line_start_ptr;            /* 8fc7 */
uint8_t *rate_msg_read_ptr;                  /* 8fc9 */
uint8_t rate_msg_display_state;              /* 8fcb */

/* --- UI: user interface (screens, state, tasks) --- */
uint8_t rate_msg_active_flag;                /* 8fcc */

/* --- RAT: rates and tariff --- */
uint8_t rate_msg_char_count;                 /* 8fcd */
uint8_t rate_msg_entry_index;                /* 8fce */

/* --- UI: user interface (screens, state, tasks) --- */
uint8_t ui_slot_status_flags;                /* 8fcf: bit0: slot A live, bit1: slot B live */
union ui_slot_ctl_state_a_view ui_slot_ctl_state_a; /* 8fd0: slot control state A (first byte of a 0x14-byte slot record; the rest are separate cells) */
uint8_t pad_8fd1[2];                         /* 8fd1: unused RAM 8fd1-8fd2 */
uint8_t ram_u8_90a1;                         /* 8fd3 */
uint8_t ram_u8_90a2;                         /* 8fd4 */
uint8_t pad_8fd5[3];                         /* 8fd5: unused RAM 8fd5-8fd7 */
uint8_t ram_u8_90a6;                         /* 8fd8 */
uint8_t pad_8fd9[3];                         /* 8fd9: unused RAM 8fd9-8fdb */
uint8_t ram_u8_90aa;                         /* 8fdc */
uint8_t pad_8fdd[3];                         /* 8fdd: unused RAM 8fdd-8fdf */
uint8_t ram_u8_90ae;                         /* 8fe0 */
uint8_t pad_8fe1[3];                         /* 8fe1: unused RAM 8fe1-8fe3 */
union slot_b_p24_b_view slot_b_p24_b;        /* 8fe4: slot control state B (first byte of a 0x14-byte slot record) */
uint8_t pad_8fe5[2];                         /* 8fe5: unused RAM 8fe5-8fe6 */
uint8_t ui_slot_b_default_id;                /* 8fe7: Batch2 roled, naming-fidelity */
uint8_t ui_slot_b_field_clear;               /* 8fe8: Batch2 roled, naming-fidelity */
uint8_t pad_8fe9[3];                         /* 8fe9: unused RAM 8fe9-8feb */
uint8_t ui_slot_b_flag_clear;                /* 8fec: Batch2 roled, naming-fidelity */
uint8_t pad_8fed[11];                        /* 8fed: unused RAM 8fed-8ff7 */
uint8_t msgq_buf[0x1e];                      /* 8ff8 */

/* ===== 0x9000-0x9FFF  UI/menu, call/dialplan, card-swipe state, NCC queues ===== */
uint8_t *dial_digits_merge_out_ptr;          /* 9016: current write pointer into the buffer */
uint8_t dial_digits_merge_flags;             /* 9018: state bits (bit7 = reset pending) */
uint8_t dial_digits_merge_tab_index;         /* 9019: cleared at init; role unknown */
struct mnode *ram_90e8;                      /* 901a */

/* --- UI: user interface (screens, state, tasks) --- */
uint8_t ui_cursor_offset;                    /* 901c: DAT_ram_9438 / DAT_ram_90ea */
uint8_t ui_screen_prev;                      /* 901d */
uint16_t ui_task_flag_arg;                   /* 901e */
uint8_t ui_call_fail_state;                  /* 9020: call-fail UI sub-state 0..4 */
uint8_t cardslot_waitcard_timer;             /* 9021 */
uint8_t ui_input_mode;                       /* 9022 */
uint8_t ui_screen_id;                        /* 9023: bit3 gates the clear+short timer path | current UI screen id (9, 0xc seen) */
uint8_t ui_key_result_code;                  /* 9024 */
uint8_t ui_input_sub_a;                      /* 9025 */
uint8_t ui_input_count;                      /* 9026 */
uint16_t call_event_hold_flag;               /* 9027 */
int16_t call_event_phase;                    /* 9029 */

/* --- AUX: auxiliary device --- */
uint8_t *call_key_buf_wr_ptr;                /* 902b */
uint8_t call_key_buf[0x1f];                  /* 902d */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint16_t call_tone_gap_tick;                 /* 904c */
uint8_t call_tone_gap_count_c;               /* 904e */
uint8_t call_tone_gap_count_b;               /* 904f */
uint8_t call_tone_gap_count_a;               /* 9050 */
uint8_t call_tone_pending_flag;              /* 9051: cleared at the end */
uint8_t call_tone_step;                      /* 9052: progress marker 2..6 */
uint8_t call_tone_state;                     /* 9053: 1 or 2 selects the event-handler branch */
uint8_t tone_seq_countdown;                  /* 9054: new in 2.12 (address): tone-sequence step countdown */
uint8_t tone_dial_mode;                      /* 9055: new in 2.12: tone-dial mode flags (bit 0 = post-dial digit capture) */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint8_t call_tone_state_b;                   /* 9056 */
uint8_t * tone_seq_digit_ptr;                /* 9057: new in 2.12 (address): pointer to the current digit of the tone string */

/* --- LIN: line control and line events --- */
uint16_t line_timeout_tick_ref;              /* 9059: tick reference for the 200-tick check */
uint8_t line_relay_seq_state_9128;           /* 905b */
uint8_t line_relay_seq_state_9129;           /* 905c */
uint8_t line_relay_seq_state_912a;           /* 905d */

/* --- DTM: DTMF --- */
uint8_t sess_reply_task;                     /* 905e: task id that receives the done/abort group-signal */
uint8_t line_slot_arm_tick;                  /* 905f */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint16_t msg_table_base_ptr;                 /* 9060 */
int32_t msg_table_default_entry;             /* 9062 */

/* --- UI: user interface (screens, state, tasks) --- */
uint8_t ui_state2_step_counter;              /* 9066: step counter in state 2 */
uint16_t ui_msg_word_current;                /* 9067 */
uint16_t ui_msg_table_select;                /* 9069 */
uint16_t ui_msg_word_pending;                /* 906b */
uint8_t ui_msg_id;                           /* 906d */
uint8_t periph_ui_task14_busy;               /* 906e */
uint8_t ui_msg_flags;                        /* 906f */
uint8_t ui_msg_state;                        /* 9070 */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
int32_t *msg_table_expand_ptr;               /* 9071 */
union msg_table_out_ptr_u { uint16_t w; uint8_t *p; } msg_table_out_ptr; /* 9073: Batch2 roled, naming-fidelity */
uint8_t speech_port40_latch_lo;              /* 9075: Batch2 roled, naming-fidelity */
uint8_t speech_port40_latch_b;               /* 9076: Batch2 roled, naming-fidelity */
uint8_t pad_9077[30];                        /* 9077: unused RAM 9077-9094 */

/* --- AUX: auxiliary device --- */
uint8_t aux_dev_vote_bit2_clear;             /* 9095 */
uint8_t aux_dev_vote_samples;                /* 9096 */
uint8_t dtmf_poll_a_pending;                 /* 9097 */
uint16_t aux_dev_capture_threshold_a;        /* 9098 */
uint16_t aux_dev_capture_threshold_b;        /* 909a */
uint16_t aux_dev_number_len_a;               /* 909c */
uint16_t aux_dev_number_len_b;               /* 909e: Batch2 roled, naming-fidelity */
uint16_t aux_dev_number_len_c;               /* 90a0 */
uint8_t aux_dev_capture_phase;               /* 90a2: Batch2 roled, naming-fidelity */
uint8_t *aux_dev_dtmf_wr_ptr_a;              /* 90a3 */
uint8_t aux_dev_dtmf_buf_a[0x16];            /* 90a5 */
uint8_t *aux_dev_dtmf_wr_ptr_b;              /* 90bb */
uint8_t aux_dev_dtmf_buf_b[0x16];            /* 90bd */
union aux_dev_91a0_u { uint16_t w; uint8_t *p; } aux_dev_91a0; /* 90d3: Batch2 roled, naming-fidelity */
uint8_t aux_dev_dtmf_buf_c[0x16];            /* 90d5 */
uint8_t *aux_dev_dtmf_wr_ptr_c;              /* 90eb */
uint8_t aux_dev_dtmf_buf_d[1];               /* 90ed */
uint8_t pad_90ee[29];                        /* 90ee: unused RAM 90ee-910a */
uint8_t aux_dev_digit_count;                 /* 910b: Batch2 roled, naming-fidelity */
uint16_t aux_dev_capture_tick_count;         /* 910c: Batch2 roled, naming-fidelity */
uint8_t aux_dev_capture_armed_flag;          /* 910e: Batch2 roled, naming-fidelity */
uint8_t aux_dev_capture_active_flag;         /* 910f: Batch2 roled, naming-fidelity */
uint8_t line_poll_p41_2c_latch;              /* 9110 */
uint8_t call_dial_restart_flag;              /* 9111 */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint8_t line_poll_bit7_tick_cnt;             /* 9112 */
uint8_t dtmf_event_line_poll_cnt;            /* 9113 */
uint8_t dtmf_event_flags;                    /* 9114 */
uint8_t dtmf_event_code;                     /* 9115 */
uint8_t dtmf_event_line_state;               /* 9116 */
uint8_t dtmf_sess_active_flag;               /* 9117 */

/* --- DTM: DTMF --- */
uint8_t sess_result;                         /* 9118: 1 = completed, 2 = aborted/error */
uint8_t sess_state;                          /* 9119: poll state 0..5 (see dtmf_sess_poll) */
uint8_t dla_handoff_status;                  /* 911a: 3 = line seized by this session */
uint8_t line_event_flag;                     /* 911b */
uint8_t line_event_suppress_flag;            /* 911c */

/* --- LIN: line control and line events --- */
uint16_t line_event_tick_a;                  /* 911d */
uint16_t line_event_tick_b;                  /* 911f */
uint16_t line_call_step_tick;                /* 9121: tick stamp of last tone activity */
uint8_t line_call_retry_count;               /* 9123: retry counter */
uint8_t dial_session_string_buf[0x15];       /* 9124: 21-byte working string for a session */
uint8_t line_call_state;                     /* 9139: nonzero while a call/hook cycle is active (RE) */

/* --- MDM: modem chip --- */
uint8_t modem_signal_sample;                 /* 913a: modem_signal_debounce_tick: result of the signal read modem_reg_read(2), ANDed with each slot entry mask byte */
uint8_t slot_armed_mask;                     /* 913b: bit i = slot i armed */
uint8_t slot_any_armed_flag;                 /* 913c: 1 while any slot armed */
struct slot_ent slot_tab[6];                 /* 913d: 6 x 8-byte timer/tone slot entries (struct slot_ent, call/slottab.h); entries 4/5 cfg6/cfg7 = the dial-string state-machine tx/seq bytes */
uint8_t pad_916d[14];                        /* 916d: unused RAM 916d-917a */
uint8_t ram_927a;                            /* 917b */
uint8_t pad_917c[1];                         /* 917c: unused RAM 917c-917c */
uint8_t line_retry_count;                    /* 917d: retry counter for refused/hung-up results (0..2) [inferred] */
uint8_t craft_op_msg_index;                  /* 917e: call outcome 1..6 (dialplan_env.h) | call outcome 1..6 */
union ncc_call_req_cur_u { uint16_t w; struct { uint8_t lo, hi; } b; } ncc_call_req_cur; /* 917f: call-reason bit currently being served (0 = none) */
uint16_t ncc_call_req_pend;                  /* 9181: pending call-reason bitmap (0x2000 = force-download call, ...) */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint16_t sram_integrity_magic_9282;          /* 9183 */
uint8_t dla_handoff_block_flag;              /* 9185 */

/* --- DLA: DLA hand-off --- */
uint8_t dla_handoff_retry_limit;             /* 9186 */
uint8_t dla_handoff_idle_flag;               /* 9187 */
uint8_t dla_handoff_pending_flag;            /* 9188 */
uint8_t stream_guard;                        /* 9189 */
uint8_t ncc_call_reason_code;                /* 918a: NCC call reason code derived from 927e/9280 (0x24 = force download) */
uint8_t pad_918b[3];                         /* 918b: unused RAM 918b-918d */
uint8_t periph_rx_frame_cnt;                 /* 918e */

/* --- PER: peripheral link, queue and tasks --- */
uint8_t periph_cmd_read_byte;                /* 918f */
uint8_t periph_cmd_type;                     /* 9190 */
uint8_t periph_cmd_retry_count;              /* 9191 */
uint8_t periph_cmd_timeout_count;            /* 9192 */
uint8_t periph_cmd_flag_9292;                /* 9193 */
uint8_t periph_main_event_flags;             /* 9194 */
uint8_t periph_sm_retry_cnt;                 /* 9195 */
uint8_t periph_sm_state;                     /* 9196 */
uint8_t periph_main_phase;                   /* 9197 */
union pm_9297_u { uint16_t w; struct { uint8_t lo, hi; } b; } pm_9297; /* 9198 */
uint16_t periph_main_value_u16;              /* 919a */
uint8_t call_state_mode_flags;               /* 919c */
uint8_t pad_919d[1];                         /* 919d: unused RAM 919d-919d */
uint8_t periph_main_cmd_flags;               /* 919e */
uint8_t call_input_ringbuf[3];               /* 919f */
uint8_t periph_txq_count;                    /* 91a2 */
uint8_t pad_91a3[32];                        /* 91a3: unused RAM 91a3-91c2 */
uint8_t ram_u8_92c2;                         /* 91c3 */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint8_t ram_u8_92c3;                         /* 91c4 */
uint8_t periph_txq_used_count;               /* 91c5 */
uint8_t periph_txq_capacity;                 /* 91c6 */
uint8_t pad_91c7[160];                       /* 91c7: unused RAM 91c7-9266 */
uint8_t ram_u8_9366;                         /* 9267 */

/* --- SIO: serial I/O (ASCI, CSIO) --- */
uint8_t ram_u8_9268;                         /* 9268: S1 floor: CSIO peer-link state byte (2.11 9367) */
uint8_t periph_txq_empty_flag;               /* 9269 */
uint8_t call_input_pending_cnt;              /* 926a */
uint8_t ram_u8_926b;                         /* 926b: S1 floor: CSIO transfer byte (2.11 936a) */
uint8_t ram_u8_926c;                         /* 926c: S1 floor: CSIO transfer byte (2.11 936b) */
uint8_t ram_u8_936c;                         /* 926d */
uint8_t ram_u8_936d;                         /* 926e */
uint8_t ram_u8_926f;                         /* 926f: S1 floor: CSIO transfer byte (2.11 936e) */
uint8_t ram_u8_936f;                         /* 9270 */
uint8_t ram_u8_9370;                         /* 9271 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t dial_class_entry_buf[0x34];          /* 9272: the dial string, NUL-terminated key codes (1..9,10=0) | outpulse dial string (call/routing.c) */
uint8_t dial_class_resolved_flag;            /* 92a6 */
uint8_t call_msg_len_posted_latch;           /* 92a7: latch (set when the message length has been posted) */
uint8_t call_msg_entry_idx;                  /* 92a8: current line / entry index (0..7 used, step on key 4) */
struct call_msg_digit_buf_s call_msg_digit_buf; /* 92a9: collected digit string (NUL-terminated) */
uint8_t pad_92dd[16];                        /* 92dd: unused RAM 92dd-92ec */
uint8_t dial_class_entry_copy[0x34];         /* 92ed */
uint8_t call_dial_record_type_flag;          /* 9321 */
uint8_t dialstr_parse_done_flag;             /* 9322: 1 = a complete match was found, stop scanning */
uint8_t call_dial_rec_byte;                  /* 9323 */
uint8_t dial_class_enable_flag;              /* 9324 */
uint8_t call_route_index_sel;                /* 9325 */
union carrier_code_nibbles_u { uint16_t w; struct { uint8_t lo, call_dial_marker_byte; } b; } carrier_code_nibbles; /* 9326 */
uint8_t dial_class_variant;                  /* 9328: rate-mode override (0 = by call type) */
uint8_t card_slot_idx;                       /* 9329 */
uint8_t card_type_idx;                       /* 932a: card-type / issuer table index */
uint8_t call_mode_arg_942b;                  /* 932b: index of the matched class record */
uint8_t dial_class_flags_942c;               /* 932c: class flags (class record +0x1c) */
uint8_t call_mode_sel_src;                   /* 932d */
uint8_t call_mode_sel_code;                  /* 932e: route code (0xff = none yet) */

/* --- SWP: card swipe --- */
uint16_t ram_u16_942f;                       /* 932f */
uint8_t call_state_m_9431_clear;             /* 9331 */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint8_t ram_9432;                            /* 9332 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t pin_buf[4];                          /* 9333: collected PIN keys */
uint8_t call_hold_pending_flag;              /* 9337: nonzero = hold/transfer pending [inferred] */
uint8_t call_pin_digits_remaining;           /* 9338: DAT_ram_9438 / DAT_ram_90ea */
uint8_t call_state_next_code;                /* 9339 */
uint8_t call_digits_fed_count;               /* 933a: number of digits fed so far */
struct match_result call_class_a;            /* 933b: dial-plan match record: .status 0 none / 1 full / 2 partial, .flags, .type, .b3, .w4, .mode, .idx (call/dialtype.h) */
struct call_route_hdr_s call_route_hdr;      /* 9343 */
uint8_t dial_match_flags;                    /* 934b: bit0 skip-optional, bit1 accept, bit2 pending-op, bit3 alt-accept, bit4 conflict */

/* --- DIA: dialling (digits, strings, parse) --- */
uint8_t dial_match_pos;                      /* 934c: position inside the current entry's class bytes */

/* --- CAL: call engine (state, phase, route, charge) --- */
union line_rec_cur_ptr_view line_rec_cur_ptr; /* 934d */

/* --- DIA: dialling (digits, strings, parse) --- */
uint8_t route_list_count;                    /* 934f: number of route-list items | match-stack depth, max 8 */
union route_list_u { uint8_t raw[0x10]; uint8_t a0[8][2]; } route_list; /* 9350: 8 frames of [entry_index, flags] | [entry_index, list_flags] pairs */
uint8_t dial_match_entry_idx;                /* 9360: current entry index */
uint8_t dial_parse_result;                   /* 9361: last dialstr_parse_prefix() verdict (1..4) */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_sub_state;                      /* 9362: (asm alias) | (alias) */
uint8_t call_flags_a;                        /* 9363: bit2 = [inferred] message display enabled | multi-alias canonical (naming-fidelity) */
uint8_t call_mode_flags_9464;                /* 9364: bit0 stage dial buf, bit4/bit5 call-mode bits */
uint8_t call_mode_9465;                      /* 9365: payment/call-type byte of the call being closed */
uint8_t call_flags_9466;                     /* 9366: bit2 = alt line table, bit6 = alt route/progress */
uint8_t call_msg_flags;                      /* 9367: bit6 = supervision seen */
uint8_t cdr_flags_9468;                      /* 9368 */
uint8_t pad_9369[3];                         /* 9369: unused RAM 9369-936b */

/* --- CDR: call detail records --- */
uint8_t cdr_field_ptr_946c[2];               /* 936c */
uint8_t cdr_field_946e[2];                   /* 936e */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t ui_call_screen_state;                /* 9370: supervision sub-state 0..3 */
uint8_t ui_call_screen_tab_index;            /* 9371 */
uint8_t call_phase_valid_flags;              /* 9372 */
uint8_t cnt_9473;                            /* 9373: per-call counter incremented at call open */
uint8_t call_open_count_a;                   /* 9374: per-call counter incremented at call open */
uint8_t call_mode_busy_flag;                 /* 9375: sub-state of the call-progress driver (0..5) | 1 = alt route committed */
uint8_t dial_valid_flag_9476;                /* 9376: alt-dial sub-state 0..9 */
uint8_t pad_9377[4];                         /* 9377: unused RAM 9377-937a */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint8_t ram_947b;                            /* 937b */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t dial_matched_entry_idx;              /* 937c: pool index of the matched entry */
uint8_t call_dial_buf_saved_flag;            /* 937d */
uint8_t route_triple_a[3];                   /* 937e: 3-byte copy target for sub-type 1 */
uint8_t route_triple_b[3];                   /* 9381: 3-byte copy target for sub-type 2 */
uint8_t pad_9384[2];                         /* 9384: unused RAM 9384-9385 */
uint8_t dial_digit_buf[0x34];                /* 9386: typed digits (key codes), NUL terminated */
uint8_t *dial_digit_cursor;                  /* 93ba: write cursor into the typed-digit buffer 94ba */
uint8_t coin_class_idx;                      /* 93bc */
uint8_t call_dial_digit_flag;                /* 93bd */
uint8_t call_coin_route_pending;             /* 93be: nonzero = a coin-class route is waiting to be dialed */
uint8_t call_digit_appended_flag;            /* 93bf */
uint16_t dial_digit_save_head_ptr;           /* 93c0 */
uint8_t dial_digit_save_buf[0x34];           /* 93c2: saved copy of the digit buffer | dialed-number string */
uint8_t call_state;                          /* 93f6: call-state byte; 0x0D compared in service_display_select | call-processing state (0 = idle) */
uint8_t call_line_rec_in_use;                /* 93f7: line-record table is in use */
uint8_t call_flags_952c;                     /* 93f8: Batch2 roled, naming-fidelity */
uint8_t call_period_timer_armed;             /* 93f9: Batch2 roled, naming-fidelity */
uint8_t call_alt_digit_src[5];               /* 93fa: alternate digit source (cleared as 5 bytes, tested as a 32-bit digit quad; 39 appends the aux-device DTMF digits to it with strncat) */
uint8_t card_digit_field_11[0xc];            /* 93ff: 11-digit field (type 9) */
uint8_t dial_pack_flag_953f;                 /* 940b */
uint8_t call_flags_9540;                     /* 940c: bit6 = pending supervision [inferred] | bit0 = coin-box flag */
uint8_t card_slot_aux_byte;                  /* 940d */
uint8_t call_card_digits_out[0x18];          /* 940e: unpacked digits for the call layer */
uint8_t card_swipe_field_buf[0x14];          /* 9426 */
uint8_t card_digits[0xa];                    /* 943a: card number (RE) */
uint8_t dial_pack_state_9582;                /* 9444: 1 = bad swipe, 2 = good swipe (mode2 flag) | 2 = coin/line "type 2" condition */
uint8_t line_sub;                            /* 9445: 9 = special line sub-type (coin refused path) | issuer/type class of the swiped card */

/* --- SWP: card swipe --- */
uint16_t swipe_track2_pack_word;             /* 9446 */
uint8_t dial_pack_flags_9586;                /* 9448: per-type flag byte (copied from table +7) | bit2/bit3 gate rating & route paths */
uint8_t call_input_wait_flag;                /* 9449 */
uint8_t swipe_active_flag;                   /* 944a */
uint8_t call_card_charge_substate;           /* 944b */
union swipe_dma_phys_addr_acc_u { uint32_t v; struct { uint8_t raw_0[1]; uint8_t swipe_dma_cbr_lo_shifted; uint8_t swipe_dma_cbr_hi_shifted; uint8_t raw_3[1]; } m; } swipe_dma_phys_addr_acc; /* 944c: physical-address accumulator for the DMA setup */
union swipe_expiry_u { uint16_t w; struct { uint8_t lo, swipe_session_rec_byte_a; } b; } swipe_expiry_word; /* 9450: 9590 / 958e decoded expiry words (yy<<8|mm) */
union card_bin_9590_u { uint16_t w; struct { uint8_t lo, swipe_session_rec_byte_b; } b; uint8_t raw[2]; } card_bin_9590; /* 9452: / 958e decoded expiry words (yy<<8|mm) */
uint8_t card_trailing_digits_4[4];           /* 9454: 4 trailing digits (e.g. last-4 / PIN offset) */
uint8_t ram_u8_9596;                         /* 9458 */
uint8_t ram_u8_9459;                         /* 9459: new in 2.12: flag byte (bit4 picks UI screen 0xac); cleared with dial_pack_flags_9586 */
union rx_9597_state_u { uint16_t w; struct { uint8_t lo, hi; } b; } rx_9597_state; /* 945a: 0 / 0x11 / 0x19 capture-profile selector */
uint8_t pad_945c[1];                         /* 945c: unused RAM 945c-945c */
uint8_t swipe_rx_enable;                     /* 945d: 1 = receiver armed */
uint8_t swipe_rx_status_code;                /* 945e */
uint8_t swipe_char_buf[0x28];                /* 945f: decoded 5-bit chars (4 data + parity) */
uint8_t pad_9487[40];                        /* 9487: unused RAM 9487-94ae */
uint8_t swipe_sample_buf[0x200];             /* 94af: DMA destination: 1 sample per byte (bit0) */
uint8_t *swipe_char_wr_ptr;                  /* 96af: cursor into swipe_char_buf */
uint8_t *swipe_sample_rd_ptr;                /* 96b1: cursor into swipe_sample_buf */
uint8_t swipe_same_count_agree;              /* 96b3: consecutive "same count" counter (max 4) */
uint8_t swipe_char_buf_fresh_flag;           /* 96b4: 1 = char buffer was cleared (nothing decoded yet) */
uint8_t swipe_rx_event_class;                /* 96b5: last classified event code (1,2,3,4,5,6,0x10) */
uint8_t swipe_dma_prev_count;                /* 96b6: previous DMA remaining-count reading */
uint8_t swipe_rx_dir_mode;                   /* 96b7: 1 = forward capture, 3 = reverse/read-out mode */
uint8_t swipe_validate_flag_a;               /* 96b8: 96f5 ES retry count, 96f4, 96f8 validate flags */
uint8_t swipe_es_retry_count;                /* 96b9: ES retry count, 96f4, 96f8 validate flags */
uint8_t swipe_rx_es_idx;                     /* 96ba: 1-based index of end sentinel (0x1F) */
uint8_t swipe_rx_fs_idx;                     /* 96bb: 1-based index of field separator (0x0D) / end */
uint8_t swipe_rx_validate_flags;             /* 96bc: 96f5 ES retry count, 96f4, 96f8 validate flags */
uint8_t swipe_event_count;                   /* 96bd: event counter */
uint8_t swipe_rx_err_bits;                   /* 96be: decode error bits: 1 parity,2 LRC,4 bad SS/char,8 length,0x10 latched,0x20 field */
uint8_t card_cmd_enable_flag;                /* 96bf: decoded port-0x40 status bits (see swipe_sensors_read) | periph status bit2 (decoded by swipe_sensors_read) */
uint8_t swipe_sensor_p40b1;                  /* 96c0: decoded port-0x40 status bits (see swipe_sensors_read) */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t swipe_sensor_any;                    /* 96c1: decoded port-0x40 status bits (see swipe_sensors_read) */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint8_t ram_96fe;                            /* 96c2 */
uint8_t swipe_rx_enable_alt;                 /* 96c3 */
uint8_t pad_96c4[1];                         /* 96c4: unused RAM 96c4-96c4 */
union line_current_loss_cnt_u { uint16_t w; struct { uint8_t lo, hi; } b; } line_current_loss_cnt; /* 96c5 */
uint8_t line_current_loss_tick_count;        /* 96c7 */
uint8_t card_async_event_flag;               /* 96c8 */
uint8_t svc_fault_clear_due;                 /* 96c9: zeroed when event 0x198 clears (meaning unknown) */
uint8_t service_msg_code;                    /* 96ca */

/* --- SVC: service handles --- */
uint8_t service_msg_prev_code;               /* 96cb */
uint8_t service_limited_flag;                /* 96cc */
uint8_t terminal_status_phase;               /* 96cd */
uint8_t boot_stage_flags;                    /* 96ce */
uint8_t ncc_busy_flag_970b;                  /* 96cf */
struct config_rec config_image;              /* 96d0: the 156-byte provisioning image (include/config_type.h) */

/* --- DLA: DLA hand-off --- */
uint8_t ncc_tx_pending_flag;                 /* 976c */

/* --- RAT: rates and tariff --- */
union tariff_blk1_view tariff_blk1;          /* 976d */
uint8_t pad_9780[6];                         /* 9780: unused RAM 9780-9785 */
uint8_t rate_last_adj_a;                     /* 9786 */
uint8_t rate_last_adj_b;                     /* 9787 */
uint8_t rate_last_adj_mode;                  /* 9788 */
union tariff_blk2_view tariff_blk2;          /* 9789: tariff block 2 (19 B); bank_54 views it as m54_s19 / m54_s9, bank_1b as tar_blk / tar9_wtail */
uint8_t rate_adjust_flags;                   /* 979c */
union rate_elt_cur_view rate_elt_cur;        /* 979d */
union b_97e2_u { uint16_t w; struct { uint8_t lo, tariff_cmd_flags_byte; } b; } tariff_cmd_code_cur; /* 97a6 */
uint8_t tariff_flag_bits_97e4[1];            /* 97a8 */
struct rec9 tariff_rec_cur;                  /* 97a9 */
union tariff_rec_read_view tariff_rec_read;  /* 97b2 */
struct tariff_step_work_blk_s tariff_step_work_blk; /* 97bb */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_timing_block[1];                /* 97c9 */
uint16_t call_timing_word_a;                 /* 97ca */
uint16_t call_timing_word_b;                 /* 97cc */

/* --- RAT: rates and tariff --- */
uint16_t rate_midcall_word_a;                /* 97ce */
uint8_t pad_97d0[5];                         /* 97d0: unused RAM 97d0-97d4 */
uint16_t rate_midcall_work_word;             /* 97d5 */
struct tar_ctx tariff_ctx;                   /* 97d7: tariff context (12 B) */
uint16_t rate_midcall_word_981f;             /* 97e3 */
uint8_t tariff_mode;                         /* 97e5 */
uint16_t rate_midcall_word_9822;             /* 97e6 */
uint16_t call_tariff_rate_amount;            /* 97e8 */
uint16_t rate_midcall_word_9826;             /* 97ea */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_tariff_prime_flag;              /* 97ec */
uint16_t call_msg_offset_unaligned;          /* 97ed: (unaligned word) */

/* --- RAT: rates and tariff --- */
uint16_t msg_w_982b;                         /* 97ef */
uint16_t rate_midcall_word_982d;             /* 97f1 */
uint8_t tariff_load_state;                   /* 97f3 */
uint8_t stats_block_tail_7b[7];              /* 97f4 */

/* --- STA: statistics --- */
union stats_blk_ptr_view stats_blk_ptr;      /* 97fb */
uint16_t stats_backup_commit_seq;            /* 97fd */
uint8_t stats_block_dirty_flags;             /* 97ff */
uint8_t cdr_pending_flags_983c;              /* 9800 */
uint8_t craft_session_active;                /* 9801: call/mode selector (1 = card?) [unresolved] | =1 enables the "latch" block in update */
uint8_t config_sel_changed_flag;             /* 9802 */
uint8_t config_sel_msg_current;              /* 9803 */
uint8_t ram_u8_9804;                         /* 9804: new in 2.12: UI byte (0x20 after the call-fail step limit; tested by ui_screen_poll_dispatch) */
uint8_t dla_handoff_flags;                   /* 9805: bit1 = dial session active */
union craft_status_bytes_u craft_status_bytes; /* 9806: per-priority pending request bytes (bit7 = in progress, low 7 = id) */
uint8_t timer_hw_input_sense_level;          /* 980e */
uint8_t hw_input3_sense_level;               /* 980f */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_charge_commit_state;            /* 9810 */
uint8_t stats_commit_state;                  /* 9811: cleared when > 4 */
uint8_t ncc_retry_index;                     /* 9812 */
uint16_t cdr_seq_counter;                    /* 9813: last TCDR sequence number */
union term_fault_word_a_u { uint16_t w; struct { uint8_t lo, craft_oos_flags; } b; } term_fault_word_a; /* 9815 */
union term_fault_word_b_u { uint16_t w; struct { uint8_t lo, craft_change_flags; } b; } term_fault_word_b; /* 9817: maintenance/status latches | low byte */
union ui_cardslot_flags_u { uint16_t w; struct { uint8_t lo, ncc_call_req_flags; } b; } ui_cardslot_flags; /* 9819: low byte (declared u16 in boot.c; only the low byte is tested here) | bank_3c accesses it 8-bit (ld a,(9854); and 0dfh); matches bank_3c.c */
uint8_t terminal_status_shadow;              /* 981b */
uint8_t terminal_status;                     /* 981c: bit7: fault event 23 (RAM defective) sticky latch; guards the non-config branches | 0x80 = fault event 23 (RAM defective, public Nortel alarm table) */
union ncc_dla_state_flags_u { uint16_t w; struct { uint8_t lo, craft_call_mode_flags; } b; uint8_t term_aux_a; } ncc_dla_state_flags; /* 981d: status bits: 1 = reset-cause seen, 2 = record fault noted | bit2 cleared by type 0x33; bits5/6 = alarm/maint hold */
uint8_t call_phase;                          /* 981f: 1/3/0x10 line/link kind (0x10 = coin-seen marker) | 2 or 3 = a mode in which keys go to task 0x1a */
uint8_t ui_mode_phase_request;               /* 9820 */
uint8_t call_mode_flags_985c;                /* 9821 */

/* --- OPC: opcode buffer --- */
uint8_t table_entry_scratch_20[0x14];        /* 9822 */
uint8_t ncc_provision_flags;                 /* 9836 */
union ram_9872_u { uint32_t l; struct { uint16_t lo, hi; } w; } prov_checksum_shadow; /* 9837 */
uint8_t ram_u8_9876;                         /* 983b */
uint8_t ram_u8_9877;                         /* 983c */
uint8_t tone_param_9878;                     /* 983d */
uint8_t provision_param_9879;                /* 983e */

/* --- CRF: craft/installer menu and operations --- */
uint16_t craft_install_clear_987a;           /* 983f */

/* --- PRV: provisioning --- */
uint8_t ncc_rec_tab_b_cursor;                /* 9841 */
uint8_t call_input_flag_987d;                /* 9842 */
uint8_t call_input_mode;                     /* 9843: 1 or 2 suppresses a leading 'a' */
int32_t cardslot_time_rounded;               /* 9844 */
uint8_t call_card_aux_snapshot;              /* 9848: new in 2.12: card_slot_aux_byte value used for the snapshot record (byte between cardslot_time_rounded 9844 and call_card_digits_snapshot 9849) */

/* --- LRC: line record state --- */
uint8_t call_card_digits_snapshot[0xb];      /* 9849 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t cdr_record_snapshot[2];              /* 9854 */
uint8_t call_dial_digits_snapshot[0xb];      /* 9856 */
uint8_t call_card_digits_backup[0x14];       /* 9861 */
uint8_t call_snapshot_aux_buf[0x19];         /* 9875 */
uint8_t cdr_flags_98c8;                      /* 988e */
uint8_t cdr_pending_flag_991f;               /* 988f */

/* --- PRV: provisioning --- */
uint8_t ncc_slot_table[82];                  /* 9890 */

/* --- FAR: far-bank accessors and wrappers --- */
uint8_t ram_u8_98e2;                         /* 98e2: S1 floor: call-record temp NV byte (98e2 in both ROMs) */
uint8_t pad_98e3[301];                       /* 98e3: unused RAM 98e3-9a0f */
union cdr_list_ring_view cdr_list_ring;      /* 9a10: CDR list ring (id 0x35) */
uint8_t ring_rec_pending_class38[0x18];      /* 9a28 */
uint8_t ring_rec_pending_class25[0x18];      /* 9a40 */
union ncc_alarm_queue_view ncc_alarm_queue;  /* 9a58 */
union ncc_maint_queue_view ncc_maint_queue;  /* 9a70 */
uint8_t ring_rec_index_image[0x18];          /* 9a88 */
union table_ack_ring_view table_ack_ring;    /* 9aa0: table-update-ack ring */
struct ring_big_buf_s ring_big_buf;          /* 9ab8 */

/* --- STA: statistics --- */
int16_t charge_increment_table[0x10];        /* 9c26 */
uint16_t stats_count_increment_table[0x10];  /* 9c46 */
uint8_t coin_unit_flags_tab[0x10];           /* 9c66 */
uint16_t provision_percent_a577;             /* 9c76 */
uint16_t stats_counter_limit;                /* 9c78 */
uint16_t stats_blk_count_limit;              /* 9c7a */
int32_t stats_blk_total_limit;               /* 9c7c */
uint8_t pad_9c80[2];                         /* 9c80: unused RAM 9c80-9c81 */

/* --- UI: user interface (screens, state, tasks) --- */
uint16_t call_rate_threshold;                /* 9c82 */
uint8_t pad_9c84[10];                        /* 9c84: unused RAM 9c84-9c8d */

/* --- RAT: rates and tariff --- */
uint8_t tariff_time_window_tbl[0x25f];       /* 9c8e: tariff time-window table, 607 B: 7-B header + 200 x 3-B key/rate entries, ends at tariff_cmd_table_buf 9eed; 2.11: inside ring_big_buf (+362) */
uint8_t tariff_cmd_table_buf[0x198];         /* 9eed */

/* ===== 0xA000-0xAFFF  rate/config tables, ledger, line records ===== */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_input_mode_src;                 /* a085 */
uint8_t pad_a086[25];                        /* a086: unused RAM a086-a09e */

/* --- CRF: craft/installer menu and operations --- */
uint8_t ram_u8_a0c3[2];                      /* a09f */
uint8_t ram_u8_a0c5[1];                      /* a0a1 */
uint8_t msg_record_bytes_a0c6[5];            /* a0a2: 5-byte record field copied into every message record header (NV config offset 0x11) */
uint8_t pad_a0a7[4];                         /* a0a7: unused RAM a0a7-a0aa */

/* --- CAL: call engine (state, phase, route, charge) --- */
union rate_triple_0_u rate_triple_0;         /* a0ab */
uint8_t rate_triple_1[3];                    /* a0ae */
uint8_t rate_triple_2[3];                    /* a0b1 */
union rec33_table_view rec33_table;          /* a0b4: 33 call-class records of 0x21 bytes (i < 0x21 loops; ends a519, next cell a527) */
uint8_t pad_a4f5[14];                        /* a4f5: unused RAM a4f5-a502 */
uint8_t call_dial_match_flags;               /* a503 */

/* --- DIA: dialling (digits, strings, parse) --- */
uint8_t dial_send_key_code;                  /* a504 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_state_fill_byte;                /* a505 */
uint16_t dialstr_task_timeout;               /* a506 */

/* --- DIA: dialling (digits, strings, parse) --- */
uint16_t dial_length_limit_a598;             /* a508 */
uint8_t call_mode_value_tbl[6];              /* a50a */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_commit_flag;                    /* a510 */
uint8_t call_type_gate_flag;                 /* a511 */
uint8_t call_mode_flag_a5a2;                 /* a512: distinguishes call type 6 variants */
uint8_t pad_a513[15];                        /* a513: unused RAM a513-a521 */
uint8_t tariff_load_flags;                   /* a522 */
union route_entry_pool_u route_entry_pool;   /* a523: entry = pool + index (index is a BYTE OFFSET) | route-entry pool (see layout above) */

/* --- CRF: craft/installer menu and operations --- */
uint8_t access_code_stored[4];               /* a7cf: 4-byte packed-BCD craft access code (default "2727378" = official INSTSV default, used when no assigned code in memory / */
uint8_t pad_a7d3[5];                         /* a7d3: unused RAM a7d3-a7d7 */
uint8_t dial_select_flags;                   /* a7d8: option bits 0x10/0x20/0x40 = which prefix to prepend | option bits (bit0 selects the prefix variant) */

/* --- NCC: NCC network link --- */
uint8_t ncc_cfg_asci1_tx_param;              /* a7d9 */
uint8_t ncc_cfg_param;                       /* a7da */

/* --- DLA: DLA hand-off --- */
uint8_t dla_handoff_limit_a86b;              /* a7db */

/* --- CRF: craft/installer menu and operations --- */
uint8_t craft_menu_opt_flags;                /* a7dc: new in 2.12: option byte after dla_handoff_limit_a86b (bit1 = menu item 0xde enabled); named: bit1 enables craft menu item 222 "Cash box amount" (0xde) */

/* --- EVT: events and event log --- */
uint16_t hw_input2_timer_ticks;              /* a7dd */
uint8_t dial_prefix_a_packed[4];             /* a7df: ram tables of packed prefix digits */
uint8_t dial_prefix_b_packed[4];             /* a7e3: ram tables of packed prefix digits */
uint8_t dial_prefix_c_packed[4];             /* a7e7: ram tables of packed prefix digits */
uint8_t pad_a7eb[2];                         /* a7eb: unused RAM a7eb-a7ec */
uint8_t maint_queue_opt_flags;               /* a7ed: new in 2.12: option byte after dial_prefix_c_packed (bit0 = maint-queue hold mode); named: bit0 = maint-queue hold mode */
uint8_t pad_a7ee[9];                         /* a7ee: unused RAM a7ee-a7f6 */

/* --- UI: user interface (screens, state, tasks) --- */
uint16_t ui_msg_0f_timeout;                  /* a7f7 */
uint16_t ui_secondary_slot_timeout;          /* a7f9 */
uint16_t ui_menu_timeout_ticks;              /* a7fb: configured menu timeout (ticks), floor 200 | timeout (ticks) used in states 3/4 */
uint16_t ui_slot_task_arg_a88d;              /* a7fd */
uint16_t ui_task14_arg_a88f;                 /* a7ff */
uint16_t ui_menu_timeout_b_ticks;            /* a801: timeout (ticks) for the CF_EV_TMO_B timer */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint16_t call_setup_timeout;                 /* a803 */

/* --- AUX: auxiliary device --- */
uint16_t aux_dev_threshold_a_cfg;            /* a805 */
uint8_t pad_a807[2];                         /* a807: unused RAM a807-a808 */

/* --- UI: user interface (screens, state, tasks) --- */
uint16_t ui_input_timeout_ticks;             /* a809 */
uint16_t service_msg_language_timeout;       /* a80b */
uint16_t ui_task_flags_arg;                  /* a80d */
uint16_t ui_call_screen_task_flags_a;        /* a80f */
uint8_t ui_tick_step_limit;                  /* a811: step limit */
uint16_t ui_call_screen_task_flags_b;        /* a812 */
uint8_t pad_a814[2];                         /* a814: unused RAM a814-a815 */
uint16_t call_alt_dial_ticks_a;              /* a816 */
uint16_t ui_call_screen_task_flags_c;        /* a818 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint16_t call_setup_task9_timeout_a;         /* a81a */
uint16_t task1c_flags_arg;                   /* a81c */

/* --- UI: user interface (screens, state, tasks) --- */
uint16_t ui_call_screen_word_src_a;          /* a81e */
uint16_t ui_call_screen_word_src_b;          /* a820 */
int16_t prompt_threshold_hi_a8b2;            /* a822 */
int16_t prompt_threshold_a8b4;               /* a824 */

/* --- DIA: dialling (digits, strings, parse) --- */
uint16_t call_alt_dial_ticks_b;              /* a826 */
uint16_t call_task9_timeout_b;               /* a828: a8c0 / a8ba / a8b8: timeouts passed to task_set_flags(9,..) */
uint16_t call_task9_timeout_c;               /* a82a: a8c0 / a8ba / a8b8: timeouts passed to task_set_flags(9,..) */

/* --- RAT: rates and tariff --- */
uint16_t rate_msg_task_arg_a8bc;             /* a82c */
uint8_t pad_a82e[2];                         /* a82e: unused RAM a82e-a82f */
uint16_t call_task9_timeout_d;               /* a830: / a8ba / a8b8: timeouts passed to task_set_flags(9,..) */
uint16_t call_task9_default_timeout;         /* a832: default timer value */

/* --- AUX: auxiliary device --- */
uint16_t call_aux_task10_arg;                /* a834 */
uint16_t aux_dev_threshold_b_cfg;            /* a836 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint16_t call_tone_step_delay_c8;            /* a838 */
uint8_t pad_a83a[4];                         /* a83a: unused RAM a83a-a83d */

/* --- RAT: rates and tariff --- */
uint8_t rate_msg_entries[4];                 /* a83e */
uint8_t rate_msg_start_cond_a8d2;            /* a842 */
uint8_t pad_a843[239];                       /* a843: unused RAM a843-a931 */
uint8_t rate_msg_start_cond_a9c2;            /* a932 */
uint8_t pad_a933[236];                       /* a933: unused RAM a933-aa1e */

/* --- CRF: craft/installer menu and operations --- */
uint8_t menu_gate_crc_in_b;                  /* aa1f */
uint8_t pad_aa20[1];                         /* aa20: unused RAM aa20-aa20 */
uint8_t menu_gate_crc_in_a;                  /* aa21 */
uint8_t menu_gate_cfg_block_cmd;             /* aa22 */
uint8_t pad_aa23[1];                         /* aa23: unused RAM aa23-aa23 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_event_seq_limit;                /* aa24 */
uint8_t dial_pack_flags_aab5;                /* aa25 */
uint8_t dial_option_flags_aab6;              /* aa26: bit5 = free/special-rate override */
uint8_t aab7_mode;                           /* aa27: 0..3 selector read by dtmf_sess_reset_state */
uint8_t call_cfg_flag_aab8;                  /* aa28 */
uint8_t call_dial_flags_aab9;                /* aa29: bit6 selects the UI-vs-rating end action | (bit0 gates one hard-fault input) */

/* --- AUX: auxiliary device --- */
uint8_t call_task26_timer_units;             /* aa2a */
uint8_t config_sel_byte_lo_aabb;             /* aa2b */
uint8_t config_sel_byte_hi_aabc;             /* aa2c */
uint8_t config_sel_aabd;                     /* aa2d */
uint8_t call_mode_flags_aabe;                /* aa2e */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_charge_tick_limit;              /* aa2f */
uint8_t route_auto_entry_t6;                 /* aa30: new in 2.12: config byte after call_charge_tick_limit: dial-class entry (1-based) auto-dialled on a type-6 route */

/* --- DIA: dialling (digits, strings, parse) --- */
uint8_t dial_class_entry_type3;              /* aa31 */
uint8_t dial_class_entry_type4;              /* aa32 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t ram_u8_aa33;                         /* aa33: new in 2.12: config byte after dial_class_entry_type4 (call-tone step-11 hold, seconds), role from its one reader */
uint8_t auto_dial_hold_secs;                 /* aa34: new in 2.12: config byte after ram_u8_aa33: seconds before the end codes in call state 0x1a */
uint8_t route_auto_entry_t4;                 /* aa35: new in 2.12: config byte: dial-class entry (1-based) auto-dialled on a type-4 route */
uint8_t route_auto_entry_t5;                 /* aa36: new in 2.12: config byte: dial-class entry (1-based) auto-dialled on a type-5 route */
uint8_t rate_msg_option_flags;               /* aa37 */

/* --- UI: user interface (screens, state, tasks) --- */
uint8_t coin_escrow_cfg_bits;                /* aa38 */
uint8_t ui_call_screen_flags;                /* aa39 */
union ledger_aaca_u { uint16_t w; struct { uint8_t lo, hi; } b; struct { uint8_t raw_0; union ledger_aacb_u { uint16_t w; struct { uint8_t lo, hi; } b; } ledger_aacb; } v1; } ledger_aaca; /* aa3a */
uint8_t prompt_option_flags_aacd;            /* aa3d */
uint16_t call_prompt_timer_value;            /* aa3e */

/* --- PER: peripheral link, queue and tasks --- */
uint16_t periph_txq_frame_checksum_word;     /* aa40 */
uint8_t pad_aa42[1];                         /* aa42: unused RAM aa42-aa42 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_phase_flags_aad3;               /* aa43 */
uint8_t call_event_cnt_limit;                /* aa44 */
uint8_t call_tone_step_arg_aad5;             /* aa45 */
uint16_t call_dispatch_timer_ticks_a;        /* aa46 */
uint16_t call_dispatch_timer_ticks_b;        /* aa48 */
uint8_t ncc_tx_gate_enable_cfg;              /* aa4a: flags gating the append (meaning unknown) */
uint8_t line_call_step_retry_limit;          /* aa4b: configured failure limit (0 = off) */
uint8_t dial_flag_interval_cfg;              /* aa4c */

/* --- DLA: DLA hand-off --- */
uint8_t ncc_call_event_limit_a;              /* aa4d */
uint8_t ncc_call_event_limit_b;              /* aa4e */
uint8_t call_event_flags;                    /* aa4f */

/* --- DIA: dialling (digits, strings, parse) --- */
uint8_t dial_number_len_param_b;             /* aa50 */
uint8_t dial_class_entry_type2;              /* aa51 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_alloc_suppress_flags;           /* aa52 */

/* --- DIA: dialling (digits, strings, parse) --- */
uint8_t dial_number_len_param_a;             /* aa53 */

/* --- LRC: line record state --- */
uint8_t latch_limit_aae4;                    /* aa54 */
uint8_t latch_limit_aae5;                    /* aa55 */

/* --- DIA: dialling (digits, strings, parse) --- */
uint8_t dial_class_entry_default;            /* aa56 */
uint8_t periph_txq_option_flags;             /* aa57 */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint16_t card_task27_arg_a;                  /* aa58 */
uint16_t card_task27_arg_b;                  /* aa5a */
uint16_t card_async_timeout_c;               /* aa5c */
uint16_t card_async_timeout_d;               /* aa5e */
uint16_t card_async_timeout_e;               /* aa60 */

/* --- SWP: card swipe --- */
uint16_t line_current_loss_limit;            /* aa62 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_tone_step_hold_a;               /* aa64 */
uint8_t call_tone_step_delay_f5;             /* aa65 */
uint8_t call_tone_step_offset_f6;            /* aa66 */
uint8_t call_tone_step_delay_f7;             /* aa67 */
uint8_t call_tone_step_hold_b;               /* aa68 */
uint8_t pad_aa69[4];                         /* aa69: unused RAM aa69-aa6c */
union line_records_view line_records;        /* aa6d: line record table, rows of 0x39 up to node_acc2_unused at acc2 (typed views per TU: line_records_rows / _aafd / _rec39 ...) */
uint8_t pad_ac32[121];                       /* ac32: unused RAM ac32-acaa */

/* --- CRD: smartcard (ASCI0, T=0/T=1, ATR, card ops) --- */
uint8_t key_tab_ad3b[8][8];                  /* acab: 8-byte key slots */

/* --- RAT: rates and tariff --- */
uint8_t rate_class_bitfield_tbl[0x10];       /* aceb */
m54_s8 rate_tbl_ad8b[10];                    /* acfb: rate table rows (8 B), indexed by class-1 */

/* --- CRD: smartcard (ASCI0, T=0/T=1, ATR, card ops) --- */
uint16_t card_type_nibble_tbl[0x22];         /* ad4b: 2-byte entries */
union card_type_tbl_view card_type_tbl;      /* ad8f: RAM issuer table (NCC-provisioned), 0x24-byte entries */

/* ===== 0xB000-0xBFFF  records, CDR/call staging, stats, task table ===== */
uint8_t plk_tail_flags;                      /* b20f */

/* --- CRF: craft/installer menu and operations --- */
uint8_t ram_u8_b2a0[2];                      /* b210 */
uint8_t ram_u8_b2a2[1];                      /* b212 */
union craft_tel_number_rec_u craft_tel_number_rec; /* b213 */
uint8_t craft_ncc_num1_head[6];              /* b218 */
uint8_t craft_ncc_num1_tail[4];              /* b21e */
uint8_t craft_ncc_num2_head[6];              /* b222 */
uint8_t craft_ncc_num2_tail[4];              /* b228 */
uint32_t plk_tail_result_dword;              /* b22c */
uint8_t pad_b230[18];                        /* b230: unused RAM b230-b241 */
union rec_b2d2_hdr_u { uint16_t w; uint8_t *p; } rec_b2d2_hdr; /* b242: diag-counter checksum byte pointer; 0 = diagnostics off [inferred] */
union call_stats_record_ptr_u { uint16_t w; uint8_t *p; } call_stats_record_ptr; /* b244: scheduler-snapshot enable/arg; 0 = off */
union rec_b2d6_hdr_u { uint16_t w; uint8_t *p; } rec_b2d6_hdr; /* b246 */
union rec_b2d8_hdr_u { uint16_t w; uint8_t *p; } rec_b2d8_hdr; /* b248 */
uint8_t index_image_valid;                   /* b24a */
uint8_t startup_rec_b2db_buf[0x64];          /* b24b */
union call_stats_record_buf_u call_stats_record_buf; /* b2af */
struct cdr_open_record_buf_s cdr_open_record_buf; /* b301 */
union cdr_call_record_buf_u cdr_call_record_buf; /* b33c: checksum + 0x36 TCDR + 4 spare bytes */
uint8_t pad_b377[1];                         /* b377: unused RAM b377-b377 */

/* --- PER: peripheral link, queue and tasks --- */
uint8_t periph_crc16_result[2];              /* b378: /b409: crc16 result */
union ncc_record_b40a_base_u ncc_record_b40a_base; /* b37a: data CRC'd by the init handshake */

/* --- ERR: error counters --- */
uint16_t cfg_ram_init_magic;                 /* b396: 0xa55a = config RAM initialised */

/* --- NCC: NCC network link --- */
uint8_t ncc_session_tx_flag;                 /* b398 */
uint8_t cfg_ram_block[0x60];                 /* b399 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_rec_pub_const_3f;               /* b3f9 */
uint8_t call_rec_pub_tmp_byte;               /* b3fa */
uint8_t call_rec_pub_flag_bit1;              /* b3fb */
union call_rec_dial_digits_u call_rec_dial_digits; /* b3fc */
uint8_t pad_b3fe[8];                         /* b3fe: unused RAM b3fe-b405 */
uint8_t call_rec_pub_date6[6];               /* b406 */
uint8_t call_rec_pub_route_index;            /* b40c */
uint8_t call_mode_param_b49d[1];             /* b40d: current mode/phase high-nibble image */

/* --- AUX: auxiliary device --- */
uint8_t opt0_latched_flag;                   /* b40e: latched when the provisioning option flag0 test passes (set by opt0_latched_set_if_on) */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_rec_pub_flags;                  /* b40f */
uint8_t pad_b410[2];                         /* b410: unused RAM b410-b411 */
uint8_t ncc_session_flag_b4a2;               /* b412 */

/* --- NCC: NCC network link --- */
uint8_t ncc_req11_timestamp[4];              /* b413 */
uint8_t ncc_call_reason_code_copy;           /* b417 */
uint8_t ncc_tx_slot_sel;                     /* b418 */
uint8_t ncc_session_flag_b4a9;               /* b419 */
uint8_t ncc_req10_timestamp[6];              /* b41a */
struct boot_state_tab_copy_b_s boot_state_tab_copy_b; /* b420 */
union ncc_input_status_rec_u ncc_input_status_rec; /* b42b */
struct boot_state_tab_copy_c_s boot_state_tab_copy_c; /* b436 */
struct boot_state_tab_master_s boot_state_tab_master; /* b441 */
uint8_t pad_b44c[3];                         /* b44c: unused RAM b44c-b44e */

/* --- DLA: DLA hand-off --- */
uint8_t ncc_call_req_pending_flag;           /* b44f */
uint8_t call_setup_sel_index;                /* b450 */

/* --- CDR: call detail records --- */
uint8_t auth_stage[8];                       /* b451: auth code staging (RE) */
uint8_t pad_b459[14];                        /* b459: unused RAM b459-b466 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t ram_u8_b4f7;                         /* b467 */
uint8_t cdr_accum_state_flags;               /* b468 */
union dial_digits_u dial_digits;             /* b469: dialed number, packed BCD, 0xEE-filled when unused */
uint8_t cdr_call_record_byte;                /* b473 */
uint8_t cdr_card_digits_rec[0xa];            /* b474 */

/* --- SWP: card swipe --- */
uint8_t cdr_card_const_rec[2];               /* b47e */
union cdr_card_bin_rec_u cdr_card_bin_rec;   /* b480 */
union cdr_card_digits2_rec_u cdr_card_digits2_rec; /* b484 */
uint8_t pad_b486[2];                         /* b486: unused RAM b486-b487 */

/* --- CAL: call engine (state, phase, route, charge) --- */
union cdr_pin_digits_rec_u cdr_pin_digits_rec; /* b488 */
uint8_t cdr_call_mode_code;                  /* b48a */
uint8_t cdr_card_slot_aux_byte;              /* b48b */

/* --- CDR: call detail records --- */
uint16_t call_charge_seq_counter;            /* b48c */
uint8_t pad_b48e[13];                        /* b48e: unused RAM b48e-b49a */
uint8_t call_record_snapshot_buf[0x17];      /* b49b */
uint8_t timer_event_flags;                   /* b4b2: bit7 = suppress deadline timer */

/* --- NCC: NCC network link --- */
uint32_t provision_table_value_b543;         /* b4b3 */

/* --- PRV: provisioning --- */
struct rent *audit_rec_cursor;               /* b4b7 */
uint8_t pad_b4b9[1];                         /* b4b9: unused RAM b4b9-b4b9 */

/* --- HK: hook tables --- */
uint16_t dl_settings_crc;                    /* b4ba: new in 2.12: CRC-16 of dl_settings_block */
struct dl_settings_blk dl_settings_block;    /* b4bc: new in 2.12 as a whole: 100-byte download-settings record image (2.11 b54c, no container cell) */

/* --- DSC: descriptor pool/vtables --- */
uint8_t desc_sweep_enable;                   /* b520: bit 7 gates the sweep [inferred] */
uint8_t pad_b521[6];                         /* b521: unused RAM b521-b526 */

/* --- CDR: call detail records --- */
uint32_t trn_amount_a;                       /* b527: amount added by the mode-1 ("TRN") accumulate */
uint8_t pad_b52b[68];                        /* b52b: unused RAM b52b-b56e */

/* --- TRC: trace ring --- */
uint16_t stat_counter_tab[0xe];              /* b56f: 14 u16 counters */
uint8_t pad_b58b[30];                        /* b58b: unused RAM b58b-b5a8 */

/* --- CMD: command tables --- */
uint8_t cardslot_tmr_rtc_field[2];           /* b5a9: {minutes, seconds} duration the card-slot command timer is built from (rtc_field_to_epoch_5 reads these 2 bytes; mode 2 of the command table step) */

/* --- DSC: descriptor pool/vtables --- */
uint16_t desc_sweep_period;                  /* b5ab: re-arm argument for task 0x32 */
uint32_t desc_expire_ticks;                  /* b5ad: /b63f expiry threshold [inferred] */
uint8_t desc_sweep_batch;                    /* b5b1: slots examined per sweep run */

/* --- SIO: serial I/O (ASCI, CSIO) --- */
uint8_t uart1_asci_hook_arg_a;               /* b5b2 */
uint8_t uart1_asci_hook_arg_b;               /* b5b3 */

/* --- PCH: protocol channels A/B --- */
uint8_t pchan_endpoint_cmd_ctx_p1[0x24];     /* b5b4 */
uint16_t pchan_endpoint_cmd_ctx_p2;          /* b5d8 */
struct t3_b42 g_b66a;                        /* b5da */
struct t3_b42 g_b66d;                        /* b5dd */
uint8_t pchan_a_session_limit_a;             /* b5e0 */
uint8_t pchan_a_session_limit_b;             /* b5e1 */
uint16_t pchan_a_window_max;                 /* b5e2 */
uint8_t pchan_a_window_divisor_a;            /* b5e4 */
uint8_t pchan_a_window_divisor_b;            /* b5e5 */
uint16_t pchan_a_task_evt_flags_1;           /* b5e6 */
uint16_t pchan_a_task_evt_flags_2;           /* b5e8 */
uint16_t pchan_a_task_evt_flags_3;           /* b5ea */
uint16_t pchan_a_task_evt_flags_4;           /* b5ec */

/* --- PLK: protocol link layer (bank 4E) --- */
uint8_t pchan_b_rx_count_max;                /* b5ee */
uint8_t pchan_b_rx_count_max_alt;            /* b5ef */

/* --- PCH: protocol channels A/B --- */
uint16_t b_data_timeout;                     /* b5f0: deadline constant used by pchan_b_open_request */

/* --- PLK: protocol link layer (bank 4E) --- */
uint16_t pchan_b_tx_evt_flags;               /* b5f2 */
uint16_t pchan_b_rx_evt_flags_2;             /* b5f4 */
uint16_t pchan_b_rx_limit;                   /* b5f6 */
uint16_t pchan_b_rx_evt_flags_4;             /* b5f8 */
uint16_t pchan_b_tx_threshold_a;             /* b5fa */
uint16_t pchan_b_tx_threshold_b;             /* b5fc */
uint16_t pchan_b_rx_threshold;               /* b5fe */
uint8_t pad_b600[124];                       /* b600: unused RAM b600-b67b */

/* --- UTL: utilities --- */
uint8_t call_0d_enable_cfg;                  /* b67c: new in 2.12: config byte enabling call state 0x0d */
uint8_t call_0d_tmr1_ticks;                  /* b67d: new in 2.12: config byte, call-state-0x0d timer 1 ticks */
uint8_t call_0d_text_suffix;                 /* b67e: new in 2.12: config byte, character appended to the call-state-0x0d texts */
uint8_t call_0d_param_cfg;                   /* b67f: new in 2.12: config byte, two call-state-0x0d parameter nibbles */
uint8_t call_0d_tmr2_secs;                   /* b680: new in 2.12: config byte, call-state-0x0d timer 2 seconds */
uint8_t call_0d_number_bcd[4];               /* b681: new in 2.12: config, the 4-byte packed number shown in call state 0x0d step 1 */
uint8_t pad_b685[651];                       /* b685: unused RAM b685-b90f */

/* --- NCC: NCC network link --- */
uint8_t ncc_speed_flag;                      /* b910: selects the timing set */
uint16_t cfg_task_evt_flags_1;               /* b911: / b9a3 config timer values (ticks) */
uint16_t cfg_task_evt_flags_2;               /* b913: b9a1 / b9a3 config timer values (ticks) */
uint16_t cfg_line_dial_evt_flags_a;          /* b915 */
uint16_t cfg_line_dial_evt_flags_b;          /* b917 */

/* --- DTM: DTMF --- */
uint16_t cfg_dtmf_evt_flags;                 /* b919: config word, non-zero enables the 2-stage send */
uint8_t pad_b91b[2];                         /* b91b: unused RAM b91b-b91c */
uint16_t cfg_line_dial_evt_flags_c;          /* b91d */
uint8_t pad_b91f[2];                         /* b91f: unused RAM b91f-b920 */
uint8_t slot_cfg_b9b1[5][3];                 /* b921: 3-byte config records indexed by c */

/* --- LIN: line control and line events --- */
uint8_t line_call_status_flags_b9c0;         /* b930 */

/* --- DLA: DLA hand-off --- */
uint8_t line_call_status_flags_2;            /* b931 */
uint8_t cfg_call_retry_limit;                /* b932: max retries */
uint16_t config_checksum_stored_1;           /* b933 */
uint16_t config_checksum_stored_2;           /* b935 */
uint8_t hook_count_flags_b9c7;               /* b937: bit0/2 = scheduled DL pending, bit1 = go acknowledged, bit3 = see x1-download-agent.md */

/* --- NCC: NCC network link --- */
uint8_t ncc_record_b9c8_base;                /* b938 */
uint8_t pad_b939[1];                         /* b939: unused RAM b939-b939 */
uint16_t ncc_queue_slot_match_word;          /* b93a: b9cf/b9ca: match keys for ncc_queue_slot_matches modes 0 and 4 */
uint8_t pad_b93c[1];                         /* b93c: unused RAM b93c-b93c */
uint8_t ncc_queue_slot_match_byte;           /* b93d: match key for mode 3 */
uint8_t pad_b93e[1];                         /* b93e: unused RAM b93e-b93e */
uint16_t ncc_queue_slot_match_word2;         /* b93f: /b9ca: match keys for ncc_queue_slot_matches modes 0 and 4 */
uint8_t ncc_msg_record_flag_buf[5];          /* b941: 5-byte field copied in for type 0x0a (RE) */
uint8_t pad_b946[6];                         /* b946: unused RAM b946-b94b */
uint8_t ncc_cdr_pending_bits;                /* b94c */
uint8_t ncc_ring_record_index;               /* b94d: round-robin index into the 12-entry index table (0..11) */
uint8_t ncc_call_idle_counter_b;             /* b94e */
uint8_t ncc_call_event_counter;              /* b94f */
uint8_t ncc_call_req_active_flag;            /* b950: Batch2 roled, naming-fidelity */
uint8_t ncc_tx_suppress_flag;                /* b951: flags gating the append (meaning unknown) | Batch2 roled, naming-fidelity */
uint16_t ncc_session_timeout_ticks;          /* b952 */
uint16_t ncc_provision_rec_len;              /* b954: running write cursor for the opcode-class record copy (0 = idle) */
uint8_t ncc_tx_build_flags;                  /* b956: (session.c: ncc_ack_flags) */
uint8_t ncc_next_tx_type;                    /* b957 */
uint8_t dla_handoff_pending_a;               /* b958: b? current tx record type (session.c) | see session.c */
uint8_t ncc_tx_record_loop_counter;          /* b959 */
uint8_t ncc_link_event_code;                 /* b95a */
uint16_t ncc_link_event_flags;               /* b95b */
union dla_handoff_pending_b_u { uint16_t w; struct { uint8_t lo, modem_variant_flags; } b; } dla_handoff_pending_b; /* b95d: (byte store here) */
uint8_t pad_b95f[2];                         /* b95f: unused RAM b95f-b960 */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint8_t card_c3_shadow;                      /* b961: port 0xc3 shadow */

/* --- CRD: smartcard (ASCI0, T=0/T=1, ATR, card ops) --- */
uint8_t card_power_status_flags;             /* b962: card line output shadow (bit3 = RST/power line) | port 0xc2 shadow */
uint8_t card_bus_c1_shadow;                  /* b963 */
uint8_t port_c0_shadow;                      /* b964: port 0xc0 shadow */
uint8_t port63_out_shadow;                   /* b965 */
uint8_t ctrl43_out_shadow;                   /* b966: port 0x43 output shadow */
uint8_t eeprom_ctrl_shadow;                  /* b967: port 0x42 control latch shadow | the 0x42 control-latch shadow */
uint8_t port41_out_shadow;                   /* b968: shadow of the shared port 0x41 output latch (modem.c calls it port41_out_shadow) | output latches for 0x40 / 0x41 */

/* --- HK: hook tables --- */
uint16_t terminal_cond_msg_id;               /* b969: Batch2 roled, naming-fidelity */
uint8_t craft_install_check_code;            /* b96b */

/* --- ERR: error counters --- */
uint8_t event_error_count;                   /* b96c: (event.c: error_count) */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
Tcb *cur_tcb;                                /* b96d: the currently-running task's TCB */
uint16_t ctx_stack_ptr;                      /* b96f: saved context stack pointer (scheduler_loop, asm only) */
uint8_t pad_b971[8];                         /* b971: unused RAM b971-b978 */

/* --- TMR: timers --- */
uint8_t timer_table_base[225];               /* b979 */
Tcb task_table[0x2e];                        /* ba5a: 46 task control blocks (24 B each, span ba5a..bea9) */
uint8_t rtc_epoch_convert_status;            /* beaa */
union rtc_date_time_bytes_u rtc_date_time_bytes; /* beab: six binary date/time bytes (yy mm dd hh mi ss order [inferred]) | 6-byte timestamp copy of the RTC image at c001 */
union dl_schedule_timer_arg_u { uint32_t l; int32_t sl; struct { uint16_t lo, hi; } w; } dl_schedule_timer_arg; /* beb1: n0_c001: running wall-clock epoch (RTC seconds) | live RTC words snapshotted into the frame */
union timer_now_u { uint32_t l; int32_t sl; struct { uint16_t lo, hi; } w; struct { uint8_t b0, b1, b2, b3; } b; uint8_t raw[4]; } timer_now; /* beb5: /c007: scheduler scratch words (written by the snapshot setup) | n0_c005: scratch result of the re-arm expiry */
uint8_t pad_beb9[2];                         /* beb9: unused RAM beb9-beba */
evgrp0_t event_grp0;                         /* bebb: task event group of the current task: b.ctl_events = control events (bits 0..3), b.line_call_status_flags */
evgrp23_t event_grp23;                       /* bebd: queue/aux event bits: b.queue_events, b.menu_event_flags */
uint8_t cur_task_id;                         /* bebf */

/* --- SWP: card swipe --- */
uint8_t track2_pack_hi_nibble[1];            /* bec0 */
uint8_t track2_pack_lo_nibble;               /* bec1 */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t call_charge_update_pending_flag;     /* bec2 */

/* --- AUX: auxiliary device --- */
uint8_t call_display_toggle_flag;            /* bec3 */

/* --- NV: NV store --- */
uint16_t stats_counter_tbl_a[3];             /* bec4: 3 words */
uint16_t stats_counter_tbl_b[3];             /* beca: 3 words */
uint16_t nv_rec_cnt_by_class[3];             /* bed0: 3 words */
uint16_t nv_rec_cnt_total;                   /* bed6 */
uint16_t nv_rec_cnt_peak;                    /* bed8 */
uint16_t stats_weighted_tbl[3];              /* beda: 3 words */
uint16_t stats_weighted_total;               /* bee0 */
nv_hdr_t nv_hdr;                             /* bee2: NV-store format header (include/nvhdr.h) */

/* --- CRD: smartcard (ASCI0, T=0/T=1, ATR, card ops) --- */
uint16_t card_type_match_word;               /* beed */

/* --- APD: APDU protocol (card command layer) --- */
uint8_t apdu_retry;                          /* beef: verify retry counter */

/* --- CRD: smartcard (ASCI0, T=0/T=1, ATR, card ops) --- */
uint8_t card_sec_idx;                        /* bef0: scan cursor for card_security_next_set_idx */
union card_sec_bm_u card_sec_bm;             /* bef1: 5 x {diff mask, diff-bit values} pairs (8807+2i / 8808+2i) */
union card_sec_ref_u card_sec_ref;           /* befb: copy of the 13-byte card context (cells at +8..+12) */

/* --- APD: APDU protocol (card command layer) --- */
uint8_t apdu_sess_ctx[0xd];                  /* bf08: 13-byte session/card context */
uint8_t apdu_last_kind;                      /* bf15: last status kind */
uint8_t apdu_sess_state;                     /* bf16: 0 idle 1/2/4 see apdu_session_state_machine */
apdu_fn apdu_step;                           /* bf17: current template step (0 = fresh) */
uint8_t lrec_valid_flag;                     /* bf19 */
uint8_t cmd_cursor_state_flags;              /* bf1a: bit3 -> cmd_cursor_state_update */
uint8_t cmd_busy_flags;                      /* bf1b: bit0/1/2/3 = walker/cursor/handler4/queue busy */
uint8_t cardslot_block_flag;                 /* bf1c: cleared by modreg_state_reset */
uint8_t call_end_keep_acct_flag;             /* bf1d: new in 2.12: 0/1 flag, 0 at boot; while 0 the coin link clears the credit snapshot/work on a no-charge phase-1 reply; named: set 1 at call end under dial flag0 (27:call_event_entry), cleared at dispatch start (27/21/30); while set the reset path keeps phase/accounting/swipe state (27:call_reset_to_idle_core) */
uint16_t aux_dev_state_flags;                /* bf1e: Batch2 roled, naming-fidelity */
uint16_t aux_dev_save_dial_ticks;            /* bf20: new in 2.12: call-state timer ticks for the number held in dial_digit_save_buf (sibling of aux_dev_dial_ticks) */
uint16_t aux_dev_dial_ticks;                 /* bf22: new in 2.12: call-state timer ticks derived from the aux-device number length (0 = use the configured alt-dial ticks) */
uint8_t aux_dev_dial_expect_len;             /* bf24: new in 2.12: digits expected for the dialled number class */
uint8_t aux_dev_dial_class;                  /* bf25: new in 2.12: dialled-number class bits (bit7 = classified) */

/* --- AUX: auxiliary device --- */
uint16_t call_aux_stage_ticks;               /* bf26: new in 2.12: tick counter of the timed aux stages (call_aux_stage 8/10/11/0x0c) */
uint8_t call_aux_stage_flags;                /* bf28: new in 2.12: aux-stage flag bits next to call_aux_stage (bit0 = aux-stage wait running) */
uint8_t ram_u8_bf29;                         /* bf29: new in 2.12: mode byte, 0 at boot; nonzero selects the 0x21 screen and the 0f-2 message */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t ram_u8_bf2a;                         /* bf2a: new in 2.12: byte next to ram_u8_bf29, role unclear */
uint8_t call_acct_poll_count;                /* bf2b: Batch2 roled, naming-fidelity */
uint16_t call_aux_stage;                     /* bf2c: set to 3 on coin path */
uint16_t ui_dial_flags;                      /* bf2e: option word: bit4 0x10, bit9 0x200, bit10 0x400, bit12 0x1000 | option word; bit0 -> ui_dial_flag0_test, bit1 (505d), bit13 */
uint8_t call_dial_stage_flags;               /* bf30: bit0/bit1 = "stage done" bookkeeping | bit2 set when a key was pending */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint16_t sram_integrity_magic;               /* bf31 */
uint8_t terminal_cond;                       /* bf33: terminal condition / boot phase */
uint8_t crit_nest;                           /* bf34 */
union ring_flags_u { uint16_t w; struct { uint8_t lo, craft_error_flags; } b; } ring_flags; /* bf35: control flags (bit 0x20 of hi byte = error latched) | -- scheduler/system flag word (OR'd with progress) */
uint8_t evt_bcast_pending;                   /* bf37: new in 2.12 (address): pending broadcast-event mask */
uint16_t sys_event_word;                     /* bf38: new in 2.12 (address): system event-flag word (low byte bf38, high byte bf39) */
uint8_t ctx_nest_level;                      /* bf3a: scheduler context nesting level (asm only) */
uint8_t int2_active;                         /* bf3b: new in 2.12 (address): INT2 handler in progress */
uint8_t prt0_prescale;                       /* bf3c: new in 2.12 (address): divide-by-8 prescaler of the PRT0 tick */
uint8_t tick100_count;                       /* bf3d: new in 2.12 (address): sub-tick counter (bits 0-6 count to 100, bit 7 = half-period phase) */

/* --- TMR: timers --- */
uint8_t isr_flag_c03c;                       /* bf3e: uptime tick service flag (asm only) */
uint16_t os_tick;                            /* bf3f: @ 0xC03D -- PRT0 timer ISR increments this | PRT0 tick counter */
uint32_t os_tick32;                          /* bf41: 32-bit tick extension (asm-only label) */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint8_t sched_flags_c043;                    /* bf45: scheduler flags (asm only) */

/* --- TMR: timers --- */
uint8_t wdog_kick_flag;                      /* bf46: Batch1 roled singleton (naming-fidelity) */
uint8_t wdog_miss_count;                     /* bf47: Batch1 roled singleton (naming-fidelity) */
uint8_t nmi_latch;                           /* bf48: new in 2.12 (address): NMI-seen latch */
union nvram_time_window_ref_u { uint32_t l; struct { uint16_t lo, hi; } w; } nvram_time_window_ref; /* bf49 */
uint8_t pad_bf4d[1];                         /* bf4d: unused RAM bf4d-bf4d */
uint8_t itc_shadow;                          /* bf4e: new in 2.12 (address): shadow of the ITC register (INT2 enable bit) */
uint8_t craft_error_count_clear;             /* bf4f */
uint8_t pad_bf50[1];                         /* bf50: unused RAM bf50-bf50 */

/* --- PRV: provisioning --- */
uint8_t ncc_rec_tab_a_cursor;                /* bf51 */
uint8_t pad_bf52[1];                         /* bf52: unused RAM bf52-bf52 */
uint8_t vfd_bringup_stage;                   /* bf53 */

/* --- SIO: serial I/O (ASCI, CSIO) --- */
void (*asci1_rx_vec_c052)(void);             /* bf54: indirect rx handler; jp (hl) target in the 6e98 trampoline [inferred rx] */
void (*asci1_tx_vec_c054)(void);             /* bf56: indirect tx handler; jp (hl) target in the 6ebc trampoline [inferred tx] */
uint8_t uart1_ring_buf_c056[20];             /* bf58 */
uint8_t uart1_ring_buf_c06a[20];             /* bf6c */
uint16_t ram_word_c07e;                      /* bf80 */
uint16_t ram_word_c080;                      /* bf82 */
uint8_t pad_bf84[4];                         /* bf84: unused RAM bf84-bf87 */
uint16_t ram_word_c086;                      /* bf88 */
uint16_t ram_word_c088;                      /* bf8a */
uint8_t pad_bf8c[2];                         /* bf8c: unused RAM bf8c-bf8d */
uint16_t ram_word_c08c;                      /* bf8e */
uint16_t ram_word_c08e;                      /* bf90 */
uint16_t asci1_hook_countdown;               /* bf92: asci_hook_countdown_call: 16-bit countdown, jumps through ram_word_c08e at zero; ISR reloads its low byte from asci1_hook_reload */
uint8_t ram_byte_c092;                       /* bf94 */
uint8_t pad_bf95[1];                         /* bf95: unused RAM bf95-bf95 */
uint8_t *tx_next;                            /* bf96 */
uint16_t tx_count;                           /* bf98: bytes left in this chunk */
uint8_t asci1_rx_err_latched;                /* bf9a: asci1_rx_isr_byte: latched copy of the accumulated ASCI1 error bits; >>4 is the 3rd arg of uart1_rx_ring_put */
uint8_t asci1_rx_err_acc;                    /* bf9b: asci1_rx_isr_byte: ORs in stat&0x70 per received byte, latched to asci1_rx_err_latched and cleared on a record end */
uint8_t asci1_hook_reload;                   /* bf9c: asci_hook_table_init stores its argument here; rx ISR copies it into the countdown low byte */
uint8_t rx_signalled;                        /* bf9d */
uint8_t rx_full;                             /* bf9e */
uint8_t rx_status;                           /* bf9f: 0x10 = overflow/errors flagged */
union rx_wr_u { uint16_t w; uint8_t *p; } rx_wr; /* bfa0: write cursor */
union rx_rd_u { uint16_t w; uint8_t *p; } rx_rd; /* bfa2: read cursor */
uint8_t uart1_buf_base_ptr[0x12c];           /* bfa4: UART1 receive ring (0x12c bytes; the write/read cursors rx_wr/rx_rd wrap at uart1_tx_buf_ptr) */

/* ===== 0xC000-0xCFFF  kernel/ISR flags, UART1, descriptor pools, pchan, APDU ===== */

/* --- SIO: serial I/O (ASCI, CSIO) --- */
uint8_t uart1_tx_buf_ptr[0x20];              /* c0d0: -- 0x20-byte tx chunk staging */
uint8_t tx_chunk_len;                        /* c0f0: bytes in the current tx chunk */
uint32_t tx_ptr;                             /* c0f1 */
uint16_t tx_sent;                            /* c0f5 */
uint16_t tx_remaining;                       /* c0f7 */
uint8_t uart1_tx_busy;                       /* c0f9 */
uint8_t uart1_open_cfg_c1f8;                 /* c0fa */
uint16_t uart1_open_cfg_c1f9;                /* c0fb */
uint8_t uart1_open_cfg_c1fb;                 /* c0fd */
uint16_t uart1_open_cfg_c1fc;                /* c0fe */
uint8_t uart1_open_cfg_param;                /* c100 */
uint8_t uart1_open_flag_c1ff;                /* c101 */
uint8_t uart1_open_options;                  /* c102 */
uint16_t uart1_open_param_word0;             /* c103 */
uint16_t uart1_open_param_word1;             /* c105 */
struct b3 n0_c205;                           /* c107 */
struct b3 n0_c208;                           /* c10a */
uint8_t pad_c10d[2];                         /* c10d: unused RAM c10d-c10e */

/* --- PRV: provisioning --- */
int16_t ring_audit_chunk_pos;                /* c10f: new in 2.12: slot position of the chunked ring scan in the RAM audit */

/* --- CRF: craft/installer menu and operations --- */
uint8_t craft_alarm_view_idx;                /* c111: new in 2.12: index of the alarm shown by the Show alarms craft item */
uint16_t tariff_code_word;                   /* c112 */
uint8_t pad_c114[4];                         /* c114: unused RAM c114-c117 */

/* --- PER: peripheral link, queue and tasks --- */
uint8_t periph_retry_loop_count;             /* c118: retry-loop counter, saturates at 100 */
uint8_t periph_sub_state;                    /* c119: sub-handshake result (0 = idle, 1 = started) | sub-handshake result */
uint8_t periph_handshake_retry_count;        /* c11a: sub-handshake attempt counter ('D' does not count) */
uint8_t periph_hw_busy_flag;                 /* c11b */
uint8_t periph_xfer_outbound_flag;           /* c11c: 1 = outbound transfer direction [inferred] */
uint8_t periph_link_mode;                    /* c11d: link mode 0..3 (3 = failed/recovering) [inferred] */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t ram_u8_c11e;                         /* c11e: new in 2.12: digit count of the type-0x10 route record of the current call */
uint32_t call_charge_adjust_u32;             /* c11f */
uint8_t tone_pulse_seen_flag;                /* c123 */
uint8_t tone_gap_ok_flag;                    /* c124 */
uint8_t tone_gap_active_flag;                /* c125 */
uint8_t tone_step_reserved_flag_c017;        /* c126 */
uint8_t tone_prev_count_c018;                /* c127 */
uint8_t tone_gap_count_small;                /* c128 */
uint32_t tone_gap_count_a_u32;               /* c129 */
uint32_t tone_gap_count_b_u32;               /* c12d */
uint16_t tone_start_tick_c022;               /* c131 */
uint16_t tone_gap_start_tick_c024;           /* c133 */
uint16_t tone_pulse_elapsed_ticks;           /* c135 */
uint16_t tone_gap_elapsed_ticks;             /* c137 */

/* --- CRD: smartcard (ASCI0, T=0/T=1, ATR, card ops) --- */
uint8_t card_mult;                           /* c139: unit multiplier {1,5,10,25} (mult_lut[(v&3)]) */
uint8_t des_key_c24c[8][0x81];               /* c13a: 0x81-byte DES key cache records, byte0 = ready */

/* --- CAL: call engine (state, phase, route, charge) --- */
uint8_t c654;                                /* c542: bit0 = ... [inferred] */
uint8_t alt_digit_mode_flag;                 /* c543 */
uint8_t alt_digit_timer_ticks;               /* c544: x10 = timer ticks */
uint8_t alt_digit_buf[4];                    /* c545 */
uint8_t call_alt_digit_flag;                 /* c549 */
uint8_t event_ring_next_slot;                /* c54a: next event-ring slot, 0..99 */

/* --- PER: peripheral link, queue and tasks --- */
uint8_t periph_msg_tx_accepted_flag;         /* c54b: set to 1 after a frame is accepted for tx */
struct periph_msg_slot periph_msg_pool[2];   /* c54c: peripheral message pool (PERIPH_MSG_SLOTS slots of 251 B) */
uint8_t card_active_family;                  /* c742: 0x0f = none */

/* --- TRC: trace ring --- */
uint8_t trace_enabled;                       /* c743 */
uint32_t trace_mark;                         /* c744: saved cursor (set on route error) */
uint32_t trace_last;                         /* c748: phys addr of last record */
uint32_t trace_start;                        /* c74c: phys addr of record 0 */
uint32_t trace_cursor;                       /* c750: phys addr of next record */
uint16_t trace_idx;                          /* c754: next record index */
uint8_t route_pending;                       /* c756: a deferred message is waiting */
uint8_t *route_pending_msg;                  /* c757 */
uint8_t route_cur;                           /* c759: current endpoint, 0xf = none */
union route_pair_view route_pair;            /* c75a: {a,b} per endpoint; {0xf,0xf} = unpaired */
uint8_t periph_reinit_active;                /* c77a: 1 while periph_stack_reinit runs */

/* --- DSC: descriptor pool/vtables --- */
uint16_t desc_sweep_cursor;                  /* c77b: expire-sweep position */
uint8_t desc_cache_victim_rr;                /* c77d: 0/1 round-robin eviction hint */
uint8_t b42_busy;                            /* c77e: 1 while a "cursor" wrapper runs (offsets come from desc.cursor) | bank_42 busy flag (cleared at init) */
uint8_t desc_pool_lock;                      /* c77f: nonzero = pool locked (gate fails) */

/* --- BUF: buffers, rings, chains --- */
uint8_t bufchain_scratch_buf[100];           /* c780 */
union class_rec4_view class_rec4;            /* c7e4: per-owner 4-byte record, template 5f85 */

/* --- SVC: service handles --- */
union class_rec2_view class_rec2;            /* c834: per-owner 2-byte record, template 5f83 */

/* --- DSC: descriptor pool/vtables --- */
uint16_t desc_free_low_water;                /* c85c: minimum free count seen */
uint16_t desc_free_count;                    /* c85e: free descriptors left */
struct desc_pool_table_s desc_pool_table;    /* c860: free-id ring head/tail (init 100,100) */
uint8_t desc_tag_counter;                    /* c9f2: last allocation tag | rolling tag */

/* --- PCH: protocol channels A/B --- */
uint16_t b42_reply_ptr;                      /* c9f3 */
uint8_t b42_busy2;                           /* c9f5 */
uint8_t b42_in_handler;                      /* c9f6: re-entrancy flag */
union b42_sess_view b42_sess;                /* c9f7: bank_42 session block (view struct b42_sess_t = b42_sess_cb07) */
a_rx_stash_t a_rxbuf;                        /* c9fe: hex-header stash: buf[0x15] + a_rxcount + a_can_run */
pchan_outq_t a_outq4;                        /* ca15: queue 4 outbound, deliver = thunk 45:5028 */
pchan_outq_t a_outq3;                        /* ca1a: queue 3 outbound, deliver = thunk 45:5012 */
pchan_inq_t a_dataq_in;                      /* ca1f: queue 4 inbound (raw wire bytes), evmask 0x10 */
pchan_inq_t a_cmdq_in;                       /* ca25: queue 3 inbound (opcodes f7/f8/f9), evmask 8 */
a_sess_blk_t a_session_blk;                  /* ca2b */
union pchan_a_view pchan_a;                  /* ca4d: channel A session record (drivers/pchan_state.h); close_code_a..retry_count = cb5e..cb62 */
uint8_t b_rx_state;                          /* ca53: 0 hunt / 1 data / 2 BCC / (else logs 0x1e) */
uint8_t b_rx_count;                          /* ca54: raw wire bytes accumulated (limit <=0xfd; asm: incl. escape prefixes) */
uint8_t b_esc_pending;                       /* ca55: unescape delay-line holds a byte */
uint8_t b_esc_byte;                          /* ca56 */
uint8_t b_term;                              /* ca57: terminator seen (0x17 / 0x03 / 0x04) */
uint8_t b_bcc;                               /* ca58: running XOR checksum */
uint8_t b_rx_err;                            /* ca59: frame error flag */
union bufh_view b_frame_h;                   /* ca5a: frame buffer chain being assembled */
pchan_outq_t b_outq4;                        /* ca5e: deliver = thunk 4b:5028 */
pchan_outq_t b_outq3;                        /* ca63: deliver = thunk 4b:5012 */
pchan_inq_t b_dataq_in;                      /* ca68: queue 4 inbound, evmask 4 */
pchan_inq_t b_cmdq_in;                       /* ca6e: queue 3 inbound, evmask 2 */
union b4e_hold_view b4e_hold;                /* ca74 */
union b4e_tx_pend_flag_view b4e_tx_pend_flag; /* ca7e */
union pchan_b_view pchan_b;                  /* ca88: channel B session record; tx_aux_flag/rx_state/rx_frame_count = cb9a/cb9c/cb9d */
uint16_t plink_tx_queue_record_ptr;          /* ca8e */
uint8_t plink_xfer_mode;                     /* ca90 */
uint8_t plink_abort_state;                   /* ca91 */
uint8_t plink_reset_phase;                   /* ca92 */
uint8_t plink_event_counter;                 /* ca93 */
uint8_t plink_txq_record_len;                /* ca94 */

/* --- DIA: dialling (digits, strings, parse) --- */
union sm_cba5_dial_ctx_view sm_cba5_dial_ctx; /* ca95: dial-string session context (call/dialtype.h) */
uint8_t dial_prefix_work_buf[0x18];          /* ca97: 0x18-byte prefix/number work string */
uint8_t dial_string_state;                   /* caaf: 0 idle, 1 starting, 2/3 running */
uint8_t dial_string_step;                    /* cab0: task-0x28 state 0..0x17 */

/* --- UTL: utilities --- */
uint8_t call_0d_substate;                    /* cab1: new in 2.12: step of the call-state-0x0d engine */
uint8_t ram_u8_cab2;                         /* cab2: new in 2.12: call-state-0x0d byte, cleared on entry (role unclear) */
uint8_t ram_u8_cab3;                         /* cab3: new in 2.12: call-state-0x0d byte, cleared on entry (role unclear) */
uint8_t ram_u8_cab4;                         /* cab4: new in 2.12: call-state-0x0d byte (2 while active, 0 after teardown) */
uint8_t ram_u8_cab5;                         /* cab5: new in 2.12: call-state-0x0d parameter picked by a config nibble */
uint8_t ram_u8_cab6;                         /* cab6: new in 2.12: byte cleared at boot (role unclear; next to dial_string_step) */

/* --- CRD: smartcard (ASCI0, T=0/T=1, ATR, card ops) --- */
union card_slot_ctl_ptr_view card_slot_ctl_ptr; /* cab7: current card slot control record (bank_5a) */
uint8_t card_asci0_rdr_copy;                 /* cab9 */
uint8_t card_asci0_errmask;                  /* caba: STAT0 error bits treated as a good byte (0x20 = PE for inverse conv.) */
uint8_t card_asci0_stat_copy;                /* cabb */
struct card_ctx *card_atr_ctx;               /* cabc: ATR receive context */
struct card_ctx *card_t0_ctx;                /* cabe: T=0 exchange context */
struct card_ctx *card_t1_ctx;                /* cac0: T=1 exchange context */

/* --- LRC: line record state --- */
uint8_t lrc_latch_a;                         /* cac2 */
uint8_t lrc_latch_b;                         /* cac3 */
uint8_t cardslot_active_flags[8];            /* cac4: 8 card-slot state bytes, 1 = active */
uint8_t lrec_prev_copy_a[0x10];              /* cacc */
union lrec_current_record_u lrec_prev_copy_b; /* cadc: previous line record, copy b (same layout as lrec_current_record) */
union lrec_current_record_u lrec_current_record; /* caec: current line-record (16 bytes) */

/* --- CMD: command tables --- */
uint8_t cmd_slot_d_task_group;               /* cafc */
uint16_t cmd_slot_d_result;                  /* cafd */
uint16_t cmd_slot_d_result_default;          /* caff */
uint8_t cmd_slot_c_task_group;               /* cb01 */
uint8_t pad_cb02[10];                        /* cb02: unused RAM cb02-cb0b */
uint16_t cmd_slot_c_result_cc1a;             /* cb0c */
uint16_t cmd_slot_c_result_cc1c;             /* cb0e */
uint16_t cmd_slot_c_result_cc1e;             /* cb10 */
uint8_t cmd_slot_b_task_group;               /* cb12 */
uint16_t cmd_slot_b_result_cc21;             /* cb13 */
uint16_t cmd_slot_b_result_cc23;             /* cb15 */
struct cmd_entry *cmd_cursor;                /* cb17: current command table entry */
uint8_t cmd_req_len;                         /* cb19: queued request length/aux */
uint8_t cmd_req_payload_buf[0x20];           /* cb1a: queued request payload (up to 16 bytes) */
uint8_t cmd_req_code;                        /* cb3a: queued request code */
uint8_t cmd_init_mode;                       /* cb3b: mode passed to modreg_init_all */

/* --- BMP: bitmap and bus-lock --- */
uint8_t cmd_bus_lock_bitmap[7];              /* cb3c */

/* --- APD: APDU protocol (card command layer) --- */
apdu_fn apdu_cont;                           /* cb43: pending continuation (0 = none), a function addr */
uint8_t apdu_cmd_len;                        /* cb45 */
struct apdu_cmd_buf_s apdu_cmd_buf;          /* cb46: copy of the incoming command (len in apdu_cmd_len) */
union apdu_u32_lo_u { uint32_t l; struct { uint16_t lo, hi; } w; } apdu_u32_lo; /* cb6c: /cc7d: 32-bit value stashed by slot5 handler | same 32-bit value as one store */
uint8_t pad_cb70[2];                         /* cb70: unused RAM cb70-cb71 */

/* BSSZ: zero-initialised cells, placed by SLINK right after MALLOC's (__freep/__heap_base at CB72-CB75) */
uint16_t sram_magic_cc86 = 0;                /* cb76 */
