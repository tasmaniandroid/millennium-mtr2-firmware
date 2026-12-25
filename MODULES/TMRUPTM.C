/* TMRUPTM.C -- Uptime tick service and EEPROM commit delay.
 * Window 00, logical 6391-6402; 0 C function(s), 2 assembly routine(s).
 */
/* uptime_tick_service (00:6391) -- hand assembly, ASM\TMRUPTM.ASI */
#asm
	.cseg
	.include	"ASM\TMRUPTM.ASI"
#endasm

/* eeprom_commit_delay (00:63fa) -- hand assembly, ASM\TMRUPT_2.ASI */
#asm
	.cseg
	.include	"ASM\TMRUPT_2.ASI"
#endasm
