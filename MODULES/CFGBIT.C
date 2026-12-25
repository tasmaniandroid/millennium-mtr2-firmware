/* CFGBIT.C -- Config aac7 bit tests.
 * Window 72, logical 6E57-6E72; 2 C function(s).
 */

#include "TYPES.H"
#include "TCB.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "DESCBLK.H"
#include "PCHANQ.H"
#include "CFGTYPE.H"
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
