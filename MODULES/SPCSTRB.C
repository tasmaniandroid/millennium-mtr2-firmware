/* SPCSTRB.C -- Speech phrase strobe.
 * Window 24, logical 673A-679C; 1 C function(s).
 */
#include "TYPES.H"
#include "TIMERREQ.H"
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
#include "PROMPT.H"
#include "BUFRING.H"
#include "KTIME.H"
#include "NCCSESS.H"
#include "SPCITC.H"
#include "SPCSTRB.H"







#undef diag_inc_thunk

#define diag_inc_thunk(a) ncc_diag_inc((uint16_t *)(uintptr_t)(a))




/* ---- functions this module calls ---- */
extern void __ei_keep(void);

/* ---- functions defined in this module ---- */
void speech_phrase_strobe(void);

void speech_phrase_strobe(void)
{
    msg_table_out_ptr.w = 0x9142;
    irq_disable();
    io_port_store_byte(0x40, (uint8_t)(port40_out_shadow & 0xf7));
    io_port_store_byte(0x42, eeprom_ctrl_shadow =
                 (uint8_t)((eeprom_ctrl_shadow & 0xf0) | (speech_port40_latch_lo & 0x0f)));
    io_port_store_byte(0x40, port40_out_shadow |= 0x08);
    io_port_store_byte(0x61, speech_port40_latch_b);
    __ei_keep();
    itc_enable_int0();
}
