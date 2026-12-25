/* NCC.H -- NCC data link, UART1/ASCI1 driver, record queues */
#ifndef NCC_H
#define NCC_H

#include "TYPES.H"

/* ---- ncc record-descriptor tables (ROM, resident region) ---- */
extern const uint8_t  ncc_rec_tab_a[];       /* 275b: 10-byte records, first byte = record id               */
extern const uint8_t *ncc_rec_tab_a_end;     /* word at 29aa: end pointer of the table at 275b              */
extern const uint8_t  ncc_rec_tab_b[];       /* 2691: 10-byte records                                       */
extern const uint16_t ncc_rec_tab_b_count;   /* word at 2759: number of records in tab_b                    */

/* ---- CRC table: 256 x 16-bit (lo, hi) entries, CRC-16/ARC, bank_03:5344 ---- */
extern const uint8_t  crc16_tab_5344[512];

/* --- Wire frame -----------------------------------------------------------------------------
 *   02 START | FLAGS | PKTLEN | DATA... | CRC16/ARC(lo,hi) | 03 END
 *   PKTLEN  = datalen + 5
 *   CRC     = CRC-16/ARC (poly 0xA001, init 0) over START+FLAGS+LEN+DATA
 *   DATA    = (data frame) 5-byte packed-BCD terminal id + records [id][body]...;
 *             (control frame) empty -- a bare ACK/NACK
 */
#define FRAME_START     0x02
#define FRAME_END       0x03

/* FLAGS byte */
#define FLAG_SEQ_MASK   0x03    /* bits1:0  tx sequence number (mod 4)                            */
#define FLAG_RETRY      0x04    /* this frame is a retransmission                                 */
#define FLAG_ACK        0x08    /* set = ACK, clear = NACK                                        */
#define FLAG_CTRL_MASK  0x38    /* non-data (control/ACK) class bits; 0 => data frame             */
#define FLAG_DISCONNECT 0x20

/* Parser state (ncc_rx_state @ ram:8121); the high bit marks a terminal state. */
enum ncc_rx_state {
    RX_IDLE  = 0x00,  /* waiting for START                       */
    RX_FLAGS = 0x01,  /* next byte = FLAGS                       */
    RX_LEN   = 0x02,  /* next byte = PKTLEN                      */
    RX_DATA  = 0x03,  /* collecting DATA                         */
    RX_CRC1  = 0x04,  /* CRC low byte                            */
    RX_CRC2  = 0x05,  /* CRC high byte                           */
    RX_END   = 0x06,  /* expect END + validate id/CRC           */
    RX_ERR   = 0x80,  /* drop frame silently (framing/parity)   */
    RX_NACK  = 0x81   /* reject frame -> send NACK (rx_error_code)*/
};

/* L2 status byte (ncc_l2_status @ ram:8656) -- pending-action bits. */
#define L2S_RX_OK       0x01    /* a received frame is in-sequence -> ACK it                       */
#define L2S_RX_BAD      0x02    /* a received frame is bad/out-of-window -> NACK it                */
#define L2S_DISCONNECT  0x04
#define L2S_TX_ACKED    0x10    /* a sent frame was ACKed -> tx window advanced                    */
#define L2S_TX_DATA     0x20    /* outgoing data is queued                                        */
#define L2S_RX_BUSY     0x80

/* L2 flags byte (ncc_l2_flags @ ram:8655) -- mirrors the task-5 event word. */
#define L2F_LINK_UP     0x01
#define L2F_DISCONNECTG 0x08    /* disconnect in progress                                         */
#define L2F_TX_INFLIGHT 0x10
#define L2F_CONNECTED   0x20    /* just connected                                                 */
#define L2F_ACK_RX      0x40    /* an ACK/control frame arrived                                   */
#define L2F_FRAME_RDY   0x80    /* a complete rx frame is ready                                   */
extern int16_t *ncc_rx_buf_ptr;
extern uint8_t *ncc_rx_frame_ptr_acked;
extern uint8_t  ncc_terminal_id_bcd;   /* +id[1..4] follow in RAM */

/* -- L2 state (bank_1e) -- */
extern uint8_t ncc_rx_retry_cnt;
extern uint8_t ncc_tx_retry_cnt;

/* -- tx frame assembly -- */
extern uint8_t  ncc_tx_ctrl_class;

/* -- record dispatch (-> bank_21 provisioning) -- */
extern uint16_t ncc_rx_record_left;
extern uint8_t *ncc_rx_desc;
extern uint16_t ncc_rx_desc_len;

/* ---- data declared by more than one module (one declaration each) ---- */
extern const uint8_t b03_pad_5544[2];
extern const uint16_t crc16_arc_tbl[256];



#endif
