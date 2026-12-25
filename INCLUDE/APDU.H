/* APDU.H -- APDU command layer and command tables */
#ifndef APDU_H
#define APDU_H

#include "TYPES.H"
#include "APDUFN.H"

/* constants moved from apdu.c for the allocator extractor */
#define APDU_ENTRY_STRIDE 0x0F
#define APDU_TABLE_LAST   (&apdu_proto_table[0])      /* one-entry table: entry 0 is the last */

/* Session handler cells: ROM words holding far-call stubs. apdu_cur_ctx (cc77) points at one.
 *   0x323C -> stub 0x3304 -> apdu_session_proc_b     0x323E -> stub 0x32FE -> apdu_session_proc_a
 *   0x3240 -> stub 0x32F8 -> apdu_session_clear_ctx  0x3242 -> stub 0x32F2 -> apdu_session_slot9_finish */
#define CELL_PROC_B   ((const uint16_t *)0x323C)
#define CELL_PROC_A   ((const uint16_t *)0x323E)
#define CELL_SLOT9    ((const uint16_t *)0x3242)
/* op codes accepted by the state machine (the table slots pass them) */
#define SESS_OP_NONE   0
#define SESS_OP_BEGIN  1   /* table cmd slot  (step_1): read+verify run, proc_b */
#define SESS_OP_END    2   /* table slotb     (step_2): end session / clear ctx */
#define SESS_OP_VERIFY 3   /* via slot5 -> start_u32_check: proc_a */
#define SESS_OP_SLOT9  4   /* table slot9     (step_4) */

/* ---- status / result codes (16-bit, returned in HL) ------------------------------------- */
/* handler results (what a table handler returns to the walker) */
#define HR_DONE         0x9000u  /* handled, finished                                           */
#define HR_PENDING      0x90FFu  /* accepted, will complete later via the slotN_complete hook   */
/* walker/dispatcher results (consumed by the bank_75 command queue) */
#define DR_DONE         0xA001u  /* command finished OK                                         */
#define DR_FAILED       0xA002u  /* command finished, no handler accepted / handler failed      */
#define DR_PENDING      0xA100u  /* handler pending, continuation armed in apdu_cont            */
#define DR_NO_HANDLER   0xA00Au  /* protocol table exhausted without a taker                    */
/* session-layer (op) results */
#define SS_PENDING      0x90FFu  /* same value as HR_PENDING: operation deferred / in progress  */
#define SS_OK           0x9000u
#define SS_BUSY         0x930Au  /* a session already owns the context (cc77 != 0) or tx failed*/
/* internal step codes of the card-command state machine (never leave the module) */
#define ST_TX_OK        0xFF00u  /* periph_msg_transmit accepted the frame                      */
#define ST_BAD_ARG      0xFF03u  /* forward_to_ctx default / ff03 stubs                         */
#define ST_SEND         0xFF04u  /* a command frame is staged in the caller's buffer: send it   */
#define ST_DONE         0xFF08u  /* session finished, nothing more to send                      */
#define ST_A_REPLY      0xFF80u  /* template A (read) reply stored in session ctx               */
#define ST_B_DONE       0xFF81u  /* template B exchange finished (next: template A)             */
#define ST_C_DONE       0xFF82u  /* template C exchange finished (next: template B / A)         */
#define ST_D7_NONE      0xFF83u  /* far6f template: no index left to send                       */
#define SW_INS_UNSUPP   0x6D00u  /* "instruction not supported" -- reply to peer-originated cmds*/
#define SW_FW_NOMATCH   0x9500u  /* firmware-specific (not ISO): ctx/record check failed        */
#define SW_FW_MISMATCH  0x9506u  /* firmware-specific: security data did not verify             */

