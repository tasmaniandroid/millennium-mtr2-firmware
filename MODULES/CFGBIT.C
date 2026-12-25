/* CFGBIT.C -- Config aac7 bit tests.
 * Window 72, logical 6E57-6E72; 2 C function(s).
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




#include <STRING.H>



#undef rhw_hdr

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
uint8_t cfg_aac7_bits12_test(void);
uint8_t cfg_aac7_bit0_test(void);

uint8_t cfg_aac7_bits12_test(void)
{
    if (rate_msg_option_flags & 6) return 1;
    return 0;
}

uint8_t cfg_aac7_bit0_test(void)
{
    if (rate_msg_option_flags & 1)
        return 1;
    return 0;
}
