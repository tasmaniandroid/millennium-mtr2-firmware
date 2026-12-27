/* APDU_FRA.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef APDU_FRA_H
#define APDU_FRA_H

#include "TYPES.H"

typedef struct apdu_frame {
    uint8_t  type;      /* +0  frame type/id (08 in the staged templates; dispatch also reads +2)*/
    uint8_t  dest;      /* +1  0x0C = destination endpoint (periph_reply_alloc(0x0C))          */
    uint8_t  kind;      /* +2  frame kind; 0/2 = peer command, 3 = invalid, else reply         */
    uint16_t len;       /* +3  LE payload length INCLUDING the trailing 2-byte SW on replies    */
    uint8_t  payload[1];/* +5  APDU (CLA INS P1 P2 Lc ...) out, or data+SW1 SW2 on replies     */
} apdu_frame_t;

#endif
