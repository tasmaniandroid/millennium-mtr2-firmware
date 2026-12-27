/* DLASCHED.C -- DLA schedule request.
 * 1 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "KIPC.H"
#include "NCCSESS.H"

#undef diag_inc_thunk

#define diag_inc_thunk(a) ncc_diag_inc((uint16_t *)(uintptr_t)(a))

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void dla_schedule_request(void);

void dla_schedule_request(void)
{
    hook_count_flags_b9c7 = 5;
    task_signal(TASK_DLA, 2);
}
