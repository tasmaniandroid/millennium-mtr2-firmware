/* CALPOST.C -- Call state post-dispatch.
 * Window 2a, logical 73C6-7481; 1 C function(s).
 */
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
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "PERIPH.H"
#include "DTMSESS.H"
#include "AUXDEV.H"
#include "CALPOST.H"
#include "KSCHED.H"
#include "SIOCSIO.H"
/* prototypes from KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_flags_reset_clr_slots(uint8_t task);   /* hand asm, RESIDENT/KIPC.ASM */





/* ---- functions this module calls ---- */

extern void task_flags_mask_sig_wrap(uint8_t a);

/* ---- functions defined in this module ---- */
void call_state_post_disp(void);

void call_state_post_disp(void)
{
    task_flags_mask_sig_wrap(0x0d);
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
    task_flags_reset_clr_slots(0x18);
    call_tone_step = 0;
    switch (dla_handoff_status) {
    case 0:
        dtmf_sess_teardown_if_st3();
        sig929d_clear_bits(0x0f, 0x20);
        task_flags_reset_clr_slots(0x0f);
        task_flags_mask_sig_wrap(0x0e);
        break;
    case 1:
    case 2:
        break;
    case 3:
        dtmf_sess_teardown_if_st3();
        sig929d_clear_bits(0x0d, 0x20);
        task_flags_reset_clr_slots(0x0d);
        task_flags_mask_sig_wrap(0x0e);
        break;
    case 4:
        context_push(0x0e, 1, 0);
        break;
    }
}
