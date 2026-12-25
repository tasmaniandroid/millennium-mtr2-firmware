/* TMRSTAMP.C -- Timestamp advance-next-window and pair resolve default.
 * Window 75, logical 70EC-7345; 2 C function(s).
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




#include "CPUZ180.H"
#include "LRCSTATE.H"
/* prototypes from RTCCAL.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void rtc_round_down_to_unit_u32(uint32_t *out, uint32_t *in);












/* ---- functions this module calls ---- */
extern void duration3_to_seconds(uint8_t *id, uint32_t *out);
void lrec_state_reset(uint8_t unused);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void rtc_field_to_epoch_1(uint8_t *id, uint32_t *out);
extern void rtc_field_to_epoch_3(uint8_t *p, uint32_t *out);
extern void rtc_field_to_epoch_5(uint8_t *sel, uint32_t *out);

/* ---- functions defined in this module ---- */
int32_t timestamp_advance_next_window(void *p);
uint32_t timestamp_pair_resolve_default(uint16_t sel);

int32_t timestamp_advance_next_window(void *p)
{
    int32_t L5, L4, L3, L2, L1, L6;

    rtc_field_to_epoch_3(p, &L1);
    if (L1 >= secs_per_day_s)
        L1 = 0;
    rtc_round_down_to_unit_u32(&L2, 0);
    duration3_to_seconds((route_entry_pool.raw + 593), &L5);
    L3 = (L2 + L5) - L1;
    if (L3 <= dl_schedule_timer_arg.sl) {
        rtc_field_to_epoch_1((route_entry_pool.raw + 596), &L4);
        if (L4 == 0)
            L4 = secs_per_day_s;
        L6 = dl_schedule_timer_arg.sl - L3;
        L3 += (L6 / L4 + 1) * L4;
        while (L3 <= dl_schedule_timer_arg.sl)
            L3 += L4;
    }
    return L3;
}

uint32_t timestamp_pair_resolve_default(uint16_t sel)
{
    long a, b;
    rtc_field_to_epoch_1((route_entry_pool.raw + 596), &a);
    if (a == 0)
        a = secs_per_day;
    rtc_field_to_epoch_5(sel, &b);
    if (b == 0 || b > a)
        b = ram_0014;
    return b;
}
