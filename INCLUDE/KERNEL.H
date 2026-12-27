/* KERNEL.H -- tasks, events, software timers, RTC/date and boot state */
#ifndef KERNEL_H
#define KERNEL_H

#include "TYPES.H"
#include "CONST_TA.H"

/* task_ids.h -- kernel task ids of FW 2.12 NLA1X05 (descriptor table @2a56, 0x2e tasks), derived from the ROM's task descriptor table.
 * TASK_<role> = the position of <role>'s entry in that table: the id the scheduler dispatches to <role>'s handler
 * (comment = handler). The FW 2.11 and FW 2.12 headers define the same names (a task removed in FW 2.12 is a comment there).
 * Do not edit by hand: regenerated from the descriptor table. */
#define TASK_COUNT               0x2e   /* entries of the task descriptor table (TCBs); task ids are < TASK_COUNT */
#define TASK_IDLE                0x00   /* idle task (resident 09ac/09a6, priority ff) */
#define TASK_UPTIME              0x01   /* uptime_tick_service */
#define TASK_RAM_AUDIT           0x02   /* ram_table_audit_step */
#define TASK_STARTUP             0x03   /* startup_state_handler */
#define TASK_NCC_L2              0x04   /* ncc_l2_task_step_main */
#define TASK_NCC_SESSION         0x05   /* ncc_session_task */
#define TASK_LINE_CALL           0x06   /* line_call_step */
#define TASK_DLA                 0x07   /* dla_handoff_check */
#define TASK_CALL_STATE          0x08   /* call_state_machine */
#define TASK_CALL_INPUT          0x09   /* call_input_event_loop */
#define TASK_PERIPH_MAIN         0x0a   /* periph_main_task_handler */
#define TASK_DTMF_SESS           0x0b   /* dtmf_sess_poll */
#define TASK_RELAY_SEQ_A         0x0c   /* line_relay_seq_9129_release */
#define TASK_RELAY_SEQ_B         0x0d   /* line_relay_seq_912a_engage */
#define TASK_RELAY_SEQ_C         0x0e   /* line_relay_seq_9128_release */
#define TASK_UI_CALL_SCREEN      0x0f   /* ui_call_screen_main_handler */
#define TASK_MENU                0x10   /* menu_task_handler */
#define TASK_CRAFT_TEST          0x11   /* craft_co_answer_test_task */
#define TASK_UI                  0x12   /* ui_task_handler */
#define TASK_PERIPH_UI           0x13   /* periph_ui_event_handler_task14 */
#define TASK_TERMINAL_STATUS     0x14   /* terminal_status_commit */
#define TASK_SWIPE               0x15   /* swipe_state_idle */
#define TASK_DTMF_EVENT          0x16   /* dtmf_event_handler */
#define TASK_CALL_TONE           0x17   /* call_tone_step_event_handler */
#define TASK_UI_INPUT            0x18   /* ui_input_event_handler_large */
#define TASK_UI_CALL_EVENT       0x19   /* ui_call_screen_event_hdlr */
#define TASK_PERIPH_POLL         0x1a   /* periph_poll_main_handler */
#define TASK_CALL_UI_EVENTS      0x1b   /* call_ui_events_disp_substate */
#define TASK_UI_CALL_INPUT       0x1c   /* ui_call_screen_input_hdlr */
#define TASK_RATE_MSG            0x1d   /* rate_msg_display_handler_large */
#define TASK_CALL_INPUT_FLAGS    0x1e   /* call_state_input_flags_dispatch */
#define TASK_CARD_MSG            0x1f   /* card_msg_task */
#define TASK_PERIPH_CMD_RESULT   0x20   /* peripheral_cmd_result_handler */
#define TASK_CARD_SLOT1          0x21   /* card_slot1_event_handler */
#define TASK_CARD_OP             0x22   /* card_op_return_zero */
#define TASK_CARD_SLOT2          0x23   /* card_slot2_event_handler */
#define TASK_CALL_STATE_EVENT    0x24   /* call_state_event_handler_large */
#define TASK_CARD_ASYNC_SESS     0x25   /* card_async_sess_event_hdlr */
#define TASK_DIALSTR             0x26   /* dialstr_state_machine */
/* TASK_PCHAN_B_EVENT: removed in FW 2.12 (pchan_b_event_hdlr; 2.11 id 0x29) */
/* TASK_B03_STUB_A: removed in FW 2.12 (bank03_stub_ret0_600a; 2.11 id 0x2a) */
/* TASK_B03_STUB_B: removed in FW 2.12 (bank03_stub_ret0_705d; 2.11 id 0x2b) */
/* TASK_B03_STUB_C: removed in FW 2.12 (bank03_stub_ret0_706b; 2.11 id 0x2c) */
#define TASK_CDR_SUMMARY         0x27   /* cdr_summary_event_handler */
#define TASK_CARDSLOT            0x28   /* cardslot_event_handler */
#define TASK_PCHAN_MGR           0x29   /* pchan_mgr_stub_ret0 */
#define TASK_DESC_POOL           0x2a   /* desc_pool_expire_sweep */
#define TASK_PCHAN_A             0x2b   /* pchan_a_task_main */
#define TASK_UART1               0x2c   /* uart1_event_handler */
#define TASK_PCHAN_B             0x2d   /* pchan_b_task_main */
/* ram_addr.h -- RAM cell addresses of FW 2.12 (NLA1X05) as integer constants, derived from the RAM map (globals_ram.h).
 * RA_<cell> = the address the linker gives <cell>; use it where the C source needs the address as a CONSTANT
 * (SC180 codegen of a symbol address differs). Generated from the RAM map; never edit by hand. */
