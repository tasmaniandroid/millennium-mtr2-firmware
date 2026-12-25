/* CALRTINI.C -- Gap block and call route buffers init.
 * Window 2a, logical 6D23-6DCB; 2 C function(s).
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
#include "CALRTINI.H"





/* ---- functions this module calls ---- */
extern void *memset_alt(void *d, uint8_t v, uint16_t n);

/* ---- functions defined in this module ---- */
void b2a_gap_6d23(uint16_t param_1);
void call_route_buffers_init(void);

void b2a_gap_6d23(uint16_t param_1) { (void)param_1; }

void call_route_buffers_init(void)
{
    memset_alt(dial_digit_save_buf, 0, 0x34);
    dial_digit_save_head_ptr = 0x94f6;
    memset_alt(dial_digit_buf, 0, 0x34);
    memset_alt(dial_class_entry_buf, 0, 0x34);
    *(volatile uint16_t *)&dial_digit_cursor = 0x94ba;
    call_digits_fed_count = 0;
    call_class_a.type = 0x2f;
    call_class_a.flags = 0;
    call_class_a.status = 0;
    call_class_a.w4 = 0;
    call_route_hdr.call_state_9445 = 0x2f;
    call_route_hdr.dial_byte_9444 = 0;
    ((uint8_t *)&call_route_hdr)[0] = 0;
    call_dial_rec_byte = 0x2f;
    memset_alt(route_triple_a, 0, 6);
    memset_alt(&dial_match_flags, 0, 0x17);
    line_rec_cur_ptr.w = 0xa5b3;
    dialstr_parse_done_flag = 0;
    call_msg_digit_buf.line_flags_93cc = 0;
}
