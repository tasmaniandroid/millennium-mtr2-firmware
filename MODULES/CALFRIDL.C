/* CALFRIDL.C -- Call forced-idle signal.
 * Window 33, logical 6535-65B5; 1 C function(s).
 */
#include "TYPES.H"
#include "TIMERREQ.H"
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
#include "CALFRIDL.H"
#include "UISTATE.H"







struct stats_blk { uint8_t sum; struct stats_sub sub; uint16_t cnt; };

/* ---- functions this module calls ---- */
extern void task_signal(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
uint8_t call_forced_idle_signal(void);

uint8_t call_forced_idle_signal(void)
{
    uint8_t r;

    r = 1;
    if (!((call_class_a.w4 & 4) && call_class_a.status == 1)) {
        if ((call_flags_9466 & 4) && (line_records.rec39[ui_call_screen_tab_index].sub.f & 1)) {
            r = 1;
        } else {
            call_route_hdr.call_state_9445 = 0x0b;
            call_mode_9465 = 0x0b;
            task_signal(0x10, 0x10);
            ui_event_handler(0x11, 0);
            call_state = 3;
            r = 0;
        }
    }
    return r;
}
