/* CALPHSET.C -- Call phase set, state-3 enter signal, type/task clear.
 * Window 2a, logical 61EA-627B; 3 C function(s).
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
    tcb_clear_bits_ix9_by_id_alt2(0x10, 0x4000);
    tcb_clear_bits_ix9_by_id_alt2(0x19, 0x4000);
    task_clear_byte6(0x1c, 0x20);
    periph_phase_request_push(7);
    call_type_clr_cur_task_flg();
}

void call_state_enter_3_sig_task(void)
{
    call_phase = 3;
    tcb_clear_bits_ix9_by_id_alt(0x1c, 0x2000);
    tcb_clear_bits_ix9_by_id_alt(0x10, 0x2000);
    tcb_clear_bits_ix9_by_id_alt(0x1a, 0x2000);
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
