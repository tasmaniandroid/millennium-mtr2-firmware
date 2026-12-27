/* VFDPORT.C -- VFD port primitives: data byte write, cursor write and status read on port 60h with the latch-42h select/strobe bits; 20-byte fill helper.
 * 0 C function(s), 4 assembly routine(s).
 */
/* vfd_write_byte (03:5f54) -- hand assembly, ASM\VFDPORT.ASI */
#asm
	.cseg
	.include	"ASM\VFDPORT.ASI"
#endasm

/* vfd_write_cursor (03:5f67) -- hand assembly, ASM\VFDPOR_2.ASI */
#asm
	.cseg
	.include	"ASM\VFDPOR_2.ASI"
#endasm

/* vfd_status_read (03:5f7a) -- hand assembly, ASM\VFDPOR_3.ASI */
#asm
	.cseg
	.include	"ASM\VFDPOR_3.ASI"
#endasm

/* mem_fill_20_from_first (03:5f8e): ROM: 03:6a6e (was b03_gap_6a6e) -- hand assembly, ASM\VFDPOR_4.ASI */
#asm
	.cseg
	.include	"ASM\VFDPOR_4.ASI"
#endasm
