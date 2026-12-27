/* ASCI1IO.C -- ASCI1 register/interrupt level: ring pointer init, tx next byte, rx ISR byte, rx hook countdown/idle bodies, configure.
 * 0 C function(s), 7 assembly routine(s).
 */
/* uart1_ring_pointers_init (00:6f72): ROM: 00:6f07 (was b00_gap_6f07) -- hand assembly, ASM\ASCI1IO.ASI */
#asm
	.cseg
	.include	"ASM\ASCI1IO.ASI"
#endasm

/* asci1_tx_next_byte (00:6fd7) -- hand assembly, ASM\ASCI1I_2.ASI */
#asm
	.cseg
	.include	"ASM\ASCI1I_2.ASI"
#endasm

/* asci_hook_countdown_call (00:7007) -- hand assembly, ASM\ASCI1I_3.ASI */
#asm
	.cseg
	.include	"ASM\ASCI1I_3.ASI"
#endasm

/* asci1_hook_idle (00:701e): ROM: 00:701e (2.11 b00_gap_6fb3 @6fb3) -- the two bodies of the uart1 rx hook vector (ram_word_c08e, -- hand assembly, ASM\ASCI1I_4.ASI */
#asm
	.cseg
	.include	"ASM\ASCI1I_4.ASI"
#endasm

/* asci1_rx_isr_byte (00:7030): the original declared this same-bank function extern; SLINK emits a veneer entry for it (ROM veneer  -- hand assembly, ASM\ASCI1I_5.ASI */
#asm
	.cseg
	.include	"ASM\ASCI1I_5.ASI"
#endasm

/* asci1_configure (00:70bd) -- hand assembly, ASM\ASCI1I_6.ASI */
#asm
	.cseg
	.include	"ASM\ASCI1I_6.ASI"
#endasm

/* b00_gap_708f (00:70fa) -- hand assembly, ASM\ASCI1I_7.ASI */
#asm
	.cseg
	.include	"ASM\ASCI1I_7.ASI"
#endasm
