/* HWBRDRET.C -- Board-init return stubs.
 * Window 06, logical 7D0F-7EDC; 2 C function(s).
 */
/* Z180 port numbers for the in0/out0 intrinsics */
#asm
CNTLA0	.equ	000h
CNTLB0	.equ	002h
#endasm

#include "TYPES.H"
#include "TIMERREQ.H"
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
#include "DT6.H"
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
#include "CARD.H"
#include "APDU.H"
#include "EEPROM.H"
#include "GLOBALS.H"
#include "Z180.H"
#include "CRT0.H"
#include "HWBRDRET.H"






#include <STRING.H>

struct ptab;








struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };




/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void coin_uart_state_init(void);
void coin_uart_init_16550(void);

void coin_uart_state_init(void)
{
#define CB(a) ((uint8_t *)&coin_uart_soft_state)[(a) - 0x8fd0]
    /* each group's first pair is CHAINED (shares one xor a; R7 right-to-left -> higher addr stores
     * first), then a separate zero store (own xor a), then the non-zero seed. */
    CB(0x8fef) = CB(0x8ff0) = 0; CB(0x8ff1) = 0; CB(0x8ff2) = 0x08;
    CB(0x8ffb) = CB(0x8ffc) = 0; CB(0x8ffd) = 0; CB(0x8ffe) = 0x28;
    CB(0x8fdb) = CB(0x8fdc) = 0; CB(0x8fdd) = 0; CB(0x8fde) = 0x10;
    CB(0x8fd1) = 0; CB(0x8fd0) = 0;
#undef CB
    outp(CNTLA0, 0x64);
    outp(CNTLB0, 0x0d);
    coin_uart_init_16550();
    coin_task_flag &= 0xf0;
    coin_link_ack_flag = 0;
}

void coin_uart_init_16550(void)
{
    outp(0xe3, 0x80);
    outp(0xe0, 0x80);
    outp(0xe1, 0x02);
    outp(0xe3, 0x00);
    outp(0xe3, 0x03);
    outp(0xe4, 0x00);
    (void)inp(0xe0);
    (void)inp(0xe5);
    outp(0xe1, 0x01);
    itc_enable_int1();
}
