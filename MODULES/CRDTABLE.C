/* CRDTABLE.C -- Card lookup tables (pow2/inv/dx64/fbaud), PRT1 period, handler table set.
 * Window 5a, logical 605F-63D9; 9 C function(s).
 */
/* Z180 port numbers for the in0/out0 intrinsics */
#asm
TCR	.equ	010h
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
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "Z180.H"




#include "CPUZ180.H"
#include "CRDTABLE.H"

struct card_htab { card_handler_fn rx, err, tx, done, abort; };  /* the slot+0x12 engine table */






struct q5a_cs {
    uint8_t id; uint8_t b1; uint8_t pad2[0x10]; uint16_t eng;    /* +0x12 engine table ptr */
    uint8_t pad14[0x276 - 0x14]; uint16_t cb276;
    uint8_t pad278[0x281 - 0x278]; uint8_t cnt281;
};







/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void prt1_start_period(uint8_t a, uint16_t b);
void prt1_stop_b5a(void);
uint8_t ret_1_if_ff_else_2(uint8_t a);
uint16_t card_calc_rate_fi_di(uint8_t fi, uint8_t di);
uint16_t card_pow2_tab_mul80_plus1(uint8_t n);
uint16_t card_clock_rate_div_ticks(uint8_t bwi, uint16_t rate);
uint16_t card_dx_tab_scale_div_rate(uint8_t wi, uint8_t di, uint16_t rate);
uint8_t card_byte_inverse_convert(uint8_t conv, uint8_t byte);
void card_set_handler_table(struct card_slot *s, card_handler_fn h0, card_handler_fn h1, card_handler_fn h2, card_handler_fn h3, card_handler_fn h4);

/* card_pow2_tab @ 5a:605f-607f: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint16_t card_pow2_tab[16] = {
    0x0001, 0x0002, 0x0004, 0x0008, 0x0010, 0x0020, 0x0040, 0x0080,
    0x0100, 0x0200, 0x0400, 0x0800, 0x1000, 0x2000, 0x4000, 0x8000,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* card_inv_tab_607f @ 5a:607f-617f: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t card_inv_tab_607f[256] = {
    0xff, 0x7f, 0xbf, 0x3f, 0xdf, 0x5f, 0x9f, 0x1f, 0xef, 0x6f, 0xaf, 0x2f, 0xcf, 0x4f, 0x8f, 0x0f,
    0xf7, 0x77, 0xb7, 0x37, 0xd7, 0x57, 0x97, 0x17, 0xe7, 0x67, 0xa7, 0x27, 0xc7, 0x47, 0x87, 0x07,
    0xfb, 0x7b, 0xbb, 0x3b, 0xdb, 0x5b, 0x9b, 0x1b, 0xeb, 0x6b, 0xab, 0x2b, 0xcb, 0x4b, 0x8b, 0x0b,
    0xf3, 0x73, 0xb3, 0x33, 0xd3, 0x53, 0x93, 0x13, 0xe3, 0x63, 0xa3, 0x23, 0xc3, 0x43, 0x83, 0x03,
    0xfd, 0x7d, 0xbd, 0x3d, 0xdd, 0x5d, 0x9d, 0x1d, 0xed, 0x6d, 0xad, 0x2d, 0xcd, 0x4d, 0x8d, 0x0d,
    0xf5, 0x75, 0xb5, 0x35, 0xd5, 0x55, 0x95, 0x15, 0xe5, 0x65, 0xa5, 0x25, 0xc5, 0x45, 0x85, 0x05,
    0xf9, 0x79, 0xb9, 0x39, 0xd9, 0x59, 0x99, 0x19, 0xe9, 0x69, 0xa9, 0x29, 0xc9, 0x49, 0x89, 0x09,
    0xf1, 0x71, 0xb1, 0x31, 0xd1, 0x51, 0x91, 0x11, 0xe1, 0x61, 0xa1, 0x21, 0xc1, 0x41, 0x81, 0x01,
    0xfe, 0x7e, 0xbe, 0x3e, 0xde, 0x5e, 0x9e, 0x1e, 0xee, 0x6e, 0xae, 0x2e, 0xce, 0x4e, 0x8e, 0x0e,
    0xf6, 0x76, 0xb6, 0x36, 0xd6, 0x56, 0x96, 0x16, 0xe6, 0x66, 0xa6, 0x26, 0xc6, 0x46, 0x86, 0x06,
    0xfa, 0x7a, 0xba, 0x3a, 0xda, 0x5a, 0x9a, 0x1a, 0xea, 0x6a, 0xaa, 0x2a, 0xca, 0x4a, 0x8a, 0x0a,
    0xf2, 0x72, 0xb2, 0x32, 0xd2, 0x52, 0x92, 0x12, 0xe2, 0x62, 0xa2, 0x22, 0xc2, 0x42, 0x82, 0x02,
    0xfc, 0x7c, 0xbc, 0x3c, 0xdc, 0x5c, 0x9c, 0x1c, 0xec, 0x6c, 0xac, 0x2c, 0xcc, 0x4c, 0x8c, 0x0c,
    0xf4, 0x74, 0xb4, 0x34, 0xd4, 0x54, 0x94, 0x14, 0xe4, 0x64, 0xa4, 0x24, 0xc4, 0x44, 0x84, 0x04,
    0xf8, 0x78, 0xb8, 0x38, 0xd8, 0x58, 0x98, 0x18, 0xe8, 0x68, 0xa8, 0x28, 0xc8, 0x48, 0x88, 0x08,
    0xf0, 0x70, 0xb0, 0x30, 0xd0, 0x50, 0x90, 0x10, 0xe0, 0x60, 0xa0, 0x20, 0xc0, 0x40, 0x80, 0x00,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* card_dx64_tab_617f @ 5a:617f-619f: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint16_t card_dx64_tab_617f[16] = {
    0x0000, 0x0040, 0x0080, 0x0100, 0x0200, 0x0400, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0020, 0x0010, 0x0008, 0x0004, 0x0002, 0x0001,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* card_fbaud_tab @ 5a:619f-61bf: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint16_t card_fbaud_tab[16] = {
    0x2580, 0x2580, 0x1900, 0x12c0, 0x0c80, 0x0960, 0x0780, 0x0000,
    0x0000, 0x1b3f, 0x122a, 0x0d9f, 0x0915, 0x06cf, 0x0000, 0x0000,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void prt1_start_period(uint8_t a, uint16_t b)
{
    uint16_t v = (uint16_t)((long)a * 614400L / (long)b);
    out0(0x14, (uint8_t)v);
    out0(0x15, (uint8_t)(v >> 8));
    out0(0x16, 0xff);
    out0(0x17, 0xff);
    out0(0x10, in0(0x10) | 0x22);
}

void prt1_stop_b5a(void)
{
    IO_AND(TCR, 0x1d);
}

uint8_t ret_1_if_ff_else_2(uint8_t a)
{
    return (a == 0xff) ? 1 : 2;   /* no stack local -> inline-ix frame (locsize 0), matches ROM @6220 */
}

