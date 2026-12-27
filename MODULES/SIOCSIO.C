/* SIOCSIO.C -- CSIO serial bus: idle signal, state reset, bus release/abort, P40 bit7 pulse step.
 * 1 C function(s), 11 assembly routine(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CARD.H"
#include "EEPROM.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "SIOCSIO.H"

struct ptab;

struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void csio_abort_reset(void);
void csio_state_reset(void);
void csio_release_bus(void);

/* sig929d_clear_bits (03:5b6a): ROM: 03:664a (was b03_gap_664a) -- hand assembly, ASM\SIOCSIO.ASI */
#asm
	.cseg
	.include	"ASM\SIOCSIO.ASI"
#endasm

/* sysflag_929d_set_mask_bit3 (03:5ba5) -- hand assembly, ASM\SIOCSI_2.ASI */
#asm
	.cseg
	.include	"ASM\SIOCSI_2.ASI"
#endasm

/* csio_idle_signal_80 (03:5bbd) -- hand assembly, ASM\SIOCSI_3.ASI */
#asm
	.cseg
	.include	"ASM\SIOCSI_3.ASI"
#endasm

/* call_input_pending_dec (03:5bd0) -- hand assembly, ASM\SIOCSI_4.ASI */
#asm
	.cseg
	.include	"ASM\SIOCSI_4.ASI"
#endasm

/* csio_state_reset (03:5bda): hand-written routine in ASM\SIOCSI_5.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
void csio_state_reset()
{
#asm
	.include	"ASM\SIOCSI_5.ASI"
#endasm
}

/* csio_release_bus (03:5bea): hand-written routine in ASM\SIOCSI_6.ASI, given a C definition here so the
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

/* csio_p40_bit7_pulse_step (03:5c11) -- hand assembly, ASM\SIOCSI_7.ASI */
#asm
	.cseg
	.include	"ASM\SIOCSI_7.ASI"
#endasm

/* csio_peer_link_fsm (03:5c49) -- hand assembly, ASM\SIOCSI_8.ASI */
#asm
	.cseg
	.include	"ASM\SIOCSI_8.ASI"
#endasm

/* csio_transfer_isr (03:5d26) -- hand assembly, ASM\SIOCSI_9.ASI */
#asm
	.cseg
	.include	"ASM\SIOCSI_9.ASI"
#endasm

/* csio_transfer_step (03:5d2f) -- hand assembly, ASM\SIOCS_10.ASI */
#asm
	.cseg
	.include	"ASM\SIOCS_10.ASI"
#endasm

/* b03_gap_68a2 (03:5dc2) -- hand assembly, ASM\SIOCS_11.ASI */
#asm
	.cseg
	.include	"ASM\SIOCS_11.ASI"
#endasm
