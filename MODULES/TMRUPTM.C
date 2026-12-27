/* TMRUPTM.C -- Uptime tick service and EEPROM commit delay.
 * 0 C function(s), 3 assembly routine(s).
 */
/* uptime_tick_service (00:6388) -- hand assembly, ASM\TMRUPTM.ASI */
#asm
	.cseg
	.include	"ASM\TMRUPTM.ASI"
#endasm

/* eeprom_commit_delay (00:63f7) -- hand assembly, ASM\TMRUPT_2.ASI */
#asm
	.cseg
	.include	"ASM\TMRUPT_2.ASI"
#endasm

/* delay_loop_hl (00:6400): ROM: 00:6403 (was b00_gap_6403) -- hand assembly, ASM\TMRUPT_3.ASI */
#asm
	.cseg
	.include	"ASM\TMRUPT_3.ASI"
#endasm
