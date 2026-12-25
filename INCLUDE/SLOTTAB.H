/* SLOTTAB.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef SLOTTAB_H
#define SLOTTAB_H

#include "TYPES.H"

/* 6-entry slot table, 8 bytes per entry (timer/tone slot control block (inferred)) */
struct slot_ent {
    uint8_t type;      /* +0  <- cfg[0] */
    uint8_t flag;      /* +1  1 when cfg index == 4 (repeat / sustained (inferred)) */
    uint8_t arg;       /* +2  caller arg b */
    uint8_t zero3;     /* +3  cleared */
    uint8_t zero4;     /* +4  cleared */
    uint8_t cfg5;      /* +5  <- cfg[0] */
    uint8_t cfg6;      /* +6  <- cfg[1]   (entries 4/5: dial-string state-machine tx/seq byte 1) */
    uint8_t cfg7;      /* +7  <- cfg[2]   (entries 4/5: dial-string state-machine tx/seq byte 2) */
};

#endif
