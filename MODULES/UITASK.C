/* UITASK.C -- UI task 19/1a/1e helpers: start/clear/reset blocks, cancel timer, return stub.
 * 13 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_ui_task_1e_block_clear_byte6
	.public	_ui_call_input_task_signal
	.public	_ui_task_19_block_clear_byte6
	.public	_ui_call_event_task_reset
	.public	_ui_tasks_19_1e_or_byte6_40
	.public	_ui_cancel_timer_1a
	.public	_ui_call_event_task_block
	.public	_ui_task_1a_start_or_b6_20
	.public	_ui_input_tasks_block
	.public	_ui_tasks_19_1e_start_blkd
	.public	_ui_input_tasks_reset
	.public	_ui_task_1a_or_byte6_20
	.public	_ret_stub_b12_6a09
#endasm

#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "TMRSLOT.H"
#include "UITASK.H"
/* prototypes from KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_block(uint16_t);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_flags_lo4_all(uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_flags_mask_sig_wrap(uint16_t a);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_or_flags4_locked(uint16_t a, uint16_t b);   /* hand asm, RESIDENT/KIPC.ASM */
extern void tcb_or_flags4_by_id_locked(uint16_t a, uint16_t b);   /* hand asm, RESIDENT/KIPC.ASM */

/* ---- functions this module calls ---- */
extern void task_clear_byte6(uint16_t a, uint16_t b);
extern void task_evt_clear_locked(uint16_t a);
extern void task_flags_reset_clr_slots(uint16_t a);
extern void task_or_byte6(uint16_t a, uint16_t b);
extern void task_signal(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
void ret_stub_b12_6a09(void);
void ui_cancel_timer_1a(void);
void ui_input_tasks_start_blocked(void);
void ui_input_tasks_block(void);
void ui_task_19_block_clear_byte6(void);
void ui_call_input_task_signal(void);
void ui_task_1e_block_clear_byte6(void);
void ui_tasks_19_1e_or_byte6_40(void);
void ui_input_tasks_reset(void);
void ui_call_event_task_start(void);
void ui_call_event_task_block(void);
void ui_task_1a_or_byte6_20(void);
void ui_call_event_task_reset(void);

void ret_stub_b12_6a09(void) { }

void ui_cancel_timer_1a(void)
{
    timer_cancel(TASK_UI_CALL_EVENT, 0x10, 0xc000);
    timer_cancel(TASK_UI_CALL_EVENT, 0x20, 0xc000);
    timer_cancel(TASK_UI_CALL_INPUT, 0x10, 0xc000);
    timer_cancel(TASK_UI_CALL_INPUT, 0x20, 0xc000);
    task_clear_flags_lo4_all(TASK_UI_CALL_SCREEN);
    task_evt_clear_locked(TASK_UI_CALL_SCREEN);
    task_clear_flags_lo4_all(TASK_UI_CALL_EVENT);
    task_evt_clear_locked(TASK_UI_CALL_EVENT);
    task_clear_flags_lo4_all(TASK_UI_INPUT);
    task_evt_clear_locked(TASK_UI_INPUT);
    task_clear_flags_lo4_all(TASK_UI_CALL_INPUT);
    task_evt_clear_locked(TASK_UI_CALL_INPUT);
    cardslot_waitcard_timer = 0;    /* keep-cast: 90ef as named-global aggregate-schedules with neighbor stores, drops bank_12 (239-phase) */
}

void ui_input_tasks_start_blocked(void)
{
    task_flags_reset_clr_slots(TASK_UI_INPUT);
    task_flags_reset_clr_slots(TASK_UI_CALL_INPUT);
    task_signal(TASK_UI_INPUT, 1);
    task_or_byte6(TASK_UI_CALL_SCREEN, 0x40);
    tcb_or_flags4_by_id_locked(TASK_UI_CALL_SCREEN, 0x4000);
    tcb_or_flags4_by_id_locked(TASK_UI_INPUT, 0x4000);
    task_block(TASK_UI_CALL_INPUT);
    task_or_flags4_locked(TASK_UI_CALL_INPUT, 0x0e08);
}

void ui_input_tasks_block(void) { task_block(TASK_UI_INPUT); task_block(TASK_UI_CALL_INPUT); task_clear_byte6(TASK_UI_CALL_SCREEN, 0x40); }

void ui_task_19_block_clear_byte6(void) { task_block(TASK_UI_INPUT); task_clear_byte6(TASK_UI_CALL_SCREEN, 0x40); }

void ui_call_input_task_signal(void) { task_flags_mask_sig_wrap(TASK_UI_CALL_INPUT); task_or_byte6(TASK_UI_CALL_INPUT, 0x40); task_signal(TASK_UI_CALL_INPUT, 1); }

void ui_task_1e_block_clear_byte6(void) { task_block(TASK_UI_CALL_INPUT); task_clear_byte6(TASK_UI_CALL_SCREEN, 0x40); }

void ui_tasks_19_1e_or_byte6_40(void) { task_or_byte6(TASK_UI_INPUT, 0x40); task_or_byte6(TASK_UI_CALL_INPUT, 0x40); }

void ui_input_tasks_reset(void)
{
    task_clear_byte6(TASK_UI_INPUT, 0x40);
    task_clear_byte6(TASK_UI_CALL_INPUT, 0x40);
    task_clear_flags_lo4_all(TASK_UI_INPUT);
    task_clear_flags_lo4_all(TASK_UI_CALL_INPUT);
    task_evt_clear_locked(TASK_UI_INPUT);
    task_evt_clear_locked(TASK_UI_CALL_INPUT);
    task_or_flags4_locked(TASK_UI_CALL_INPUT, 1);
}

void ui_call_event_task_start(void)
{
    task_flags_reset_clr_slots(TASK_UI_CALL_EVENT);
    task_signal(TASK_UI_CALL_EVENT, 1);
    task_or_byte6(TASK_UI_CALL_SCREEN, 0x20);
    task_or_flags4_locked(TASK_UI_CALL_EVENT, 0x0e00);
}

void ui_call_event_task_block(void) { task_block(TASK_UI_CALL_EVENT); task_clear_byte6(TASK_UI_CALL_SCREEN, 0x20); }

void ui_task_1a_or_byte6_20(void) { task_or_byte6(TASK_UI_CALL_EVENT, 0x20); }

void ui_call_event_task_reset(void) { task_clear_byte6(TASK_UI_CALL_EVENT, 0x20); task_clear_flags_lo4_all(TASK_UI_CALL_EVENT); task_evt_clear_locked(TASK_UI_CALL_EVENT); }