/* ---- frame layout shared with the peripheral message bus (periph_msg_*) ------------------- */
typedef struct apdu_frame {
    uint8_t  type;      /* +0  frame type/id (08 in the staged templates; dispatch also reads +2)*/
    uint8_t  dest;      /* +1  0x0C = destination endpoint (periph_reply_alloc(0x0C))          */
    uint8_t  kind;      /* +2  frame kind; 0/2 = peer command, 3 = invalid, else reply         */
    uint16_t len;       /* +3  LE payload length INCLUDING the trailing 2-byte SW on replies    */
    uint8_t  payload[1];/* +5  APDU (CLA INS P1 P2 Lc ...) out, or data+SW1 SW2 on replies     */
} apdu_frame_t;
typedef struct tpl7_s  { uint8_t b[7];  } tpl7_t;
typedef struct tpl10_s { uint8_t b[10]; } tpl10_t;
typedef struct tpl11_s { uint8_t b[11]; } tpl11_t;
typedef struct tpl16_s { uint8_t b[16]; } tpl16_t;

/* apdu_proto_entry_t: defined in apdufn.h (type-only) */

/* 16-byte status/response record built by apdu_resp_status_build */
typedef struct apdu_status_rec {
    uint8_t  valid;       /* +0  0 = empty record (kind 8), 1 = populated                     */
    uint8_t  kind;        /* +1  status kind (kind 9 = "repeat the last kind", cached at 882b) */
    uint8_t  ctx10[10];   /* +2  10 bytes produced by card_record_build_bcd_9x (6f:5e1e)       */
    uint32_t value;       /* +12 result of card_value_decode_times (6f:5df5) on the ctx   */
} apdu_status_rec_t;
extern const apdu_proto_entry_t apdu_proto_table[]; /* 5000: bank_78, one entry (class 2)      */
extern const uint8_t      apdu_tpl_a[10];        /* 5818: 08 0C 00 05 00 | 80 D4 00 00 0D                */
extern const uint8_t      apdu_tpl_d7[11];       /* 5822: 08 0C 00 06 00 | 80 D7 00 00 01 01             */
extern const uint8_t      apdu_tpl_b[16];        /* 582D: 08 0C 00 0B 00 | 80 D5 00 08 05 | 5 data + 05  */
extern const uint8_t      apdu_tpl_c[16];        /* 583D: 08 0C 00 0B 00 | 80 D6 00 08 05 | 5 data + 05  */
extern const uint8_t      apdu_tpl[7];      /* 500F: FF 0C 01 02 00 00 6D (reply: SW 6D00)           */

/* result codes returned by command-table handlers / consumed by the queue (same as card/apdu_env.h) */
#define DR_BAD_STATUS_LO 0xA003u  /* 0xA003..0xA00A: walker treats these as "advance to next entry" */
#define DR_BAD_STATUS_HI 0xA00Au
#define DR_OK0           0xA000u  /* handler finished, state bit clear */
typedef struct cmd_entry {
    apdu_fn  h_walk;      /* +0x00 walker handler, called with cc4b (cmd_table_walk_dispatch) */
    apdu_fn  h_queue;     /* +0x02 queue-dispatch handler (cmd_queue_dispatch_entry), 0 = inactive */
    apdu_fn  h_call4;     /* +0x04 handler for cmd_entry_call_handler_4 */
    apdu_fn  h_mode1;     /* +0x06 handler run by cmd_table_step_by_mode(1) with a 16-byte zeroed buffer */
    apdu_fn  h_call8;     /* +0x08 handler for cmd_entry_call_handler_8 */
    apdu_fn  h_cursor;    /* +0x0a handler run by cmd_cursor_reset_and_update (62e0 path) */
    uint8_t  unk_0c[0x0c]; /* +0x0c..0x17 unresolved */
    uint16_t h_event;     /* +0x18 handler used by cmd_bus_lock_dispatch_hdlr */
} cmd_entry_t;
#define CMD_ENTRY_SIZE 0x1a

extern cmd_entry_t cmd_table[];          /* bank_75:59f6 (ROM) */

/* ---- types the modules of one bank shared (one definition each) ---- */
struct card_req_buf { uint8_t b0; uint8_t b1; uint16_t len; uint8_t data[1]; };
struct q5a_hdr { uint8_t b0, b1, b2, b3, b4[2]; };
struct q5a_se { uint8_t f; uint16_t a; uint16_t b; };



#endif
