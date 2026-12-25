/* DMASTOP.C -- DMA0 stop and DMA1 stop-and-post.
 * Window 03, logical 6936-6959; 0 C function(s), 2 assembly routine(s).
 */
/* dma0_stop (03:6936) -- hand assembly, ASM\DMASTOP.ASI */
#asm
	.cseg
	.include	"ASM\DMASTOP.ASI"
#endasm

/* dma1_stop_post (03:6944) -- hand assembly, ASM\DMASTO_2.ASI */
#asm
	.cseg
	.include	"ASM\DMASTO_2.ASI"
#endasm
