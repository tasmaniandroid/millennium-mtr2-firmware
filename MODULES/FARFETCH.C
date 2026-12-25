/* FARFETCH.C -- Far fetch helpers: language message rows/half, rate element, NPA/NXX rate, key, route, copy-to-cursor; preceded by DMA0 memory transfer start and return stub (DMAB60 absorbed).
 * Window 60, logical 67C6-6D5F; 11 C function(s), 3 assembly routine(s).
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
#include "NVSTORE.H"
#include "GLOBALS.H"


#include "CPUZ180.H"
#include "FARFETCH.H"













/* ---- functions this module calls ---- */
extern uint8_t dma_block_copy_farmem(uint32_t dst, uint32_t src, uint32_t len);

/* ---- functions defined in this module ---- */
void dma0_stub_empty(void);
uint16_t far_lang_msg_rows_fetch(uint8_t *dst, uint16_t row, int16_t lang, int16_t nrows);
void msgtab_fetch(uint8_t *dst, uint16_t row, uint16_t lang);
uint8_t *far_lang_msg_half_fetch(uint8_t *dst, uint16_t idx, uint16_t col);
void far_rate_elt_fetch(uint8_t *dst, uint8_t idx);
void call_rec_tmp_nv_byte_copy(uint8_t *dst);
void far_npa_nxx_rate_fetch(uint8_t *dst, uint8_t idx, int16_t k);
void far_npa_key_fetch(uint8_t *dst, uint8_t idx);
void entry_fetch(uint8_t *out, uint8_t index);
void call_route_fetch(uint8_t *out, uint8_t index);
void far_copy_to_cursor(const uint8_t *src, uint16_t len);

/* dma0_start_2byte_xfer (60:67c6): ROM: 60:67c6 (was b60_gap_67c6) -- hand assembly, ASM\FARFETCH.ASI */
#asm
	.cseg
	.include	"ASM\FARFETCH.ASI"
#endasm

/* dma0_start_mem_xfer (60:6833): bank 60 6833-68a5, 115 B)  hand-asm (was C with an inline-asm body) -- hand assembly, ASM\FARFET_2.ASI */
#asm
	.cseg
	.include	"ASM\FARFET_2.ASI"
#endasm

void dma0_stub_empty(void)
{
}

uint16_t far_lang_msg_rows_fetch(uint8_t *dst, uint16_t row, int16_t lang, int16_t nrows)
{
    int16_t len = nrows * 20;

    if (lang >= 4)
        return 2;
    if ((uint16_t)(row + nrows) > 400)
        return 1;
    dma_block_copy_farmem((uint32_t)(uintptr_t)dst + phys_ram_base,
                 (uint32_t)(uint16_t)((uint16_t)lang * 8004 + 0x9d83 + 1 + 1 + 1 + 1 + row * 20) + far_phys_base,
                 (uint32_t)(int32_t)len);
    return 0;
}

/* msgtab_fetch: a msgtab routine between far routines -- the ROM places it here (link order kept) */

void msgtab_fetch(uint8_t *dst, uint16_t row, uint16_t lang)
{
    far_lang_msg_rows_fetch(dst, row, lang, 2);
}

uint8_t *far_lang_msg_half_fetch(uint8_t *dst, uint16_t idx, uint16_t col)
{
    uint8_t off;

    off = (--idx & 1) ? 10 : 0;
    idx = 0x18d - (idx >> 1);
    far_lang_msg_rows_fetch(dst, idx, col, 1);
    return dst + off;
}

void far_rate_elt_fetch(uint8_t *dst, uint8_t idx)
{
    dma_block_copy_farmem((uint32_t)(uintptr_t)dst + phys_ram_base,
                 (uint32_t)(uint16_t)((uint16_t)idx * 9 + 0x9903) + far_phys_base,
                 9);
}

/* call_rec_tmp_nv_byte_copy: a call routine between far routines -- the ROM places it here (link order kept) */

void call_rec_tmp_nv_byte_copy(uint8_t *dst)
{
    dma_block_copy_farmem((uint32_t)(uintptr_t)dst + phys_ram_base,
                 (uint32_t)0x98e2 + far_phys_base,
                 1);
}

void far_npa_nxx_rate_fetch(uint8_t *dst, uint8_t idx, int16_t k)
{
    dma_block_copy_farmem((uint32_t)(uintptr_t)dst + phys_ram_base,
                 (uint32_t)(uint16_t)((k >> 2) + ((uint16_t)idx * 0xce + 0x8bf8 + 1 + 1 + 1 + 1 + 1 + 1)) + far_phys_base,
                 1);
}

void far_npa_key_fetch(uint8_t *dst, uint8_t idx)
{
    dma_block_copy_farmem((uint32_t)(uintptr_t)dst + phys_ram_base,
                 (uint32_t)(uint16_t)((uint16_t)idx * 0xce + 0x8bf8 + 1 + 1 + 1 + 1) + far_phys_base,
                 2);
}

void entry_fetch(uint8_t *out, uint8_t index)
{
    dma_block_copy_farmem((uint32_t)(uintptr_t)out + phys_ram_base,
                 (uint32_t)(uint16_t)((uint16_t)index * 0x11 + 0x8004) + far_phys_base,
                 0x11);
}

void call_route_fetch(uint8_t *out, uint8_t index)
{
    dma_block_copy_farmem((uint32_t)(uintptr_t)out + phys_ram_base,
                 (uint32_t)(uint16_t)((uint16_t)index * 0x11 + 0x8004 + 1 + 1) + far_phys_base,
                 1);
}

void far_copy_to_cursor(const uint8_t *src, uint16_t len)
{
    dma_block_copy_farmem((uint32_t)ncc_provision_rec_len + far_phys_base,
                 (uint32_t)(uintptr_t)src + phys_ram_base,
                 len);
}

/* b60_gap_6c56 (60:6c56) -- hand assembly, ASM\FARFET_3.ASI */
#asm
	.cseg
	.include	"ASM\FARFET_3.ASI"
#endasm
