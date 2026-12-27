/* FARGET29.C -- Far table accessor: tbl8d70 stride-0x29 get and put. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * 2 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "HW.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "NVSTORE.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "TBLCOPY.H"

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void far_tbl8d70_stride29_get(uint8_t idx, void *p);
void far_tbl8d70_stride29_put(uint8_t idx, void *p);

void far_tbl8d70_stride29_get(uint8_t idx, void *p)
{
    dma_block_copy_farmem((uint32_t)(uintptr_t)p + phys_ram_base,
                 (uint32_t)(uint16_t)((uint16_t)idx * 41 + 0x8d70) + phys_ring_base,
                 41);
}

void far_tbl8d70_stride29_put(uint8_t idx, void *p)
{
    dma_block_copy_farmem((uint32_t)(uint16_t)((uint16_t)idx * 41 + 0x8d70) + phys_ring_base,
                 (uint32_t)(uintptr_t)p + phys_ram_base,
                 41);
}
