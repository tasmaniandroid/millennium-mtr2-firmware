/* PCHAN.H -- peripheral-channel A/B sessions and frame protocol */
#ifndef PCHAN_H
#define PCHAN_H

#include "TYPES.H"
#include "PCHANQ.H"
#include "PCHANREC.H"
#include "RAMBLKS.H"
#include "PCHANST.H"

#define B4E_NSTATES 4                 /* cb98 <= 3 indexes the handler table */
#define B4E_LOGMOD  0x0b              /* event_log_post module id (event_log_post(0xb, 7, 0xc, ..)) */
#define B4E_LOG_BADSTATE 7            /* log code, len 0xc */
#define PCHAN_SESS_NONE 0x10          /* message header byte 0: no session / free id (2.11: 0x0f; svc ids are now 0..15) */

/* ROM table at bank_4e:6b2c, 4 words: 5bc0 5d59 64d5 6a62 (verified bytes) */
extern const pchan_state_fn b4e_state_tbl_pchan_state_fn[B4E_NSTATES];
#define BUFH_IS_NULL(h)   ((h).lo == 0 && (h).hi == 0)

/* ------------------------------------------------------------------------------------------
 * Event codes (inferred from the dispatch in task_main / rx_* and the ROM type table at 45:5298)
 * ------------------------------------------------------------------------------------------ */
#define PCHAN_A_EV_CMD_F7      7      /* queue-3 command opcode 0xf7                               */
#define PCHAN_A_EV_CMD_F8      8      /* queue-3 command opcode 0xf8                               */
#define PCHAN_A_EV_CMD_F9      9      /* queue-3 command opcode 0xf9                               */
#define PCHAN_A_EV_PEER_CAN   10      /* five consecutive 0x18 bytes on the wire (peer abort)       */
#define PCHAN_A_EV_NONE     0x14      /* header type with no event (ignored)                       */
/* A rx header type -> event code table at bank_45:5298 (19 entries, index = header type 0..18):
 *   type  1 -> 0x0b   3 -> 0x0c   5 -> 0x0d   6 -> 0x0e   7 -> 0x0f   8 -> 0x10   9 -> 0x11
 *   type 12 -> 0x12  14 -> 0x13   every other type -> 0x14 (none) */

#define PCHAN_B_EV_CMD_FA      5      /* queue-3 command opcode 0xfa                               */
#define PCHAN_B_EV_CMD_FB      6      /* queue-3 command opcode 0xfb                               */
#define PCHAN_B_EV_FRAME_ETB   7      /* STX..ETB BCC frame                                         */
#define PCHAN_B_EV_FRAME_ETX   8      /* STX..ETX BCC frame                                         */
#define PCHAN_B_EV_FRAME_EOT   9      /* STX..EOT BCC frame (the else-branch; see NOTES)           */
#define PCHAN_B_EV_BAD_FRAME  10      /* BCC / escape / overflow error                              */
#define PCHAN_B_EV_ENQ      0x0b
#define PCHAN_B_EV_ACK      0x0c
#define PCHAN_B_EV_NAK      0x0d
#define PCHAN_B_EV_EOT      0x0e
#define PCHAN_B_EV_NONE     0x0f

/* Channel state byte (A: cb5d, B: cb98). Closed value differs per channel. */
#define PCHAN_A_CLOSED         5
#define PCHAN_B_CLOSED         4
#define PCHAN_OPEN             0
#define PCHAN_A_LOGMOD         8
#define PCHAN_B_LOGMOD        10

/* ZMODEM framing bytes used by channel A (inferred; see NOTES.md). */
#define ZPAD   0x2a            /* '*'  */
#define ZDLE   0x18            /* CAN  */
#define ZBIN   0x41            /* 'A'  */
#define ZHEX   0x42            /* 'B'  */
#define XON    0x11
/* ZMODEM header types as the corpus uses them (index into the 45:5298 table). */
enum { ZRQINIT = 0, ZRINIT, ZSINIT, ZACK, ZFILE, ZSKIP, ZNAK, ZABORT, ZFIN, ZRPOS,
       ZDATA, ZEOF, ZFERR, ZCRC, ZCHALLENGE, ZCOMPL, ZCAN, ZFREECNT, ZCOMMAND };
/* channel B */

/* Task event groups of the current task (snapshot read by task_main) */

/* ROM templates copied by state_init */
extern const uint8_t A_STATUS_TEMPLATE[6];   /* 45:5000  05 14 13 14 13 00 */
extern const uint8_t B_STATUS_TEMPLATE[6];   /* 4b:5000  04 0f 06 0f 06 00 */

