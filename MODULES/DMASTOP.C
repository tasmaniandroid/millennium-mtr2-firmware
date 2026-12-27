/* DMASTOP.C -- DMA0 stop and DMA1 stop-and-post.
 * 0 C function(s), 2 assembly routine(s).
 */
/* dma0_stop (03:5e56) -- hand assembly, ASM\DMASTOP.ASI */
#asm
	.cseg
	.include	"ASM\DMASTOP.ASI"
#endasm

/* dma1_stop_post (03:5e64) -- hand assembly, ASM\DMASTO_2.ASI */
#asm
	.cseg
	.include	"ASM\DMASTO_2.ASI"
#endasm
