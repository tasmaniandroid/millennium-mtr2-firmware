/* CALRTINI.C -- Gap block and call route buffers init.
 * 1 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

#include <STRING.H>

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void call_route_buffers_init(void);

void call_route_buffers_init(void)
{
    memset(dial_digit_save_buf, 0, 0x34);
    dial_digit_save_head_ptr = RA_dial_digit_save_buf;
    memset(dial_digit_buf, 0, 0x34);
    memset(dial_class_entry_buf, 0, 0x34);
    *(volatile uint16_t *)&dial_digit_cursor = RA_dial_digit_buf;
    call_digits_fed_count = 0;
    call_class_a.type = 0x2f;
    call_class_a.flags = 0;
    call_class_a.status = 0;
    call_class_a.w4 = 0;
    call_route_hdr.call_state_9445 = 0x2f;
    call_route_hdr.dial_byte_9444 = 0;
    ((uint8_t *)&call_route_hdr)[0] = 0;
    call_dial_rec_byte = 0x2f;
    memset(route_triple_a, 0, 6);
    memset(&dial_match_flags, 0, 0x17);
    line_rec_cur_ptr.w = RA_route_entry_pool;
    dialstr_parse_done_flag = 0;
    call_msg_digit_buf.line_flags_93cc = 0;
}
