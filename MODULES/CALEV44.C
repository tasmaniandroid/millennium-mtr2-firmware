/* CALEV44.C -- Call event codes 44/46; call phase epilogue.
 * 2 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "AUXCRKEY.H"
#include "AUXSTAGE.H"
#include "CALEV44.H"
#include "CALEVDSP.H"
#include "CALPOST.H"
#include "KIPC.H"
#include "LRCSTATE.H"
#include "UTLCONV.H"

/* ---- functions this module calls ---- */
extern void call_phase_nibble_validate(uint16_t a, uint16_t b);
extern void  cdr_close_record_commit();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void periph_txq_put_char(uint8_t ch);

/* ---- functions defined in this module ---- */
void call_evcode_44_46_by_arg(uint8_t x);
void call_phase_epilogue(void);

void call_evcode_44_46_by_arg(uint8_t x)
{
    if ((call_phase == 3 || call_phase == 0x10) && !(call_flags_a & 1) && !(ui_prompt_mode_flags & 0x10)) {
        if (x == 2) periph_txq_put_char(0x46); else periph_txq_put_char(0x45);
    } else {
        if (x == 2) periph_txq_put_char(0x44); else periph_txq_put_char(0x42);
    }
    if ((call_route_hdr.call_state_9445 & 0x0f) != 8 && (call_route_hdr.call_state_9445 & 0x0f) != 0x0f && (call_route_hdr.dial_byte_9444 & 0x80) != 0x80)
        call_task26_tmr_or_cleanup();
}

void call_phase_epilogue(void)
{
    if (ui_dial_flag0_test()) {
        aux_dev_shutdown_clear_bufs();
        call_end_keep_acct_flag = 0;
    }
    call_period_timer_armed = 0;
    call_state_post_disp();
    if (call_state == 0x64) {
        call_charge_commit_seq();
        if (call_state == 0x0e)
            call_phase_nibble_validate(0x10, 0);
    } else {
        call_mode_9465 = (call_mode_9465 & 0xf0) | 2;
    }
    cdr_close_record_commit(0);
    periph_txq_put_char(0x40);
    periph_txq_put_char(0x2d);
    periph_txq_put_char(0x27);
    periph_txq_put_char(0x2a);
    call_0d_teardown();
    switch (call_phase) {
    case 0x10:
        lrec_clear();
        cardslot_clear_tsvalid_call();
        task_signal(TASK_UI_CALL_INPUT, 0x8000);
        break;
    case 3:
        task_signal(TASK_UI_CALL_EVENT, 0x8000);
        break;
    default:
        task_signal(TASK_UI_CALL_SCREEN, 0x8000);
        break;
    }
}
