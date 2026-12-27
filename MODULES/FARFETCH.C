/* FARFETCH.C -- Far fetch helpers: language message rows/half, rate element, NPA/NXX rate, key, route, copy-to-cursor; preceded by DMA0 memory transfer start and return stub (DMAB60 absorbed).
 * 12 C function(s), 2 assembly routine(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CALL.H"
#include "CARD.H"
#include "NVSTORE.H"
#include "GLOBALS.H"

#include "FARFETCH.H"

#include <STRING.H>

/* ---- functions this module calls ---- */
extern void dma_block_copy_farmem(long a, long b, long c);

/* ---- functions defined in this module ---- */
void dma0_stub_empty(void);
uint16_t far_lang_msg_rows_fetch(uint8_t *dst, uint16_t row, int16_t lang, int16_t nrows);
uint16_t msgtab_fetch(uint8_t *dst, uint16_t row, uint16_t lang);
uint8_t *far_lang_msg_half_fetch(uint8_t *dst, uint16_t idx, uint16_t col);
void far_rate_elt_fetch(uint8_t *dst, uint8_t idx);
void call_rec_tmp_nv_byte_copy(uint8_t *dst);
void far_npa_nxx_rate_fetch(uint8_t *dst, uint8_t idx, int16_t k);
void far_npa_key_fetch(uint8_t *dst, uint8_t idx);
void entry_fetch(uint8_t *out, uint8_t index);
void call_route_fetch(uint8_t *out, uint8_t index);
void far_copy_to_cursor(const uint8_t *src, uint16_t len);
void far_copy_by_opcode_class(const uint8_t *desc, const uint8_t *src, uint16_t len, uint16_t more);

/* dma0_start_2byte_xfer (63:67cd): ROM: 60:67c6 (was b60_gap_67c6) -- hand assembly, ASM\FARFETCH.ASI */
#asm
	.cseg
	.include	"ASM\FARFETCH.ASI"
#endasm

/* dma0_start_mem_xfer (63:683a): bank 60 6833-68a5, 115 B)  hand-asm (was C with an inline-asm body) -- hand assembly, ASM\FARFET_2.ASI */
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

uint16_t msgtab_fetch(uint8_t *dst, uint16_t row, uint16_t lang)
{
    return far_lang_msg_rows_fetch(dst, row, lang, 2);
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
                 (uint32_t)(uint16_t)((uint16_t)idx * 9 + (uint16_t)rate_elt_far_tbl) + far_phys_base,
                 9);
}

/* call_rec_tmp_nv_byte_copy: a call routine between far routines -- the ROM places it here (link order kept) */

void call_rec_tmp_nv_byte_copy(uint8_t *dst)
{
    dma_block_copy_farmem((uint32_t)(uintptr_t)dst + phys_ram_base,
                 (uint32_t)RA_ram_u8_98e2 + far_phys_base,
                 1);
}

void far_npa_nxx_rate_fetch(uint8_t *dst, uint8_t idx, int16_t k)
{
    dma_block_copy_farmem((uint32_t)(uintptr_t)dst + phys_ram_base,
                 (uint32_t)(uint16_t)((k >> 2) + ((uint16_t)idx * 0xce + (uint16_t)npa_rec_far_tbl + 1 + 1 + 1 + 1 + 1 + 1)) + far_phys_base,
                 1);
}

void far_npa_key_fetch(uint8_t *dst, uint8_t idx)
{
    dma_block_copy_farmem((uint32_t)(uintptr_t)dst + phys_ram_base,
                 (uint32_t)(uint16_t)((uint16_t)idx * 0xce + (uint16_t)npa_rec_far_tbl + 1 + 1 + 1 + 1) + far_phys_base,
                 2);
}

void entry_fetch(uint8_t *out, uint8_t index)
{
    dma_block_copy_farmem((uint32_t)(uintptr_t)out + phys_ram_base,
                 (uint32_t)(uint16_t)((uint16_t)index * 0x11 + (RA_dl_block_check + 1)) + far_phys_base,
                 0x11);
}

void call_route_fetch(uint8_t *out, uint8_t index)
{
    dma_block_copy_farmem((uint32_t)(uintptr_t)out + phys_ram_base,
                 (uint32_t)(uint16_t)((uint16_t)index * 0x11 + (RA_dl_block_check + 1) + 1 + 1) + far_phys_base,
                 1);
}

void far_copy_to_cursor(const uint8_t *src, uint16_t len)
{
    dma_block_copy_farmem((uint32_t)ncc_provision_rec_len + far_phys_base,
                 (uint32_t)(uintptr_t)src + phys_ram_base,
                 len);
}

void far_copy_by_opcode_class(const uint8_t *desc, const uint8_t *src, uint16_t len, uint16_t more)
{
    switch (*desc) {
    case 0x55: case 0x56:
        far_copy_to_cursor(src, len);
        break;
    case 0x49:
        far_copy_to_cursor(src, len);
        break;
    case 0x5c:
        far_copy_to_cursor(src, len);
        break;
    case 0x88: case 0x89: case 0x8a: case 0x8b: case 0x8c: case 0x8d: case 0x8e: case 0x8f:
    case 0x90: case 0x91: case 0x92: case 0x93: case 0x94: case 0x95: case 0x9a: case 0x9b:
        far_copy_to_cursor(src, len);
        break;
    default:
        memcpy((uint8_t *)ncc_provision_rec_len, src, len);
        break;
    }
    if (more != 0)
        ncc_provision_rec_len = len + ncc_provision_rec_len;
    else
        ncc_provision_rec_len = 0;
}
