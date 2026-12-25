/* SPCITC.C -- ITC INT0 enable/disable and speech queue drain step.
 * Window 03, logical 65D9-6649; 2 C function(s), 1 assembly routine(s).
 */
/* Z180 port numbers for the in0/out0 intrinsics */
#asm
ITC	.equ	034h
#endasm

#include "TYPES.H"
#include "TCB.H"
#include "SLOTTAB.H"
#include "REC33.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "PCHANREC.H"
#include "NCCRING.H"
#include "NCCQUEUE.H"
#include "DESCBLK.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "PMSG.H"
#include "PCHANQ.H"
#include "NVHDR.H"
#include "NCCRECS.H"
#include "NCCPROV.H"
#include "NCCFRAME.H"
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "NCC.H"
#include "UI.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "Z180.H"
#include "KTIME.H"










/* ---- functions this module calls ---- */
extern void __ei_keep(void);

/* ---- functions defined in this module ---- */
void itc_enable_int0(void);
void itc_disable_int0(void);

void itc_enable_int0(void)
{
    irq_disable();
    IO_SET(ITC, 0x01);
    __ei_keep();
}

void itc_disable_int0(void)
{
    irq_disable();
    IO_CLR(ITC, 0x01);
    __ei_keep();
}

/* speech_queue_drain_step (03:65f7) -- hand assembly, ASM\SPCITC.ASI */
#asm
	.cseg
	.include	"ASM\SPCITC.ASI"
#endasm
