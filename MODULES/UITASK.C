/* UITASK.C -- UI task 19/1a/1e helpers: start/clear/reset blocks, cancel timer, return stub.
 * Window 12, logical 6A09-6C32; 13 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_ui_task_1e_block_clear_byte6
	.public	_ui_task_1e_signal_or_byte6
	.public	_ui_task_19_block_clear_byte6
	.public	_ui_task_1a_reset
	.public	_ui_tasks_19_1e_or_byte6_40
	.public	_ui_cancel_timer_1a
	.public	_ui_task_block_1a_clear
	.public	_ui_task_1a_start_or_b6_20
	.public	_ui_task_block_19_1e_clear
	.public	_ui_tasks_19_1e_start_blkd
	.public	_ui_task_19_1e_reset
	.public	_ui_task_1a_or_byte6_20
	.public	_ret_stub_b12_6a09
#endasm

#include "TYPES.H"
#include "TCB.H"
#include "SLOTTAB.H"
#include "REC33.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "PCHANREC.H"
#include "NCCRING.H"
#include "NCCQUEUE.H"
#include "DESCBLK.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "PMSG.H"
#include "PCHANQ.H"
#include "NVHDR.H"
#include "NCCRECS.H"
#include "NCCPROV.H"
#include "NCCFRAME.H"
#include "DIALTYPE.H"
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "NCC.H"
#include "UI.H"
#include "CARD.H"
#include "APDU.H"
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
void ui_tasks_19_1e_start_blkd(void);
void ui_task_block_19_1e_clear(void);
void ui_task_19_block_clear_byte6(void);
void ui_task_1e_signal_or_byte6(void);
void ui_task_1e_block_clear_byte6(void);
void ui_tasks_19_1e_or_byte6_40(void);
void ui_task_19_1e_reset(void);
void ui_task_1a_start_or_b6_20(void);
void ui_task_block_1a_clear(void);
void ui_task_1a_or_byte6_20(void);
void ui_task_1a_reset(void);

void ret_stub_b12_6a09(void) { }

void ui_cancel_timer_1a(void)
{
    timer_cancel(0x1a, 0x10, 0xc000);
    timer_cancel(0x1a, 0x20, 0xc000);
    timer_cancel(0x1e, 0x10, 0xc000);
    timer_cancel(0x1e, 0x20, 0xc000);
    task_clear_flags_lo4_all(0x10);
    task_evt_clear_locked(0x10);
    task_clear_flags_lo4_all(0x1a);
    task_evt_clear_locked(0x1a);
    task_clear_flags_lo4_all(0x19);
    task_evt_clear_locked(0x19);
    task_clear_flags_lo4_all(0x1e);
    task_evt_clear_locked(0x1e);
    cardslot_waitcard_timer = 0;    /* keep-cast: 90ef as named-global aggregate-schedules with neighbor stores, drops bank_12 (239-phase) */
}

void ui_tasks_19_1e_start_blkd(void)
{
    task_flags_reset_clr_slots(0x19);
    task_flags_reset_clr_slots(0x1e);
    task_signal(0x19, 1);
    task_or_byte6(0x10, 0x40);
    tcb_or_flags4_by_id_locked(0x10, 0x4000);
    tcb_or_flags4_by_id_locked(0x19, 0x4000);
    task_block(0x1e);
    task_or_flags4_locked(0x1e, 0x0e08);
}

void ui_task_block_19_1e_clear(void) { task_block(0x19); task_block(0x1e); task_clear_byte6(0x10, 0x40); }

void ui_task_19_block_clear_byte6(void) { task_block(0x19); task_clear_byte6(0x10, 0x40); }

void ui_task_1e_signal_or_byte6(void) { task_flags_mask_sig_wrap(0x1e); task_or_byte6(0x1e, 0x40); task_signal(0x1e, 1); }

void ui_task_1e_block_clear_byte6(void) { task_block(0x1e); task_clear_byte6(0x10, 0x40); }

void ui_tasks_19_1e_or_byte6_40(void) { task_or_byte6(0x19, 0x40); task_or_byte6(0x1e, 0x40); }

void ui_task_19_1e_reset(void)
{
    task_clear_byte6(0x19, 0x40);
    task_clear_byte6(0x1e, 0x40);
    task_clear_flags_lo4_all(0x19);
    task_clear_flags_lo4_all(0x1e);
    task_evt_clear_locked(0x19);
    task_evt_clear_locked(0x1e);
    task_or_flags4_locked(0x1e, 1);
}

void ui_task_1a_start_or_b6_20(void)
{
    task_flags_reset_clr_slots(0x1a);
    task_signal(0x1a, 1);
    task_or_byte6(0x10, 0x20);
    task_or_flags4_locked(0x1a, 0x0e00);
}

void ui_task_block_1a_clear(void) { task_block(0x1a); task_clear_byte6(0x10, 0x20); }

void ui_task_1a_or_byte6_20(void) { task_or_byte6(0x1a, 0x20); }

void ui_task_1a_reset(void) { task_clear_byte6(0x1a, 0x20); task_clear_flags_lo4_all(0x1a); task_evt_clear_locked(0x1a); }