/* ROM tables / templates */
typedef uint8_t crc_row_t[2];
extern const crc_row_t crc16_table_a[256];   /* 5053: bank_45  little-endian words; CRC-16 poly 0x1021 */
extern const uint8_t a_hdr_bin_sync[4];      /* 45:5043  2a 18 41 00  ("*" ZDLE "A")                */
extern const uint8_t a_sync_hex_504f[4];     /* 45:504f  2a 2a 18 42  ("**" ZDLE "B")               */
extern const uint8_t a_hex_trailer_short[3]; /* 45:5253  0d 0a (ZACK/ZFIN)                          */
extern const uint8_t a_hex_trailer_xon[3];   /* 45:5256  0d 0a 11                                   */
extern const uint8_t a_str_rz[3];            /* 5259: bank_45  "rz" CR                                    */
typedef struct { uint8_t c[3]; } tmpl3_t;
typedef struct { uint8_t b[4]; } quad_t;
extern const uint8_t a_str_oo[2];            /* 525c: bank_45  "OO"                                       */
extern const uint8_t a_type_to_event[19];    /* 45:5298                                             */

#define B48_NSTATES 5                 /* cb5d <= 4 indexes the handler table; larger = invalid state */
#define B48_LOGMOD  9                 /* event_log_post module id used by this bank */
#define B48_LOG_BADSTATE 0x14         /* log code: "event in invalid session state", len 0xc */

/* ROM table at bank_48:7051, 5 words: 53d3 588d 5d9b 6357 6f0c (verified bytes; 2.11 6f58) */
extern const pchan_state_fn b48_sess_evt_tbl_pchan_state_fn[B48_NSTATES];

/* ---- types the modules of one bank shared (one definition each) ---- */
typedef struct { uint8_t code; uint8_t kind; uint32_t h; } b48_evt32_t;
typedef struct { uint8_t b[2]; } b48_hdr2_t;
typedef uint8_t (*b48_sfn32)(b48_evt32_t *);
typedef struct { uint8_t b[11]; } b_rx_blk_t;
struct pchan_a_params { uint8_t kind; uint16_t stash; };
struct pchan_b_params { uint8_t kind; uint16_t stash; };
typedef struct { uint8_t c[4]; } tmpl4_t;
typedef struct { uint8_t c[5]; } tmpl5_t;

/* ---- data declared by more than one module (one declaration each) ---- */
extern const pchan_inq_t a_inq_tmpl;
extern const pchan_outq_t a_outq_tmpl;
extern const a_sess_blk_t a_sess_tmpl;
extern const pchan_a_state_t a_status_tmpl;
extern const tmpl4_t a_sync_bin;
extern const tmpl4_t a_sync_bin32;
extern const tmpl4_t a_sync_hex_504b;
extern const tmpl3_t a_trl_short;
extern const tmpl3_t a_trl_xon;
extern const uint8_t b45_pad_525e[1];
extern const b4e_b6_t b4e_tmpl_5000;
extern const b4e_txp_t b4e_tmpl_5006;
extern const b4e_hold_t b4e_tmpl_5010;
extern const b_blk10_t b_blk_tmpl_5043;
extern const b_blk10_t b_blk_tmpl_504d;
extern const pchan_inq_t b_inq_tmpl;
extern const pchan_outq_t b_outq_tmpl;
extern const b_rx_blk_t b_rx_tmpl_5057;
extern const pchan_b_state_t b_status_tmpl;
extern const uint8_t pchan_a_ev_tmpl[6];
extern const b48_hdr2_t pchan_a_req_pad_init;
extern const uint8_t pchan_a_rx_stash_init[23];
extern const b48_sfn32 pchan_a_sess_evt_tbl[5];
extern const b48_hdr6_t pchan_a_sess_hdr_init;
extern const pchan_evt_t pchan_b_ev_tmpl;
extern const struct b42_sess_t pchan_mgr_sess_tmpl;
extern const pchan_close_op_t pchan_op_close_tbl[];
extern const pchan_flush_op_t pchan_op_flush_tbl[];
extern const b42_fn2_t pchan_op_open_tbl[];
extern const pchan_params_op_t pchan_op_params_tbl[];
extern const pchan_send3_op_t pchan_op_send3_tbl[];
extern const pchan_send4_op_t pchan_op_send4_tbl[];

#endif
