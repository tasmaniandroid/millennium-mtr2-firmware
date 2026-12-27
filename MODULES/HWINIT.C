/* HWINIT.C -- Hardware init: clears RAM at startup (hw_init_clear_ram).
 * 0 C function(s), 1 assembly routine(s).
 */
/* hw_init_clear_ram (00:5000): ROM: 00:5000-50b5 -- boot hardware init (2.12): the 2.11 body without the far hook-vector store and  -- hand assembly, ASM\HWINIT.ASI */
#asm
	.cseg
	.include	"ASM\HWINIT.ASI"
#endasm
