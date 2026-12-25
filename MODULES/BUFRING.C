/* BUFRING.C -- Ring buffer push/pop byte, a gap block and port_in helper.
 * Window 03, logical 6258-632C; 0 C function(s), 6 assembly routine(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_IO_PORT_STORE_BYTE
	.public	_RING_HAS_ROOM_U8
	.public	_RINGBUF_POP_BYTE
	.public	_RINGBUF_PUSH_BYTE_STKARG
	.public	_RINGBUF_PUSH_BYTE
#endasm

/* b03_gap_6258 (03:6258) -- hand assembly, ASM\BUFRING.ASI */
#asm
	.cseg
	.include	"ASM\BUFRING.ASI"
#endasm

/* ringbuf_pop_byte (03:6298) -- hand assembly, ASM\BUFRIN_2.ASI */
#asm
	.cseg
	.include	"ASM\BUFRIN_2.ASI"
#endasm

/* ringbuf_push_byte_stkarg (03:62cb) -- hand assembly, ASM\BUFRIN_3.ASI */
#asm
	.cseg
	.include	"ASM\BUFRIN_3.ASI"
#endasm

/* ringbuf_push_byte (03:62db) -- hand assembly, ASM\BUFRIN_4.ASI */
#asm
	.cseg
	.include	"ASM\BUFRIN_4.ASI"
#endasm

/* io_port_store_byte (03:6312): ROM: 03:6312 (was b03_gap_6312) -- hand assembly, ASM\BUFRIN_5.ASI */
#asm
	.cseg
	.include	"ASM\BUFRIN_5.ASI"
#endasm

/* port_in (03:6327) -- hand assembly, ASM\BUFRIN_6.ASI */
#asm
	.cseg
	.include	"ASM\BUFRIN_6.ASI"
#endasm
