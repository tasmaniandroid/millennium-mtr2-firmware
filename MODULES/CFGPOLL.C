/* CFGPOLL.C -- CDR pending poll, timer status poll and config block checksum init.
 * 4 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "NCCRING.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCPROV.H"
#include "CDRRECT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

#include "CDRSUM.H"

#include <STRING.H>

/* prototypes from CFGPOLL.H, KUTIL.H, RNGREC.H, TMRSLOT.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void index_image_rebuild_seal(void);

/* ---- functions this module calls ---- */
extern uint16_t  ring_poll_pending_flush();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void  ring_reset_desc_state();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint8_t sum8_buf(uint8_t *p, uint16_t n);
extern uint8_t timer_slot_start(uint8_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t e, uint32_t *f);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
uint8_t cdr_list_pending_poll(void);
uint8_t poll_72_timer_status_out(int16_t *a, uint8_t *b);
void config_blk_b340_init_cksum(void);
void config_blk_b2dc_init_cksum(void);

uint8_t cdr_list_pending_poll(void)
{
    if (ring_poll_pending_flush(cdr_list_ring.raw))
        cdr_summary_by_req(1);
    ring_reset_desc_state(cdr_list_ring.raw);
    ncc_cdr_pending_bits &= 0xfc;
    if (cdr_list_ring.f.stored.s || prov_checksum_shadow.l != provision_table_checksum.ram_86b2.l)
        return 1;
    return 0;
}

uint8_t poll_72_timer_status_out(int16_t *a, uint8_t *b)
{
    uint8_t r;
    *a = 0;
    if (ring_poll_pending_flush(cdr_list_ring.raw))
        cdr_summary_by_req(1);
    ring_reset_desc_state(cdr_list_ring.raw);
    if (cdr_list_ring.f.stored.s) {
        *a = 0x35;
        *b = 1;
        r = 0;
    } else {
        *b = 0;
        r = 1;
    }
    return r;
}

void config_blk_b340_init_cksum(void)
{
    call_stats_record_ptr.w = 0;
    memset((call_stats_record_buf.raw + 1), 0, 0x51);
    call_stats_record_buf.raw[1] = 0x38;
    memcpy((call_stats_record_buf.raw + 2), rtc_date_time_bytes.raw, 6);
    call_stats_record_buf.raw[0] = sum8_buf((call_stats_record_buf.raw + 1), 0x51);
    call_stats_record_ptr.w = RA_call_stats_record_buf;
    index_image_valid = 0;
    index_image_rebuild_seal();
    ui_cardslot_flags.b.lo &= 0xfd;
}

void config_blk_b2dc_init_cksum(void)
{
    rec_b2d2_hdr.w = 0;
    memset(&startup_rec_b2db_buf[1], 0, 0x63);
    startup_rec_b2db_buf[1] = 0x25;
    memcpy(&startup_rec_b2db_buf[2], rtc_date_time_bytes.raw, 6);
    startup_rec_b2db_buf[0] = sum8_buf(&startup_rec_b2db_buf[1], 0x63);
    rec_b2d2_hdr.w = RA_startup_rec_b2db_buf;
    ui_cardslot_flags.b.lo &= 0xfb;
}
