/* CPUZ180.H -- provenance: the Softools Cross-C SC180 vendor header ("Copyright 1991-1992 Softools, Inc.",
 * as in the DOS SC180 kit's INCLUDE\CPUZ180.H), shipped because the modules use its port and interrupt
 * macros. One change from the vendor text: in0()/out0() emit the Z180 instructions in0 a,(PORT) /
 * out0 (PORT),a with the port NAME stringized (the ROM's I/O idiom), where the vendor macros go through
 * BC with in a,(c) / out (c),a. Not part of the reconstructed firmware source. */
/*
	cpuz180.h	- Supports Z180/64180 CPU specific functions.

	Softools Control Cross-C ANSI C Compiler.
	Copyright 1991-1992 Softools, Inc.	All rights reserved.

*/

#ifndef _CPUZ180
#ifdef	_CPUZ80
#error Can't #include cpuz80.h and cpuz180.h
#endif
#define _CPUZ180
#ifndef _STDIO
#include <STDIO.H>
#endif

/*	Macros to enable and disable interrupts 	*/

#define enable()		_asm ("\tei")
#define ei()			_asm ("\tei")
#define disable()       _asm ("\tdi")
#define di()			_asm ("\tdi")

/*	Macros for port I/O accesses		*/

#define inp(__addr) 		(_asm ( _BC = (unsigned) (__addr),\
									"\tin\ta,(c)", _A))

#define outp(__addr, __data) _asm ( _A = (unsigned char) (__data),\
									_BC = (unsigned) (__addr),\
									"\tout\t(c),a" )

#define in0(__addr) (_asm ( "	in0	a,(" #__addr ")", _A ))

#define out0(__addr, __data) _asm ( _A = (unsigned char)(__data), "	out0	(" #__addr "),a" )

/*	Macros for direct memory accesses		*/

#define memread(__addr) 	(* (char *) (__addr))

#define memwrite(__addr, __data) (* (char *) (__addr) = (__data))

/*	Other miscellaneous functions	 */

#define halt()			_asm ("\thalt")
#define slp()			_asm ("\tslp")
#define nop()			_asm ("\tnop")

#define im_0()			_asm ("\tim\t0")
#define im_1()			_asm ("\tim\t1")
#define im_2()			_asm ("\tim\t2")

#define memcopy(__dest, __src, __len) _asm (  _BC = __len, _DE = &__dest,\
										_HL = &__src, "ldir" )

//	Z180/64180 Processor I/O port mnemonics per Table 2.5.1, pg. 37, Doc #U77

#define IO_BASE 	0				//	Must be 0, 0x40, 0x80 or 0xC0

#define CNTLA0		0x00 + IO_BASE	// ASCI CR A Ch 0
#define CNTLA1		0x01 + IO_BASE	// ASCI CR A Ch 1
#define CNTLB0		0x02 + IO_BASE	// ASCI CR B Ch 0
#define CNTLB1		0x03 + IO_BASE	// ASCI CR B Ch 1
#define STAT0		0x04 + IO_BASE	// ASCI SR Ch 0
#define STAT1		0x05 + IO_BASE	// ASCI SR Ch 1
#define TDR0		0x06 + IO_BASE	// ASCI TDR Ch 0
#define TDR1		0x07 + IO_BASE	// ASCI TDR Ch 1
#define RDR0		0x08 + IO_BASE	// ASCI RDR Ch 0
#define RDR1		0x09 + IO_BASE	// ASCI RDR Ch 1

#define CNTR		0x0A + IO_BASE	// CSI/O CR
#define TRDR		0x0B + IO_BASE	// CSI/O TRDR

#define TMDR0L		0x0C + IO_BASE	// Timer DRL Ch 0
#define TMDR0H		0x0D + IO_BASE	// Timer DRH Ch 0
#define RLDR0L		0x0E + IO_BASE	// Timer RRL Ch 0
#define RLDR0H		0x0F + IO_BASE	// Timer RRH Ch 0
#define TCR 		0x10 + IO_BASE	// Timer CR
#define TMDR1L		0x14 + IO_BASE	// Timer DRL Ch 1
#define TMDR1H		0x15 + IO_BASE	// Timer DRH Ch 1
#define RLDR1L		0x16 + IO_BASE	// Timer RRL Ch 1
#define RLDR1H		0x17 + IO_BASE	// Timer RRH Ch 1

#define FRC 		0x18 + IO_BASE	// Counter

