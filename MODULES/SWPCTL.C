/* SWPCTL.C -- Swipe active/enable/disable helpers and gap blocks.
 * 5 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "KIPC.H"
#include "SWPCTL.H"

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
uint8_t swipe_is_active(void);
void swipe_rx_set_enable(void);
void swipe_disable(void);
void task16_flags_reset(void);
void task16_block(void);

uint8_t swipe_is_active(void) { if (dial_pack_state_9582 == 2) return 1; return 0; }

void swipe_rx_set_enable(void) { swipe_rx_enable = 1; }

void swipe_disable(void) { swipe_rx_enable = 0; swipe_rx_err_bits = 0; }

void task16_flags_reset(void) { task_flags_reset_clr_slots(TASK_SWIPE); }

void task16_block(void) { task_block(TASK_SWIPE); }
