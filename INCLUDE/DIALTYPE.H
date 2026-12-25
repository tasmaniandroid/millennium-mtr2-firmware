/* DIALTYPE.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef DIALTYPE_H
#define DIALTYPE_H

#include "TYPES.H"
#include "RAMBLKS.H"

/* dial-plan match result record, ram:943b (7+ bytes) */
typedef struct match_result {
    uint8_t status;     /* 943b  0 none, 1 full match, 2 partial (call_class_a in routing.c)    */
    uint8_t flags;      /* 943c  bit0, bit5 (0x20), bit7 (operator / alt-route)                  */
    uint8_t type;       /* 943d  low nibble = call type; 0x2f = unset                            */
    uint8_t b3;         /* 943e                                                                  */
    uint16_t w4;        /* 943f                                                                  */
    uint8_t mode;       /* 9441  node_init arg (0 = encode pass, 1 = decode pass)                */
    uint8_t idx;        /* 9442  index of matched entry                                          */
} match_result_t;
/* ---- session context (ram:cba5 points at it; owned by the caller) ------------------------------ */
typedef struct dial_ctx {
    uint8_t  reply_task;     /* +0  task that is signalled on completion                              */
    uint16_t reply_mask;     /* +1  signal word                                                       */
    uint8_t  unk_03[3];
    uint8_t  mode;           /* +6  session mode: 1,2,4                                                */
    uint8_t  unk_07;
    uint8_t  asci_cfg;       /* +8  argument for asci1_configure on teardown                          */
    struct modem_profile *prof; /* +9  per-call timing/flags profile                                  */
    uint16_t pause_ticks;    /* +0xb                                                                  */
    uint8_t  unk_0d;
    uint16_t seq_word;       /* +0xe/+0xf -> 926a/926b                                                */
    uint8_t  unk_10;
    uint8_t  tx_a, tx_b;     /* +0x11/+0x12 -> 9262/9263                                              */
} dial_ctx_t;
struct modem_profile {        /* what *(ctx->prof + k) is used for (tentative)                        */
    uint8_t  unk_00, unk_01;
    uint16_t t_seize;        /* +2  wait after seize                                                  */
    uint16_t t_settle;       /* +4                                                                    */
    uint16_t t_dial;         /* +6                                                                    */
    uint8_t  unk_08[6];
    uint16_t t_connect;      /* +0xe                                                                  */
    uint8_t  unk_10[0x12];
    uint8_t  flags22;        /* +0x22 bit2: skip carrier check                                        */
};

#endif
