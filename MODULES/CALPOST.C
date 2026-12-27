/* CALPOST.C -- Call state post-dispatch.
 * 1 C function(s).
 */
#include "TYPES.H"

#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "DTMSESS.H"
#include "AUXDEV.H"
#include "KSCHED.H"
#include "SIOCSIO.H"
/* prototypes from CALPOST.H, KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_flags_reset_clr_slots(uint8_t task);   /* hand asm, RESIDENT/KIPC.ASM */

/* ---- functions this module calls ---- */

extern void task_flags_mask_sig_wrap(uint8_t a);

/* ---- functions defined in this module ---- */
void call_state_post_disp(void);

void call_state_post_disp(void)
{
    task_flags_mask_sig_wrap(TASK_RELAY_SEQ_A);
    if (ui_dial_flag0_test()) {
        if ((dial_pack_flags_9586 & 0x20) && call_msg_digit_buf.call_hook_return_flag == 0
            && call_state >= 8) {
            call_state = 6;
            hw_latch43_clear7_set6();
        } else {
            if (!(dial_pack_flags_9586 & 0x20) || call_state == 0x0d)
                aux_dev_shutdown_clear_bufs();
        }
    }
    task_flags_reset_clr_slots(TASK_CALL_TONE);
    call_tone_step = 0;
    switch (dla_handoff_status) {
    case 0:
        dtmf_sess_teardown_if_st3();
        sig929d_clear_bits(TASK_RELAY_SEQ_C, 0x20);
        task_flags_reset_clr_slots(TASK_RELAY_SEQ_C);
        task_flags_mask_sig_wrap(TASK_RELAY_SEQ_B);
        break;
    case 1:
    case 2:
        break;
    case 3:
        dtmf_sess_teardown_if_st3();
        sig929d_clear_bits(TASK_RELAY_SEQ_A, 0x20);
        task_flags_reset_clr_slots(TASK_RELAY_SEQ_A);
        task_flags_mask_sig_wrap(TASK_RELAY_SEQ_B);
        break;
    case 4:
        context_push(TASK_RELAY_SEQ_B, 1, 0);
        break;
    }
}
