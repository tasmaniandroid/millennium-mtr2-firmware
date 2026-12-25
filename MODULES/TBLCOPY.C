/* TBLCOPY.C -- Table far-copy DMA setup, BCD nibble compare range, line flags 010.
 * Window 63, logical 5000-550C; 4 C function(s).
 */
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
#include "DIALTYPE.H"
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "PROMPT.H"
#include "GLOBALS.H"



#include "CPUZ180.H"
#include "TBLCOPY.H"

struct prompt_tbl;




/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void dma_block_copy_farmem(uint32_t dst, uint32_t src, uint32_t len);
void table_far_copy_dma_setup(uint32_t dst, uint32_t len);
uint32_t bcd_nibble_compare_range(uint16_t x, uint8_t y, uint8_t a, uint8_t b);
uint8_t line_flags_bits_010(void);

void dma_block_copy_farmem(uint32_t dst, uint32_t src, uint32_t len)
{
    uint16_t chunk;
    uint8_t  back = 0;

    if (len == 0)
        return;
    chunk = 500;
    di();
    out0(0x32, in0(0x32) | 0x44);
    ei();
    if (dst > src) {
        out0(0x30, in0(0x30) & 0xab);
        outp(0x31, 0x16);
        dst += len - 1;
        src += len - 1;
        back = 1;
    } else {
        outp(0x31, 2);
    }
    for (;;) {
        if (len == 0)
            return;
        if ((uint32_t)chunk > len)
            chunk = (uint16_t)len;
        di();
        out0(0x30, in0(0x30) & 0xab);
        ei();
        out0(0x26, ((uint8_t *)&chunk)[0]);
        out0(0x27, ((uint8_t *)&chunk)[1]);
        out0(0x20, ((uint8_t *)&src)[0]);
        out0(0x21, ((uint8_t *)&src)[1]);
        out0(0x22, ((uint8_t *)&src)[2]);
        out0(0x23, ((uint8_t *)&dst)[0]);
        out0(0x24, ((uint8_t *)&dst)[1]);
        out0(0x25, ((uint8_t *)&dst)[2]);
        di();
        out0(0x30, (in0(0x30) & 0xab) | 0x44);
        ei();
        len -= chunk;
        if (len == 0)
            return;
        if (back == 1) {
            dst -= chunk;
            src -= chunk;
        } else {
            dst += chunk;
            src += chunk;
        }
    }
}

/* ---- natural boundary: the table far-copy DMA setup above, the 256-byte pad, BCD compare range and line flags below.  Not split into two modules: the part above
   (569 bytes) would have fitted the 1070-byte free tail of window 60, so SLINK's next-fit would
   have placed it there; the ROM keeps it here, which one object explains without a bank break. ---- */

/* b63_pad_5239 @ 63:5239-5339: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t b63_pad_5239[256] = { 0 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void table_far_copy_dma_setup(uint32_t dst, uint32_t len)
{
    uint32_t chunk;
    uint32_t src;

    chunk = 0x100;
    src = bcd_nibble_compare_range(0x5239, inp(0x3a), inp(0x39), inp(0x38));
    while (len > 0) {
        if (len < chunk)
            chunk = len;
        dma_block_copy_farmem(dst, src, chunk);
        len = len - chunk;
        dst = dst + chunk;
    }
}

uint32_t bcd_nibble_compare_range(uint16_t x, uint8_t y, uint8_t a, uint8_t b)
{
    uint8_t hi;

    hi = (x >> 8) >> 4;
    if (hi < (y & 0x0f))
        return x;
    if (hi < ((y & 0xf0) >> 4))
        return x + ((uint32_t)a << 12);
    return x + ((uint32_t)b << 12);
}

uint8_t line_flags_bits_010(void)
{
    if (!(call_msg_digit_buf.line_flags_93cc & 1) && (call_msg_digit_buf.line_flags_93cc & 2) && !(call_msg_digit_buf.line_flags_93cc & 4))
        return 1;
    return 0;
}