#define SAR0L		0x20 + IO_BASE	// DMA SARL Ch 0
#define SAR0H		0x21 + IO_BASE	// DMA SARH Ch 0
#define SAR0B		0x22 + IO_BASE	// DMA SARB Ch 0
#define DAR0L		0x23 + IO_BASE	// DMA SARL Ch 0
#define DAR0H		0x24 + IO_BASE	// DMA SARH Ch 0
#define DAR0B		0x25 + IO_BASE	// DMA SARB Ch 0
#define BCR0L		0x26 + IO_BASE	// DMA BCRL Ch 0
#define BCR0H		0x27 + IO_BASE	// DMA BCRH Ch 0
#define MAR1L		0x28 + IO_BASE	// DMA MARL Ch 1
#define MAR1H		0x29 + IO_BASE	// DMA MARH Ch 1
#define MAR1B		0x2A + IO_BASE	// DMA MARB Ch 1
#define IAR1L		0x2B + IO_BASE	// DMA IARL Ch 1
#define IAR1H		0x2C + IO_BASE	// DMA IARH Ch 1
#define BCR1L		0x2E + IO_BASE	// DMA BCRL Ch 1
#define BCR1H		0x2F + IO_BASE	// DMA BCRH Ch 1
#define DSTAT		0x30 + IO_BASE	// DMA SR
#define DMODE		0x31 + IO_BASE	// DMA MR
#define DCNTL		0x32 + IO_BASE	// DMA Wait CR

#define IL			0x33 + IO_BASE	// Int Vec L
#define ITC 		0x34 + IO_BASE	// Int/Trap CR

#define RCR 		0x36 + IO_BASE	// Refresh CR

#define CBR 		0x38 + IO_BASE	// MMU CBR
#define BBR 		0x39 + IO_BASE	// MMU BBR
#define CBAR		0x3A + IO_BASE	// MMU CBAR

#define OMCR		0x3E + IO_BASE	// I/O OMCR
#define ICR 		0x3F + IO_BASE	// I/O CR

//	Z180/64180 processor specific C function prototypes

void		install_ISR (	char _vec_num,
							void _int (*_isr) (void) );

void		init_serial (	char _channel,
							char _baud_rate,
							char _mode,
							char _protocol,
							char *_buffer,
							unsigned _size );

int 		serial_count(	char _channel );

void		dump_serial (	char _channel );

void		init_timer (	char _channel,
							unsigned _kilo_hertz,
							char _tics_sec,
							void _int (*_isr) (void));

void		on_off_timer (	char _channel,
							char _on_off  );

void		dma_copy (		unsigned long _dst,
							unsigned long _src,
							unsigned _size	);

//  Function Parameter Definitions - DO NOT CHANGE THESE!!!

//  Baud Rates for init_serial

#define BR_38400	0
#define BR_19200	1
#define BR_9600 	2
#define BR_4800 	3
#define BR_2400 	4
#define BR_1200 	5
#define BR_600		6

//	Modes for data bits, parity, and stop bits

#define M_7 		0x00			// 7 data bits
#define M_8 		0x04			// 8 data bits

#define M_1 		0x00			// 1 stop bit
#define M_2 		0x01			// 2 stop bits

#define M_N 		0x00			// No parity
#define M_E 		0x02			// Even parity
#define M_O 		0x12			// Odd parity

#define P_X 		0x01			// X-ON/X-OFF protocol
#define P_B 		0x00			// Binary protocol
#define P_ECHO		0x02			// Echo all input
#define P_ADDCR 	0x04			// Add CR before LF

//  FILE pointers for printf or scanf from either serial port.

#define SERIAL0 	(&_SERIAL[0])
#define SERIAL1 	(&_SERIAL[1])
extern FILE 		_SERIAL[2];

/*	Positions in _interrupt_vectors for various ISR addresses.	These
	MUST be used when calling install_ISR for the appropriate handler
	to be installed for the correct interrupt source.

	WARNING: The use MODE1_VEC and NMI_VEC is used just to keep the
	interface to install_ISR consistent.  In order to make the fixed
	vectors at 38h and 66h adjustable at runtime (install_ISR's
	function), the following code MUST be used in CTART.ASM:

;
;  Direct Mode 1 and NMI interrupts to vectors in RAM.
;
	.org	38h
	jp	__mode_1_vector
;
	.org	66h
	jp	__nmi_vector
;
	.bseg
__mode_1_vector::ds  3		; Mode 1 vector in RAM
__nmi_vector::	 ds  3		; NMI vector in RAM

	install_ISR will set these vectors to jump to your installed
	handler.  No registers or flags will be effected by this method,
	but a 2-jump overhead is added to the interrupt response time.	Note
	that RST 38 instructions can be used to simulate real interrupts if
	install_ISR is used to install a handler for RST38_VEC.  Normally,
	one would "hard code" the vectors to known C functions.  install_ISR
	provides a method for using different ISR handlers selectable at
	runtime.
*/


#define INT1_VEC		0
#define INT2_VEC		1
#define PRT0_VEC		2
#define PRT1_VEC		3
#define DMA0_VEC		4
#define DMA1_VEC		5
#define CSIO_VEC		6
#define ASCI0_VEC		7
#define ASCI1_VEC		8
#define MAX_VEC 		9
#define MODE1_VEC		MAX_VEC
#define RST38_VEC		MAX_VEC
#define NMI_VEC 		10

#endif
