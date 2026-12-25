/* SIOISR1.C -- ASCI1 status ISR, error/rx hook calls and active/idle handler install.
 * Window 00, logical 6E7D-6F02; 1 C function(s), 6 assembly routine(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_uart1_idle_handlers_on_reset
	.public	_UART1_INSTALL_ACTIVE_HANDLERS
	.public	_uart1_install_idle_handlers
#endasm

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
#include "DT6.H"
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "Z180.H"









#include "CPUZ180.H"
#include "RTCCAL.H"
#include "SIOISR1.H"












/* ---- functions this module calls ---- */
uint8_t date_leap_year_offset(uint8_t year);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
void uart1_install_idle_handlers(void);

/* asci_stat1_isr (00:6e7d) -- hand assembly, ASM\SIOISR1.ASI */
#asm
	.cseg
	.include	"ASM\SIOISR1.ASI"
#endasm

/* asci_err_hook_call (00:6e98) -- hand assembly, ASM\SIOISR_2.ASI */
#asm
	.cseg
	.include	"ASM\SIOISR_2.ASI"
#endasm

/* asci1_rx_idle_handler (00:6e9c): hand-written routine in ASM\SIOISR_3.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
void asci1_rx_idle_handler()
{
#asm
	.include	"ASM\SIOISR_3.ASI"
#endasm
}

/* asci_rx_hook_call (00:6ebc) -- hand assembly, ASM\SIOISR_4.ASI */
#asm
	.cseg
	.include	"ASM\SIOISR_4.ASI"
#endasm

/* b00_gap_6ec0 (00:6ec0): hand-written routine in ASM\SIOISR_5.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
void b00_gap_6ec0()
{
#asm
	.include	"ASM\SIOISR_5.ASI"
#endasm
}

/* uart1_install_active_handlers (00:6ee5) -- hand assembly, ASM\SIOISR_6.ASI */
#asm
	.cseg
	.include	"ASM\SIOISR_6.ASI"
#endasm

/* extra public names on the next item's entry (the ROM has one veneer per name) */
#asm
_uart1_idle_handlers_on_reset::
#endasm

void uart1_install_idle_handlers(void)
{
    asci1_tx_vec_c054 = b00_gap_6ec0;
    asci1_rx_vec_c052 = asci1_rx_idle_handler;
}
