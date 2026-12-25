/* CALTEST.C -- Call state/flag tests, return 0xFFFF stubs, a8b2 negative check.
 * Window 72, logical 6E73-6F45; 6 C function(s).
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
uint8_t call_state_is_1_or_13(void);
uint8_t is_dial_mode_8(void);
uint8_t call_mode_flags_test_0c_eq4(void);
uint8_t call_flag_9463_bit0_test(void);
uint8_t call_mode_flags_bits4_5_any(void);
uint8_t check_a8b2_negative(void);

uint8_t call_state_is_1_or_13(void)
{
    uint8_t r = 0;
    if (call_state == 1 || call_state == 13)
        r = 1;
    return r;
}

/* is_dial_mode_8: a is routine between call routines -- the ROM places it here (link order kept) */

uint8_t is_dial_mode_8(void)
{
    uint8_t r = 0;
    if ((call_route_hdr.call_state_9445 & 0x0f) == 8)
        r = 1;
    return r;
}

uint8_t call_mode_flags_test_0c_eq4(void)
{
    uint8_t r = 0;
    if ((call_state_mode_flags & 0x0c) == 4)
        r = 1;
    return r;
}

uint8_t call_flag_9463_bit0_test(void)
{
    if (call_flags_a & 1) return 1;
    return 0;
}

uint8_t call_mode_flags_bits4_5_any(void)
{
    uint8_t r = 0;
    if ((ui_prompt_mode_flags & 0x10) || (ui_prompt_mode_flags & 0x20))
        r = 1;
    return r;
}

uint8_t check_a8b2_negative(void)
{
    uint8_t r = 0;
    if (ui_prompt_elapsed.sl < (int32_t)prompt_threshold_hi_a8b2)
        r = 1;
    return r;
}
