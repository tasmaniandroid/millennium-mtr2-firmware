/* CFGW2DC.C -- Config block b2dc write flag; config block b340 write flag. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * 2 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

#include "CFGPOLL.H"
#include "CFGW2DC.H"
#include "STACLOSE.H"
#include "TMRSLOT.H"
/* prototypes from RNGREC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void ring_post_pending_class25(uint8_t x);

/* ---- functions this module calls ---- */
extern void ring_post_pend_c38_idx_img(uint16_t a);

/* ---- functions defined in this module ---- */
void config_blk_b340_wr_flagged(uint8_t x);
void config_blk_b2dc_wr_flagged(uint8_t x);

void config_blk_b340_wr_flagged(uint8_t x)
{
    ui_cardslot_flags.b.lo |= 2;
    ring_post_pend_c38_idx_img(x);
    if (!call_stats_record_ptr.w)
        config_blk_b340_init_cksum();
    call_stats_close_time_calc(timer_now.raw, x);
    timer_slot_start(TASK_UPTIME, 0x10, 0x10, timer_now.raw, 0, 0);
}

void config_blk_b2dc_wr_flagged(uint8_t x)
{
    ui_cardslot_flags.b.lo |= 4;
    ring_post_pending_class25(x);
    if (!rec_b2d2_hdr.w)
        config_blk_b2dc_init_cksum();
    stats_close_time_fixed_args(timer_now.raw, x);
    timer_slot_start(TASK_UPTIME, 0x20, 0x10, timer_now.raw, 0, 0);
}
