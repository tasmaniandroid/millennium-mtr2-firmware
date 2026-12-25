/* CFGDEF.C -- Config default constants and ROM const accessors.
 * Window 06, logical 7212-72D1; 1 C function(s), 1 assembly routine(s).
 */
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
#include "CFGDEF.H"








#include <STRING.H>

struct ptab;








struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };







/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void write_pair_21_43_stub(uint8_t *p);

/* b06_cfg_default_7212 @ 06:7212-7287: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t b06_cfg_default_7212[117] = {
    0xc4, 0xa5, 0x02, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x12, 0x34, 0x56, 0x78, 0x89, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x61, 0x38, 0x20, 0x56, 0x19, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x15, 0x19, 0x64, 0x52, 0x31, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x02, 0x00, 0x00, 0x00, 0x00,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* rom_const_7287 @ 06:7287-7288: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t rom_const_7287 = 0x43;
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* b06_cfg_default_7288 @ 06:7288-728e: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t b06_cfg_default_7288[6] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* rom_const_728e @ 06:728e-728f: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t rom_const_728e = 0x21;
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* b06_cfg_default_728f @ 06:728f-72ae: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t b06_cfg_default_728f[31] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x3b, 0x5a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* cfg_default_byte3_get (06:72ae): ROM: 06:72ae (was b06_gap_72ae) -- hand assembly, ASM\CFGDEF.ASI */
#asm
	.cseg
	.include	"ASM\CFGDEF.ASI"
#endasm

void write_pair_21_43_stub(uint8_t *p)
{
    p[0] = rom_const_728e;
    p[1] = rom_const_7287;
}
