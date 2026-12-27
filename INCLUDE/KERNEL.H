/* KERNEL.H -- tasks, events, software timers, RTC/date and boot state */
#ifndef KERNEL_H
#define KERNEL_H

#include "TYPES.H"
#include "CONST_TA.H"

/* task_ids.h -- kernel task ids of FW 2.11 NKA1X02 (descriptor table @29ac, 0x36 slots), derived from the ROM's task descriptor table.
 * TASK_<role> = the position of <role>'s entry in that table: the id the scheduler dispatches to <role>'s handler
 * (comment = handler). The FW 2.11 and FW 2.12 headers define the same names (a task removed in FW 2.12 is a comment there).
 * Do not edit by hand: regenerated from the descriptor table. */
#define TASK_COUNT               0x36   /* entries of the task descriptor table (TCBs); task ids are < TASK_COUNT */
#define TASK_IDLE                0x00   /* idle task (resident 09ac/09a6, priority ff) */
#define TASK_UPTIME              0x01   /* uptime_tick_service */
#define TASK_RAM_AUDIT           0x02   /* ram_table_audit_step */
#define TASK_STARTUP             0x03   /* startup_state_handler */
#define TASK_NCC_L2              0x05   /* ncc_l2_task_step_main */
#define TASK_NCC_SESSION         0x06   /* ncc_session_task */
#define TASK_LINE_CALL           0x07   /* line_call_step */
#define TASK_DLA                 0x08   /* dla_handoff_check */
#define TASK_CALL_STATE          0x09   /* call_state_machine */
#define TASK_CALL_INPUT          0x0a   /* call_input_event_loop */
#define TASK_PERIPH_MAIN         0x0b   /* periph_main_task_handler */
#define TASK_DTMF_SESS           0x0c   /* dtmf_sess_poll */
#define TASK_RELAY_SEQ_A         0x0d   /* line_relay_seq_9129_release */
#define TASK_RELAY_SEQ_B         0x0e   /* line_relay_seq_912a_engage */
#define TASK_RELAY_SEQ_C         0x0f   /* line_relay_seq_9128_release */
#define TASK_UI_CALL_SCREEN      0x10   /* ui_call_screen_main_handler */
#define TASK_MENU                0x11   /* menu_task_handler */
#define TASK_CRAFT_TEST          0x12   /* craft_co_answer_test_task */
#define TASK_UI                  0x13   /* ui_task_handler */
#define TASK_PERIPH_UI           0x14   /* periph_ui_event_handler_task14 */
#define TASK_TERMINAL_STATUS     0x15   /* terminal_status_commit */
#define TASK_SWIPE               0x16   /* swipe_state_idle */
#define TASK_DTMF_EVENT          0x17   /* dtmf_event_handler */
#define TASK_CALL_TONE           0x18   /* call_tone_step_event_handler */
#define TASK_UI_INPUT            0x19   /* ui_input_event_handler_large */
#define TASK_UI_CALL_EVENT       0x1a   /* ui_call_screen_event_hdlr */
#define TASK_PERIPH_POLL         0x1b   /* periph_poll_main_handler */
#define TASK_CALL_UI_EVENTS      0x1c   /* call_ui_events_disp_substate */
#define TASK_UI_CALL_INPUT       0x1e   /* ui_call_screen_input_hdlr */
#define TASK_RATE_MSG            0x1f   /* rate_msg_display_handler_large */
#define TASK_CALL_INPUT_FLAGS    0x20   /* call_state_input_flags_dispatch */
#define TASK_CARD_MSG            0x21   /* card_msg_task */
#define TASK_PERIPH_CMD_RESULT   0x22   /* peripheral_cmd_result_handler */
#define TASK_CARD_SLOT1          0x23   /* card_slot1_event_handler */
#define TASK_CARD_OP             0x24   /* card_op_return_zero */
#define TASK_CARD_SLOT2          0x25   /* card_slot2_event_handler */
#define TASK_CALL_STATE_EVENT    0x26   /* call_state_event_handler_large */
#define TASK_CARD_ASYNC_SESS     0x27   /* card_async_sess_event_hdlr */
#define TASK_DIALSTR             0x28   /* dialstr_state_machine */
#define TASK_PCHAN_B_EVENT       0x29   /* pchan_b_event_hdlr */
#define TASK_B03_STUB_A          0x2a   /* bank03_stub_ret0_600a */
#define TASK_B03_STUB_B          0x2b   /* bank03_stub_ret0_705d */
#define TASK_B03_STUB_C          0x2c   /* bank03_stub_ret0_706b */
#define TASK_CDR_SUMMARY         0x2e   /* cdr_summary_event_handler */
#define TASK_CARDSLOT            0x30   /* cardslot_event_handler */
#define TASK_PCHAN_MGR           0x31   /* pchan_mgr_stub_ret0 */
#define TASK_DESC_POOL           0x32   /* desc_pool_expire_sweep */
#define TASK_PCHAN_A             0x33   /* pchan_a_task_main */
#define TASK_UART1               0x34   /* uart1_event_handler */
#define TASK_PCHAN_B             0x35   /* pchan_b_task_main */

