/* CRFCOANS.C -- Craft CO answer-test task.
 * 1 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_craft_co_answer_test_task
#endasm

#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void p40_set_bits_0_1_2(void);
extern void slot_disarm(uint8_t idx);
extern void  slot_arm();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void port40_clear_bits_0_2(void);
extern uint8_t nibble_unpack();
extern uint8_t dtmf_sess_entry_init();
extern void call_state_post_disp();

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CALPOST.H"
#include "CRFMENU.H"
#include "DIGPACK.H"
#include "DTMSESS.H"
/* prototypes from KIPC.H, LINCTL.H, PERTXQ.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */

/* ---- functions this module calls ---- */

extern uint8_t ncc_maint_queue_scan(uint16_t id);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void  periph_txq_put_char();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void task_clear_byte6(uint16_t task, uint16_t flags);
extern void task_clear_flags(uint16_t task, uint16_t flags);
extern void task_or_byte6(uint16_t a, uint16_t b);
extern void task_set_flags_cur(uint16_t grp, uint16_t delay);

/* ---- functions defined in this module ---- */
int craft_co_answer_test_task(uint16_t arg);

int craft_co_answer_test_task(uint16_t arg)
{
    switch (craft_test_mode) {
    case 1:
        if ((event_grp23.w & 0x8000) != 0) {
            task_or_byte6(TASK_CRAFT_TEST, 2);
            p40_set_bits_0_1_2();
            task_signal(TASK_RELAY_SEQ_A, 1);
            craft_test_phase = 1;
            break;
        }
        if ((event_grp23.w & 0x4000) != 0 && arg == 0x60) {
            task_signal(TASK_RELAY_SEQ_B, 1);
            task_clear_flags(TASK_CRAFT_TEST, 1);
            task_signal(TASK_MENU, 0x2000);
            task_clear_byte6(TASK_CRAFT_TEST, 2);
            craft_test_phase = 0;
            return 0;
        }
        switch (craft_test_phase) {
        case 0:
            break;
        case 1:
            if ((event_grp0.b.line_call_status_flags & 2) != 0)
                task_set_flags(TASK_CRAFT_TEST, 1, 100);
            if ((event_grp0.b.ctl_events & 1) != 0) {
                periph_txq_put_char(0x37);
                task_set_flags(TASK_CRAFT_TEST, 1, 0x12c);
                craft_test_phase = 2;
            }
            break;
        case 2:
            if ((event_grp23.w & 0x4000) != 0 && (arg == 0x84 || arg == 0x86)) {
                task_signal(TASK_RELAY_SEQ_B, 1);
                task_clear_flags(TASK_CRAFT_TEST, 1);
                craft_test_phase = 3;
                break;
            }
            if ((event_grp0.b.ctl_events & 1) != 0) {
                task_signal(TASK_MENU, 0x2000);
                task_clear_byte6(TASK_CRAFT_TEST, 2);
                craft_test_phase = 0;
            }
            break;
        case 3:
            if ((event_grp0.b.line_call_status_flags & 2) != 0) {
                task_clear_byte6(TASK_CRAFT_TEST, 2);
                task_set_flags(TASK_CRAFT_TEST, 1, 200);
            }
            if ((event_grp0.b.ctl_events & 1) != 0) {
                p40_set_bits_0_1_2();
                slot_disarm(0xff);
                task_set_flags(TASK_CRAFT_TEST, 1, cfg_task_evt_flags_1);
                craft_test_phase = 4;
            }
            break;
        case 4:
            if ((event_grp0.b.ctl_events & 1) != 0) {
                slot_arm(0, 2, 0);
                task_set_flags(TASK_CRAFT_TEST, 1, 0x12c);
                craft_test_phase = 5;
            }
            break;
        case 5:
            if ((event_grp23.w & 1) != 0) {
                task_set_flags_cur(2, cfg_task_evt_flags_2);
                break;
            }
            if ((event_grp0.b.ctl_events & 1) != 0 || (event_grp23.w & 2) != 0) {
                port40_clear_bits_0_2();
                task_clear_flags(TASK_CRAFT_TEST, 1);
                task_signal(TASK_MENU, 0x4000);
                break;
            }
            if ((event_grp0.b.ctl_events & 2) != 0) {
                port40_clear_bits_0_2();
                slot_disarm(0xff);
                task_signal(TASK_MENU, 0x1000);
            }
            break;
        }
        break;
    case 2:
        if ((event_grp23.w & 0x8000) != 0) {
            nibble_unpack(craft_ncc_num1_head, dial_class_entry_buf, 0x14);
            dtmf_sess_entry_init(TASK_CRAFT_TEST);
            craft_test_phase = 1;
            break;
        }
        if ((event_grp23.w & 0x4000) != 0 && arg == 0x60) {
            task_clear_flags(TASK_CRAFT_TEST, 1);
            call_state_post_disp();
            task_signal(TASK_MENU, 0x2000);
            task_clear_byte6(TASK_CRAFT_TEST, 2);
            craft_test_phase = 0;
            return 0;
        }
        switch (craft_test_phase) {
        case 0:
            break;
        case 1:
            if ((event_grp0.w & 0x40) != 0) {
                task_signal(TASK_RELAY_SEQ_A, 1);
                task_or_byte6(TASK_CRAFT_TEST, 2);
            }
            if ((event_grp0.w & 0x20) != 0) {
                port40_clear_bits_0_2();
                task_signal(TASK_MENU, 0x2000);
                craft_test_phase = 0;
            }
            if ((event_grp0.b.line_call_status_flags & 2) != 0) {
                task_set_flags(TASK_CRAFT_TEST, 1, 0x32);
                task_clear_byte6(TASK_CRAFT_TEST, 2);
                craft_test_phase = 2;
            }
            break;
        case 2:
            if ((event_grp0.b.ctl_events & 1) != 0) {
                craft_test_phase = 3;
                task_set_flags(TASK_CRAFT_TEST, 1, 0xbb8);
            }
            break;
        case 3:
            if ((event_grp23.w & 0x4000) != 0 && (arg == 0x68 || arg == 0x6a)) {
                task_signal(TASK_RELAY_SEQ_B, 1);
                task_clear_flags(TASK_CRAFT_TEST, 1);
                task_signal(TASK_MENU, 0x1000);
                craft_test_phase = 0;
            }
            if ((event_grp0.b.ctl_events & 1) != 0) {
                task_signal(TASK_RELAY_SEQ_B, 1);
                task_signal(TASK_MENU, 0x2000);
                craft_test_phase = 0;
            }
            break;
        }
        break;
    }
    return 0;
}
