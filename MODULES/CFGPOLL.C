/* CFGPOLL.C -- CDR pending poll, timer status poll and config block checksum init.
 * Window 57, logical 5000-5151; 4 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void  ring_reset_desc_state();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void index_image_rebuild_seal(void);
extern uint16_t  ring_poll_pending_flush();   /* K&R: this module's ROM code passes default-promoted arguments */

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
#include "EEPROM.H"
#include "CDR.H"
#include "CDRSUM.H"
#include "CFGPOLL.H"
#include "KUTIL.H"



/* ---- functions this module calls ---- */

extern void * memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void * memset();   /* K&R: this module's ROM code passes default-promoted arguments */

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
    call_stats_record_ptr.w = 0xb33f;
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
    rec_b2d2_hdr.w = 0xb2db;
    ui_cardslot_flags.b.lo &= 0xfb;
}