/* constants moved from boot.c for the allocator extractor */
#define BSF_STAGE34_DONE   0x40
#define BSF_RESET_HANDLED  0x80
#define BSF_STAGE_MASK     0x3c
#define BSF_NOSTART_MASK   0x4a
#define BSF_JUMP_MASK      0xac
#define CRAFT_TASK_ID      TASK_MENU /* task signalled with the smartcard-check verdict (menu task: 2.11 0x11) */
#define CARD_MSG_TASK_ID TASK_CARD_MSG /* task id of card_msg_task (2.11 0x21; labels/task-ids.tsv) */

/* ---- ROM handler bodies installed into the slots (bank_00 resident code, hand asm) ---- */

/* ---- ROM constants ---- */
#define SECS_PER_DAY   86400UL            /* u32 at ROM 246d (80 51 01 00) */
#define TASK_PERIPH TASK_PERIPH_POLL   /* keypad / peripheral poll task (2.11 0x1b) */
#define PCHAN_A_TASK        TASK_PCHAN_A   /* 2.11 0x33 */
#define PCHAN_B_TASK        TASK_PCHAN_B   /* 2.11 0x35 */

/* ---- types the modules of one bank shared (one definition each) ---- */
typedef struct { uint8_t b0, b1, rd, wr; } ring_hdr_b03;
struct ent { uint8_t state; };
struct flagbyte { uint8_t b; };
struct lcfg { uint8_t b0, b1, b2, b3; };
struct msg_reply_c72 { uint8_t pad[3]; uint16_t len; uint8_t data[1]; };
struct nvh { uint16_t w0; uint16_t w2; uint8_t type; uint8_t b5; };
struct nvh7 { uint16_t w0; uint16_t w2; uint8_t type; uint16_t len; };
struct opc_rec { uint8_t cls; uint8_t b1; uint16_t size; uint16_t dst; uint16_t len; uint16_t src; };
struct rng_ent { uint16_t w0, w1, w2; };
struct w72_date { uint16_t year; uint8_t f[5]; };
struct w72_hdr { uint8_t tag; uint8_t b1; uint16_t w; };

/* ---- data declared by more than one module (one declaration each) ---- */
extern const uint8_t b63_pad_5239[256];
extern const uint16_t crc16_ccitt_kermit_tbl[256];
extern const uint8_t frm_init[0x20];
extern struct lcfg line_cfg[];

/* ---- functions: one prototype each, as defined ---- */
uint16_t card_write_region_start_b6c(uint16_t addr, uint8_t n, const uint8_t *data, uint8_t *reply_data);
uint32_t strtoul(uint8_t *s, uint16_t b, uint16_t c);
void uart1_idle_handlers_on_reset(void);

#endif