#define RA_alarm_log_far_count                  0xeb3cu
#define RA_alarm_log_far_crc                    0xeb3du
#define RA_alarm_log_far_recs                   0xea40u
#define RA_alarm_log_far_status                 0xeb3au
#define RA_alarm_log_far_wr_idx                 0xeb3bu
#define RA_apdu_cont                            0xcb43u
#define RA_aux_dev_dtmf_buf_a                   0x90a5u
#define RA_aux_dev_dtmf_buf_b                   0x90bdu
#define RA_aux_dev_dtmf_buf_c                   0x90d5u
#define RA_aux_dev_dtmf_buf_d                   0x90edu
#define RA_b42_sess                             0xc9f7u
#define RA_bufchain_scratch_buf                 0xc780u
#define RA_call_card_digits_out                 0x940eu
#define RA_call_class_a                         0x933bu
#define RA_call_flags_9466                      0x9366u
#define RA_call_flags_a                         0x9363u
#define RA_call_input_ringbuf                   0x919fu
#define RA_call_mode_sel_code                   0x932eu
#define RA_call_record_snapshot_buf             0xb49bu
#define RA_call_route_hdr                       0x9343u
#define RA_call_stats_record_buf                0xb2afu
#define RA_call_type_gate_flag                  0xa511u
#define RA_card_digits                          0x943au
#define RA_card_op_status_slot                  0x8bf9u
#define RA_card_swipe_field_buf                 0x9426u
#define RA_cardslot_tmr_rtc_field               0xb5a9u
#define RA_carrier_code_nibbles                 0x9326u
#define RA_cdr_list_ring                        0x9a10u
#define RA_cdr_open_record_buf                  0xb301u
#define RA_coin_uart_soft_state                 0x8f02u
#define RA_craft_ncc_num1_head                  0xb218u
#define RA_craft_ncc_num2_head                  0xb222u
#define RA_desc_pool_nodes                      0x87d0u
#define RA_dial_class_entry_buf                 0x9272u
#define RA_dial_digit_buf                       0x9386u
#define RA_dial_digit_save_buf                  0x93c2u
#define RA_dial_session_string_buf              0x9124u
#define RA_dl_block_check                       0x8003u
#define RA_dl_schedule_timer_arg                0xbeb1u
#define RA_dl_status_block                      0x8005u
#define RA_line_records                         0xaa6du
#define RA_ncc_alarm_queue                      0x9a58u
#define RA_ncc_maint_queue                      0x9a70u
#define RA_ncc_record_b40a_base                 0xb37au
#define RA_ncc_slot_table                       0x9890u
#define RA_ncc_slots_8124                       0x8124u
#define RA_nvram_time_window_ref                0xbf49u
#define RA_periph_crc16_result                  0xb378u
#define RA_provision_table_checksum             0x86a4u
#define RA_ram_u8_8939                          0x8939u
#define RA_ram_u8_92c2                          0x91c3u
#define RA_ram_u8_98e2                          0x98e2u
#define RA_rate_elt_cur                         0x979du
#define RA_ring_big_buf                         0x9ab8u
#define RA_ring_index_image_far                 0xaba8u
#define RA_ring_rec_index_image                 0x9a88u
#define RA_ring_rec_pending_class25             0x9a40u
#define RA_ring_rec_pending_class38             0x9a28u
#define RA_route_entry_pool                     0xa523u
#define RA_rtc_date_time_bytes                  0xbeabu
#define RA_speech_port40_latch_lo               0x9075u
#define RA_startup_rec_b2db_buf                 0xb24bu
#define RA_swipe_sample_buf                     0x94afu
#define RA_table_entry_scratch_20               0x9822u
#define RA_tariff_blk1                          0x976du
#define RA_tariff_ctx                           0x97d7u
#define RA_task_table                           0xba5au
#define RA_timer_now                            0xbeb5u
#define RA_timer_now_adjust                     0x8f5du
#define RA_timer_table_base                     0xb979u
#define RA_tx_ptr                               0xc0f1u
#define RA_uart1_buf_base_ptr                   0xbfa4u

