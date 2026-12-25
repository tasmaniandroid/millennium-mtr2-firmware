/* CDRRESET.C -- CDR accumulated fields reset; cDR flag filter. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 39, logical 746D-75C3; 2 C function(s).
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



#include "CPUZ180.H"                 /* di()/ei()/outp() _asm intrinsics */
#include "NCCSESS.H"


/* ---- functions this module calls ---- */
extern void * memset();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
uint8_t cdr_flag_filter(uint8_t pay_type);
void cdr_accum_fields_reset(uint8_t flags);

uint8_t cdr_flag_filter(uint8_t pay_type)
{
    return (pay_type == 0x63 || pay_type == 0x83 || pay_type == 0xa3 ||
            pay_type == 0xb3 || pay_type == 0x33) ? 1 : 0;
}

void cdr_accum_fields_reset(uint8_t flags)
{
    uint8_t v;
    if (flags & 4) {
        if (call_mode_sel_code == 0xff) {
            if (call_route_index_sel == 0xff)
                v = rate_triple_0.f.cdr_accum_byte_cfg;
            else
                v = call_route_index_sel;
        } else
            v = call_mode_sel_code;
        if (dial_pack_flag_953f == 0)
            cdr_accum_state_flags = 0;
        else
            cdr_accum_state_flags = 1;
        cdr_call_record_byte = v;
        memset(dial_digits.raw, 0xee, 10);
        call_charge_accum_a = 0;
        call_charge_accum_b = 0;
    }
    if (flags & 2) {
        if (dial_pack_flag_953f == 0) {
            cdr_accum_state_flags = 0;
            memset(cdr_card_digits_rec, 0xee, 12);
            memset(cdr_card_bin_rec.raw, 0, 2);
            memset(cdr_card_bin_rec.f.cdr_swipe_byte_rec, 0, 2);
        } else {
            cdr_accum_state_flags = 1;
            memset(cdr_card_digits_rec, 0, 20);
        }
        memset(card_digits, 0xee, 10);
        memset(card_swipe_field_buf, 0xee, 20);
        call_setup_sel_index = 0;
        memset(auth_stage, 0, 8);
    }
    if (flags & 1)
        call_charge_seq_counter = seq_counter_next_nonzero();
}
