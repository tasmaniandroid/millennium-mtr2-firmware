/* task_ids.h -- kernel task ids of FW 2.12 NLA1X05 (descriptor table @2a56, 0x2e tasks), derived from the ROM's task descriptor table.
 * TASK_<role> = the position of <role>'s entry in that table: the id the scheduler dispatches to <role>'s handler
 * (comment = handler). The FW 2.11 and FW 2.12 headers define the same names (a task removed in FW 2.12 is a comment there).
 * Do not edit by hand: regenerated from the descriptor table. */
#ifndef TASK_IDS_H
#define TASK_IDS_H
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
#endif
