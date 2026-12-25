/* HWINIT.C -- Hardware init: clears RAM at startup (hw_init_clear_ram).
 * Window 00, logical 5000-5082; 0 C function(s), 1 assembly routine(s).
 */
/* hw_init_clear_ram (00:5000) -- hand assembly, ASM\HWINIT.ASI */
#asm
	.cseg
	.include	"ASM\HWINIT.ASI"
#endasm