uint16_t card_calc_rate_fi_di(uint8_t fi, uint8_t di)
{
    return (uint16_t)(((uint32_t)card_fbaud_tab[fi & 0x0f] * (uint32_t)card_dx64_tab_617f[di & 0x0f]) >> 6);
}

uint16_t card_pow2_tab_mul80_plus1(uint8_t n)
{
    return 0x50 * card_pow2_tab[n] + 1;
}

uint16_t card_clock_rate_div_ticks(uint8_t bwi, uint16_t rate)
{
    return (uint16_t)(((uint32_t)card_pow2_tab[bwi] * 800u) / (uint32_t)rate) + 1;
}

uint16_t card_dx_tab_scale_div_rate(uint8_t wi, uint8_t di, uint16_t rate)
{
    if (wi == 0) wi++;
    return (uint16_t)((((uint32_t)card_dx64_tab_617f[di & 0x0f] * 960UL * (uint32_t)wi * 800UL) / (uint32_t)rate) >> 6);
}

uint8_t card_byte_inverse_convert(uint8_t conv, uint8_t byte)
{
    if (conv == 0x3f) return card_inv_tab_607f[byte];
    return byte;
}

void card_set_handler_table(struct card_slot *s, card_handler_fn h0, card_handler_fn h1,
                            card_handler_fn h2, card_handler_fn h3, card_handler_fn h4)
{
    /* member stores through the reloaded table pointer give the ROM pointer-first order (R1 extended
     * to double-indirect); the [i] array-index form compiled value-first. */
    (*(struct card_htab **)(void *)((uint8_t *)s + 0x12))->rx = h0;
    (*(struct card_htab **)(void *)((uint8_t *)s + 0x12))->err = h1;
    (*(struct card_htab **)(void *)((uint8_t *)s + 0x12))->tx = h2;
    (*(struct card_htab **)(void *)((uint8_t *)s + 0x12))->done = h3;
    (*(struct card_htab **)(void *)((uint8_t *)s + 0x12))->abort = h4;
}
