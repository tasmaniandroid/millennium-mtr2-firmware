/* CALSLOT.C -- Line-record plain test, slot start/busy check; call slot select. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 2a, logical 6B6F-6D22; 3 C function(s).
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
#include "UI.H"
#include "CALREC.H"
#include "CALSLOT.H"
#include "DIAVALID.H"
#include "DIGPACK.H"
#include "EVTMORE.H"
#include "KSCHED.H"
#include "MSGQ.H"





/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
uint8_t call_line_rec_plain_test(uint8_t v);
void call_slot_start_or_busy_context(uint8_t slot);
void call_line_slot_select_start(uint16_t flags, uint8_t slot);

uint8_t call_line_rec_plain_test(uint8_t v)
{
    if ((line_records.rows[v][3] >> 4) == 0) {
        if (line_records.rows[v][0] & 0x40)
            return 0;
        return 1;
    }
    return 0;
}

void call_slot_start_or_busy_context(uint8_t slot)
{
    if (line_records.rows[slot][0] & 0x40)
        context_push(0x10, 2, 0);
    else {
        nibble_unpack(line_records.rows[slot] + 3, dial_digit_cursor, 0x10);
        route_dig_merge_flags(dial_digit_cursor, 3);
        event_need_more();
    }
}

void call_line_slot_select_start(uint16_t flags, uint8_t slot)
{
    if (flags & 2) {
        ui_call_screen_tab_index = slot;
        call_line_rec_in_use = 1;
        if (line_records.rows[ui_call_screen_tab_index][0] & 0x40) {
            context_push(0x10, 2, 0);
            call_flags_9466 |= 4;
            call_slot_busy_check();
            return;
        }
        dial_digit_cursor = dial_digit_buf;
        nibble_unpack(line_records.rows[ui_call_screen_tab_index = slot] + 3, dial_digit_cursor, 0x10);
        if (line_records.rows[ui_call_screen_tab_index][0] & 4) {
            call_flags_a |= 8;
            context_push(0x10, 1, 0);
            call_msg_digit_buf.call_route_step_idx = 3;
            dialstr_stack_top_check(0x30, dial_digit_cursor);
        } else {
            call_flags_9466 |= 4;
            context_push(0x10, 2, 0);
        }
    }
    if (flags & 4)
        dialstr_stack_top_check(0x210, dial_digit_cursor);
}
