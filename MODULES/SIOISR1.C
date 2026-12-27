/* SIOISR1.C -- ASCI1 status ISR, error/rx hook calls and active/idle handler install.
 * 1 C function(s), 9 assembly routine(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_uart1_idle_handlers_on_reset
	.public	_UART1_INSTALL_ACTIVE_HANDLERS
	.public	_uart1_install_idle_handlers
#endasm

#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

#include "RTCCAL.H"
#include "SIOISR1.H"

/* ---- functions this module calls ---- */
extern uint8_t date_leap_year_offset(uint8_t year);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
void uart1_install_idle_handlers(void);
void asci1_rx_idle_handler(void);
void asci1_tx_idle_handler(void);

/* asci_stat1_isr (00:6f15) -- hand assembly, ASM\SIOISR1.ASI */
#asm
	.cseg
	.include	"ASM\SIOISR1.ASI"
#endasm

/* asci1_rx_vec_call (00:6f30): ROM: 00:6f30 (2.11 asci_err_hook_call @6e98) -- ASCI1 receive/error status: jump through the rx vect -- hand assembly, ASM\SIOISR_2.ASI */
#asm
	.cseg
	.include	"ASM\SIOISR_2.ASI"
#endasm

/* asci1_rx_idle_handler (00:6f34): hand-written routine in ASM\SIOISR_3.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
void asci1_rx_idle_handler()
{
#asm
	.include	"ASM\SIOISR_3.ASI"
#endasm
}

/* asci1_rx_active_handler (00:6f3c): ROM: 00:6f3c -- rx vector body while uart1 is open: the RDR1 byte goes to the uart1 receive path -- hand assembly, ASM\SIOISR_4.ASI */
#asm
	.cseg
	.include	"ASM\SIOISR_4.ASI"
#endasm

/* asci1_tx_vec_call (00:6f44): ROM: 00:6f44 (2.11 asci_rx_hook_call @6ebc) -- ASCI1 transmit-ready status: jump through the tx vect -- hand assembly, ASM\SIOISR_5.ASI */
#asm
	.cseg
	.include	"ASM\SIOISR_5.ASI"
#endasm

/* asci1_tx_idle_handler (00:6f48): hand-written routine in ASM\SIOISR_6.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
void asci1_tx_idle_handler()
{
#asm
	.include	"ASM\SIOISR_6.ASI"
#endasm
}

/* asci1_tx_active_handler (00:6f4c): ROM: 00:6f4c -- tx vector body while uart1 is open: next byte of the uart1 transmit buffer -- hand assembly, ASM\SIOISR_7.ASI */
#asm
	.cseg
	.include	"ASM\SIOISR_7.ASI"
#endasm

/* uart1_install_active_handlers (00:6f50) -- hand assembly, ASM\SIOISR_8.ASI */
#asm
	.cseg
	.include	"ASM\SIOISR_8.ASI"
#endasm

/* extra public names on the next item's entry (the ROM has one veneer per name) */
#asm
_uart1_idle_handlers_on_reset::
#endasm

void uart1_install_idle_handlers(void)
{
    asci1_tx_vec_c054 = asci1_tx_idle_handler;
    asci1_rx_vec_c052 = asci1_rx_idle_handler;
}

/* asci_hook_table_init (00:6f6e) -- hand assembly, ASM\SIOISR_9.ASI */
#asm
	.cseg
	.include	"ASM\SIOISR_9.ASI"
#endasm
