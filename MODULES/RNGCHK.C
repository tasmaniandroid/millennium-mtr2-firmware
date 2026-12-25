/* RNGCHK.C -- CDR ring room check and ring flush-allowed check.
 * Window 72, logical 6F46-6F9C; 2 C function(s).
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
#include "DT6.H"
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
#include "NVSTORE.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "CALTEST.H"
#include "RNGCHK.H"




#include <STRING.H>



#undef rhw_hdr

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
uint8_t cdr_ring_has_room_for_two(void);
uint8_t call_ring_flush_allow_chk(void);

uint8_t cdr_ring_has_room_for_two(void)
{
    uint8_t r = 0;
    if ((int16_t)(cdr_list_ring.f.stored.u + 2) <= (int16_t)cdr_list_ring.f.capacity.u)
        r = 1;
    return r;
}

uint8_t call_ring_flush_allow_chk(void)
{
    uint8_t r = 0;
    if (call_state == 13) {
        if (!call_flag_9463_bit0_test())
            if (!call_mode_flags_bits4_5_any())
                if (!is_dial_mode_8())
                    r = 1;
    }
    return r;
}
