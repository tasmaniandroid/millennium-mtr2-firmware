/* CALFRIDL.C -- Call forced-idle signal.
 * 1 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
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
            task_signal(TASK_UI_CALL_SCREEN, 0x10);
            ui_event_handler(0x11, 0);
            call_state = 3;
            r = 0;
        }
    }
    return r;
}
