/* UI.H -- display, keypad, message queue, call UI */
#ifndef UI_H
#define UI_H

#include "TYPES.H"

/* ---- vfd glyph table (ROM) ---- */
extern const uint8_t  vfd_glyph_tab[];       /* 2f1d: 0..15 hex digits, 0x10 = separator (inferred)         */

/* constants moved from vfd.c for the allocator extractor */
#define VFD_COLS   20            /* columns per row                                              */
#define VFD_CLEAR  0x0c          /* clear-and-home command byte                                  */

#define MSGQ_FLAG_PUT_NOW   0x01   /* feed flag bit0: after queuing, post the buffer (stub 3eec)           */
#define MSGQ_FLAG_PTR_ONLY  0x02   /* feed flag bit1: merge the caller's string directly, do not copy 1 byte */
#define MSGQ_STATE_RESET    0x80   /* 90e6 bit7: buffer was flushed, re-init cursor + restart at 90c6        */
#define MSGQ_LEN            0x1e   /* 30-byte feed buffer at ram:90c6                                        */

/* event-flag bits tested in the first argument (IX+4) [inferred meanings from the actions taken] */
#define CF_EV_ANY      0x4d   /* any of 0x01|0x04|0x08|0x40: arm "pending" state 1                      */
#define CF_EV_ABORT    0x02   /* abort: state 0, clear task-0x10 timer bit                               */
#define CF_EV_TMO_A    0x40   /* start 200-tick timer on task 0x10                                       */
#define CF_EV_TMO_B    0x10   /* (state 1) start the a891 timer on task 0x10                             */
#define CF_EV_SHOW     0x24   /* display the failure screen (state 1/3 entry)                            */
#define CF_EV_CODE     0x08   /* carries a cause byte in the 2nd argument (IX+6)                         */

#define CF_ST_IDLE 0   /* 90ee call-fail UI state */
#define CF_ST_PEND 1
#define CF_ST_SHOWN 2
#define CF_ST_WAITCODE 3
#define CF_ST_CODEBUSY 4

/* ---- data declared by more than one module (one declaration each) ---- */
extern uint8_t *tab_7a43[2];
extern const char ui_msg_en_62d1[75][40];
extern const char ui_msg_fr_6e89[75][40];
extern const char ui_msg_fr_tail_7a41[2];



#endif