/* alarm log in far memory (physical base phys_ram_base_arr[7]): 50 records of 5 bytes (event index + RTC epoch) at the
 * far offset alarm_log_far_recs (a link-time symbol, not near RAM), then the alarm status byte, the write index, the record
 * count and a CRC-16 over status/index/count + records */
#define ALARM_LOG_SEL        7
#define ALARM_LOG_MAX        50
#define ALARM_LOG_STATUS     RA_alarm_log_far_status
#define ALARM_LOG_WR_IDX     RA_alarm_log_far_wr_idx
#define ALARM_LOG_COUNT      RA_alarm_log_far_count
#define ALARM_LOG_CRC        RA_alarm_log_far_crc
struct alarm_rec { uint8_t ev; uint32_t time; };
extern uint8_t alarm_log_far_recs[];       /* far offset ea40 in RAM window 7 */
#define ALARM_LOG_RECS       RA_alarm_log_far_recs
#define ALARM_REC_FAR(i)     ((uint32_t)(uint16_t)((uint16_t)(i) * 5 + ALARM_LOG_RECS) + phys_ram_base_arr[ALARM_LOG_SEL])

extern uint32_t phys_ram_base_arr[];         /* 01a9: 32-bit physical bases ([0] = near RAM, [7] = event/alarm store) */
#define NEAR(p) ((uint32_t)(uint16_t)(uintptr_t)(p) + phys_ram_base_arr[0])
extern const uint8_t digit_tab_00e6[];       /* 00e6 "0123456789ABCDEF" */

/* constants moved from boot.c for the allocator extractor */
#define BSF_STAGE34_DONE   0x40
#define BSF_RESET_HANDLED  0x80
#define BSF_STAGE_MASK     0x3c
#define BSF_NOSTART_MASK   0x4a
#define BSF_JUMP_MASK      0xac
#define CRAFT_TASK_ID      TASK_MENU /* task signalled with the smartcard-check verdict (menu task: 2.11 0x11, 2.12 0x10) */
#define CARD_MSG_TASK_ID TASK_CARD_MSG /* task id of card_msg_task (2.11 0x21, 2.12 0x1f; labels/task-ids.tsv) */

/* ---- ROM handler bodies installed into the slots (bank_00 resident code, hand asm) ---- */

/* ---- ROM constants ---- */
#define SECS_PER_DAY   86400UL            /* u32 at ROM 246d (80 51 01 00) */
#define TASK_PERIPH TASK_PERIPH_POLL   /* keypad / peripheral poll task (2.11 0x1b, 2.12 0x1a) */
#define PCHAN_A_TASK        TASK_PCHAN_A   /* 2.11 0x33, 2.12 0x2b */
#define PCHAN_B_TASK        TASK_PCHAN_B   /* 2.11 0x35, 2.12 0x2d */

/* ---- types the modules of one bank shared (one definition each) ---- */
typedef struct { uint8_t a, b; } m54_pr;
typedef struct { uint8_t b[2]; } m54_s2;
typedef struct { uint8_t b0, b1, rd, wr; } ring_hdr_b03;
struct cstat { uint8_t h; uint8_t a[24], b[24], c[24], d[24]; uint16_t e[9]; };
struct ctl_flag { uint8_t v; };
struct flagbyte { uint8_t b; };
struct nvh { uint16_t w0; uint16_t w2; uint8_t type; uint8_t b5; };
struct nvh7 { uint16_t w0; uint16_t w2; uint8_t type; uint16_t len; };
struct opc_rec { uint8_t cls; uint8_t b1; uint16_t size; uint16_t dst; uint16_t len; uint16_t src; };
struct periph_frame { uint8_t src; uint8_t dst; uint8_t type; uint16_t len; uint8_t data[1]; };
struct tcdr_rec_65c6 { uint8_t id; uint8_t flags; uint8_t called[10]; uint8_t carrier; union { uint8_t b[10]; uint16_t w; } card; uint32_t call_count; uint32_t cost1; uint16_t seq; uint8_t ts[6]; uint8_t dur[3]; uint8_t ctype; uint8_t pad[8]; uint8_t flags2; uint8_t tail[2]; };
struct tent_t { uint8_t pad[7]; int32_t dl; };
struct w72_date { uint16_t year; uint8_t f[5]; };
struct w72_hdr { uint8_t tag; uint8_t b1; uint8_t len; uint8_t b3; };

/* ---- data declared by more than one module (one declaration each) ---- */
extern const char alarm_clear_text[4][20];
extern const char alarm_event_names[4][39][20];
extern const char alarm_last_title[4][20];
extern const char alarm_list_prompt[4][20];
extern const uint8_t b63_pad_5239[256];
extern const uint8_t call_0d_param_tbl[16];
extern const uint8_t frm_init[0x20];

#endif
