/* SIOCSIO.C -- CSIO serial bus: idle signal, state reset, bus release/abort, P40 bit7 pulse step.
 * Window 03, logical 664A-6935; 1 C function(s), 11 assembly routine(s).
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
#include "UI.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "Z180.H"
#include "SIOCSIO.H"










/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void csio_abort_reset(void);

/* sig929d_clear_bits (03:664a): ROM: 03:664a (was b03_gap_664a) -- hand assembly, ASM\SIOCSIO.ASI */
#asm
	.cseg
	.include	"ASM\SIOCSIO.ASI"
#endasm

/* sysflag_929d_set_mask_bit3 (03:6685) -- hand assembly, ASM\SIOCSI_2.ASI */
#asm
	.cseg
	.include	"ASM\SIOCSI_2.ASI"
#endasm

/* csio_idle_signal_80 (03:669d) -- hand assembly, ASM\SIOCSI_3.ASI */
#asm
	.cseg
	.include	"ASM\SIOCSI_3.ASI"
#endasm

/* call_input_pending_dec (03:66b0) -- hand assembly, ASM\SIOCSI_4.ASI */
#asm
	.cseg
	.include	"ASM\SIOCSI_4.ASI"
#endasm

/* csio_state_reset (03:66ba): hand-written routine in ASM\SIOCSI_5.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
void csio_state_reset()
{
#asm
	.include	"ASM\SIOCSI_5.ASI"
#endasm
}

/* csio_release_bus (03:66ca): hand-written routine in ASM\SIOCSI_6.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
void csio_release_bus()
{
#asm
	.include	"ASM\SIOCSI_6.ASI"
#endasm
}

void csio_abort_reset(void)
{
    csio_state_reset();
    csio_release_bus();
}

/* csio_p40_bit7_pulse_step (03:66f1) -- hand assembly, ASM\SIOCSI_7.ASI */
#asm
	.cseg
	.include	"ASM\SIOCSI_7.ASI"
#endasm

/* csio_peer_link_fsm (03:6729) -- hand assembly, ASM\SIOCSI_8.ASI */
#asm
	.cseg
	.include	"ASM\SIOCSI_8.ASI"
#endasm

/* csio_transfer_isr (03:6806) -- hand assembly, ASM\SIOCSI_9.ASI */
#asm
	.cseg
	.include	"ASM\SIOCSI_9.ASI"
#endasm

/* csio_transfer_step (03:680f) -- hand assembly, ASM\SIOCS_10.ASI */
#asm
	.cseg
	.include	"ASM\SIOCS_10.ASI"
#endasm

/* b03_gap_68a2 (03:68a2) -- hand assembly, ASM\SIOCS_11.ASI */
#asm
	.cseg
	.include	"ASM\SIOCS_11.ASI"
#endasm
