/* PCHANST.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef PCHANST_H
#define PCHANST_H

#include "TYPES.H"
#include "BUFPOOL.H"

/* pchan_a (cb5d) and pchan_b (cb98) are declared in globals_ram.h. */

/* 6-byte event message the channel task builds and hands to the upper session layer
 * (bank_48 for A, bank_4e for B) through the far-call thunk at 0x363a / 0x3610. */
typedef struct {
    uint8_t code;         /* event code (see PCHAN_EV_*); template default 0x14 (A) / 0x0f (B)     */
    uint8_t kind;         /* 0 = command message, 2/3 = received-frame message                      */
    bufh_t  h;            /* buffer chain the event refers to (ownership passes to the callee)      */
} pchan_evt_t;
/* state-handler function pointer: (event) -> status; the A (bank_48) and B (bank_4e) session tables are both this type */
typedef uint8_t (*pchan_state_fn)(pchan_evt_t *evt);

#endif
