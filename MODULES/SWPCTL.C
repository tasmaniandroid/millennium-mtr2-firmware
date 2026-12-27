/* SWPCTL.C -- Swipe active/enable/disable helpers and gap blocks.
 * 5 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "SWPCTL.H"
/* prototypes from KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_block(uint16_t);   /* hand asm, RESIDENT/KIPC.ASM */

/* ---- functions this module calls ---- */
extern void task_flags_reset_clr_slots(uint16_t a);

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
