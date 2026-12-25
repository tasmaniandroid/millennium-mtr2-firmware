/* CALDIGCP.C -- Route digit copy and teardown task-slot clear; call teardown then idle state. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 2a, logical 72CF-73C5; 3 C function(s).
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
#include "CALCLTBL.H"
#include "CALDIGCP.H"
#include "CALSTATE.H"
#include "KIPC.H"
#include "UISLOT.H"
#include "UISTATE.H"





/* ---- functions this module calls ---- */
extern void *memset_alt(void *d, uint8_t v, uint16_t n);
extern void packed_digits_append_bcd(void *dst, const void *src, uint16_t n);

/* ---- functions defined in this module ---- */
uint8_t call_route_copy_digits(void);
void call_teardown_clr_tsk_slots(void);
void call_teardown_idle_state(void);

uint8_t call_route_copy_digits(void)
{
    uint16_t v;
    memset_alt(&v, 0xee, 2);
    if (call_dial_record_type_flag == 1)
        packed_digits_append_bcd(&v, &dial_digit_buf[3], 4);
    else
        packed_digits_append_bcd(&v, &dial_digit_buf[2], 3);
    return call_class_table_scan(v);
}

void call_teardown_clr_tsk_slots(void)
{
    task_flags_reset_clr_slots(0x0c);
    task_flags_reset_clr_slots(0x10);
    task_flags_reset_clr_slots(0x1a);
    task_flags_reset_clr_slots(0x19);
    task_flags_reset_clr_slots(0x1e);
    task_flags_reset_clr_slots(0x09);
    task_flags_reset_clr_slots(0x1c);
    task_flags_reset_clr_slots(0x18);
    task_flags_reset_clr_slots(0x13);
    task_evt_clear_locked(0x17);
    task_flags_reset_clr_slots(0x1f);
    speech_prompt_state_reset();
    dtmf_event_code = 0;
    dtmf_event_flags = 0;
    call_charge_commit_state = 0;
    dla_handoff_flags &= 0xfe;
    ui_screen_id = 0;
    sess_state = 0;
    call_sub_state = 0;
}

void call_teardown_idle_state(void)
{
    call_teardown_clr_tsk_slots();
    ui_screen_reset_to_1();
    if (craft_session_active == 0) {
        call_state = 1;
        call_event_dispatch_switch(1);
    } else {
        call_state = 0;
        call_reset_to_idle();
    }
}
