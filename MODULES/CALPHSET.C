/* CALPHSET.C -- Call phase set, state-3 enter signal, type/task clear.
 * 3 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALPHSET.H"
#include "KIPC.H"
#include "LRCSTATE.H"
#include "PERLINK.H"
#include "SWPCTL.H"

/* ---- functions this module calls ---- */
extern void tcb_clear_bits_ix9_by_id_alt2(uint8_t id, uint16_t bits);
extern void tcb_clear_bits_ix9_by_id_alt(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
void call_phase_set1_clear_tasks(void);
void call_state_enter_3_sig_task(void);
void call_type_clr_cur_task_flg(void);

void call_phase_set1_clear_tasks(void)
{
    call_phase = 1;
    tcb_clear_bits_ix9_by_id_alt2(TASK_UI_CALL_SCREEN, 0x4000);
    tcb_clear_bits_ix9_by_id_alt2(TASK_UI_INPUT, 0x4000);
    task_clear_byte6(TASK_CALL_UI_EVENTS, 0x20);
    periph_phase_request_push(7);
    call_type_clr_cur_task_flg();
}

void call_state_enter_3_sig_task(void)
{
    call_phase = 3;
    tcb_clear_bits_ix9_by_id_alt(TASK_CALL_UI_EVENTS, 0x2000);
    tcb_clear_bits_ix9_by_id_alt(TASK_UI_CALL_SCREEN, 0x2000);
    tcb_clear_bits_ix9_by_id_alt(TASK_UI_CALL_EVENT, 0x2000);
    swipe_disable();
    lrec_clear();
    call_type_clr_cur_task_flg();
}

void call_type_clr_cur_task_flg(void)
{
    cur_tcb_clear_flags6(0x20);
    cur_tcb_clear_flags6(0x40);
    if ((call_mode_9465 & 0x0f) == 0x0f)
        call_mode_9465 = (call_mode_9465 & 0xf0) | 2;
}
