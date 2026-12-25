/* CALMODCH.C -- Call mode change by b49d; call mode 8f6e bit2 set/disable. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 2a, logical 79AB-7B21; 2 C function(s).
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
#include "UI.H"
#include "CALGATE.H"
#include "CALMODCH.H"
#include "CALREC.H"
#include "DLAHAND.H"
#include "LINEND.H"
#include "UIDISP.H"
#include "UISLOT.H"
/* prototypes from KIPC.H, LRCSTATE.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_clear_flags4_locked(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */





/* ---- functions this module calls ---- */
extern uint8_t slot_find_first_active(void);
extern void task_set_flags();
extern void task_signal();

/* ---- functions defined in this module ---- */
void call_mode_set_bit2_dispatch(void);
void call_mode_chg_by_new_mode(uint8_t x);

void call_mode_set_bit2_dispatch(void)
{
    if (ui_prompt_mode_flags & 4)
        return;
    ui_prompt_mode_flags |= 4;
    if (call_input_mode == 2) {
        ui_state_set(0x3c);
        ui_slot_ctl_post_0x11(5);
        return;
    }
    if (ui_prompt_mode_flags & 2) {
        call_record_publish();
        task_signal(8, 0x200);
        task_set_flags(0x1c, 1, task1c_flags_arg);
        task_signal(0x1a, 0x200);
        task_signal(0x1e, 0x200);
        task_signal(0x10, 0x2000);
        line_event_notify(1);
    } else {
        task_signal(0x1c, 1);
    }
}

void call_mode_chg_by_new_mode(uint8_t x)
{
    if (craft_session_active != 1 || !(call_flags_a & 0x10))
        return;
    x &= 0xf0;
    if (!(ui_prompt_mode_flags & 2) || (call_class_a.type & 0x0f) == 8)
        return;
    if ((call_mode_param_b49d[0] & 0xf0) == x)
        return;
    if (x == 0x40 && !(ui_prompt_mode_flags & 4))
        return;

    if (slot_find_first_active())                       /* 403c */
        call_phase = 0x10;
    else if (x == 0x30)
        call_phase = 3;
    call_record_publish();                           /* 3af6 */
    if (ncc_call_req_cur.w == 0x0200 && (ncc_tx_build_flags & 2))
        dla_handoff_try_idle_check(1);
    task_clear_flags4_locked(0x1c, 1);        /* 0776(0x1c, 1) */
    call_sub_state = 0;          /* explicit stores preserve source order: SC180 was */
    cardslot_waitcard_timer = 0;          /* aggregate-scheduling the named-global pair; 9462 then 90ef == ROM */
    ui_prompt_mode_flags &= (uint16_t)~4;
    call_charge_pending = 0;
    call_mode_set_bit2_dispatch();                             /* 79ab */
    if (call_phase == 0x10) {
        ui_prompt_mode_flags &= 0xcfff;
        call_gate_dispatch_check(1);                      /* 3be0 */
    }
    return;
}
