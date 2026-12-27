/* SPCITC.C -- ITC INT0 enable/disable and speech queue drain step.
 * 2 C function(s).
 */
/* Z180 port numbers for the in0/out0 intrinsics */
#asm
ITC	.equ	034h
#endasm

#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "HW.H"
#include "CARD.H"
#include "EEPROM.H"
#include "GLOBALS.H"
#include "Z180.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "KTIME.H"

struct ptab;

struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };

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
