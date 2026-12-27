; taskidsa.h -- the TASK_<role> kernel task ids of FW 2.12 NLA1X05 (descriptor table @2a56, 0x2e tasks) as SASM equates, derived from the ROM's task descriptor table
; (hand asm: .include "taskidsa.h"; repeated equates are accepted by SASM). Do not edit by hand: regenerated from the descriptor table.
TASK_COUNT               equ 02eh   ; entries of the task descriptor table (TCBs); task ids are < TASK_COUNT
TASK_IDLE                equ 000h   ; idle task (resident 09ac/09a6, priority ff)
TASK_UPTIME              equ 001h   ; uptime_tick_service
TASK_RAM_AUDIT           equ 002h   ; ram_table_audit_step
TASK_STARTUP             equ 003h   ; startup_state_handler
TASK_NCC_L2              equ 004h   ; ncc_l2_task_step_main
TASK_NCC_SESSION         equ 005h   ; ncc_session_task
TASK_LINE_CALL           equ 006h   ; line_call_step
TASK_DLA                 equ 007h   ; dla_handoff_check
TASK_CALL_STATE          equ 008h   ; call_state_machine
TASK_CALL_INPUT          equ 009h   ; call_input_event_loop
TASK_PERIPH_MAIN         equ 00ah   ; periph_main_task_handler
TASK_DTMF_SESS           equ 00bh   ; dtmf_sess_poll
TASK_RELAY_SEQ_A         equ 00ch   ; line_relay_seq_9129_release
TASK_RELAY_SEQ_B         equ 00dh   ; line_relay_seq_912a_engage
TASK_RELAY_SEQ_C         equ 00eh   ; line_relay_seq_9128_release
TASK_UI_CALL_SCREEN      equ 00fh   ; ui_call_screen_main_handler
TASK_MENU                equ 010h   ; menu_task_handler
TASK_CRAFT_TEST          equ 011h   ; craft_co_answer_test_task
TASK_UI                  equ 012h   ; ui_task_handler
TASK_PERIPH_UI           equ 013h   ; periph_ui_event_handler_task14
TASK_TERMINAL_STATUS     equ 014h   ; terminal_status_commit
TASK_SWIPE               equ 015h   ; swipe_state_idle
TASK_DTMF_EVENT          equ 016h   ; dtmf_event_handler
TASK_CALL_TONE           equ 017h   ; call_tone_step_event_handler
TASK_UI_INPUT            equ 018h   ; ui_input_event_handler_large
TASK_UI_CALL_EVENT       equ 019h   ; ui_call_screen_event_hdlr
TASK_PERIPH_POLL         equ 01ah   ; periph_poll_main_handler
TASK_CALL_UI_EVENTS      equ 01bh   ; call_ui_events_disp_substate
TASK_UI_CALL_INPUT       equ 01ch   ; ui_call_screen_input_hdlr
TASK_RATE_MSG            equ 01dh   ; rate_msg_display_handler_large
TASK_CALL_INPUT_FLAGS    equ 01eh   ; call_state_input_flags_dispatch
TASK_CARD_MSG            equ 01fh   ; card_msg_task
TASK_PERIPH_CMD_RESULT   equ 020h   ; peripheral_cmd_result_handler
TASK_CARD_SLOT1          equ 021h   ; card_slot1_event_handler
TASK_CARD_OP             equ 022h   ; card_op_return_zero
TASK_CARD_SLOT2          equ 023h   ; card_slot2_event_handler
TASK_CALL_STATE_EVENT    equ 024h   ; call_state_event_handler_large
TASK_CARD_ASYNC_SESS     equ 025h   ; card_async_sess_event_hdlr
TASK_DIALSTR             equ 026h   ; dialstr_state_machine
; TASK_PCHAN_B_EVENT: removed in FW 2.12 (pchan_b_event_hdlr)
; TASK_B03_STUB_A: removed in FW 2.12 (bank03_stub_ret0_600a)
; TASK_B03_STUB_B: removed in FW 2.12 (bank03_stub_ret0_705d)
; TASK_B03_STUB_C: removed in FW 2.12 (bank03_stub_ret0_706b)
TASK_CDR_SUMMARY         equ 027h   ; cdr_summary_event_handler
TASK_CARDSLOT            equ 028h   ; cardslot_event_handler
TASK_PCHAN_MGR           equ 029h   ; pchan_mgr_stub_ret0
TASK_DESC_POOL           equ 02ah   ; desc_pool_expire_sweep
TASK_PCHAN_A             equ 02bh   ; pchan_a_task_main
TASK_UART1               equ 02ch   ; uart1_event_handler
TASK_PCHAN_B             equ 02dh   ; pchan_b_task_main
