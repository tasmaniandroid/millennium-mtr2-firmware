/* FARTBLAC.C -- Far RAM-table get/put/restore accessors (strides 0x14/0x1d/0x08) and two return-0 stubs. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * 10 C function(s).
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
void far_tbl8c68_stride8_get(uint8_t idx, void *p);
void far_tbl8c68_stride8_put(uint8_t idx, void *p);
void far_tbl88c8_stride1d_get(uint8_t idx, void *p);
void far_tbl88c8_stride1d_put(uint8_t idx, void *p);
void far_tbl8528_stride1d_get(uint8_t idx, void *p);
void far_tbl8528_restore(void);
void far_tbl8000_stride14_get(uint8_t idx, void *p);
void far_tbl8000_stride14_put(uint8_t idx, void *p);
uint16_t bank03_stub_ret0_705d(uint16_t param_1);
uint16_t bank03_stub_ret0_706b(uint16_t param_1);

void far_tbl8c68_stride8_get(uint8_t idx, void *p)
{
    dma_block_copy_farmem((uint32_t)(uintptr_t)p + phys_ram_base,
                 (uint32_t)(uint16_t)((uint16_t)idx * 8 + 0x8c68) + phys_ring_base,
                 8);
}

void far_tbl8c68_stride8_put(uint8_t idx, void *p)
{
    dma_block_copy_farmem((uint32_t)(uint16_t)((uint16_t)idx * 8 + 0x8c68) + phys_ring_base,
                 (uint32_t)(uintptr_t)p + phys_ram_base,
                 8);
}

void far_tbl88c8_stride1d_get(uint8_t idx, void *p)
{
    dma_block_copy_farmem((uint32_t)(uintptr_t)p + phys_ram_base,
                 (uint32_t)(uint16_t)((uint16_t)idx * 29 + 0x88c8) + phys_ring_base,
                 29);
}

void far_tbl88c8_stride1d_put(uint8_t idx, void *p)
{
    dma_block_copy_farmem((uint32_t)(uint16_t)((uint16_t)idx * 29 + 0x88c8) + phys_ring_base,
                 (uint32_t)(uintptr_t)p + phys_ram_base,
                 29);
}

void far_tbl8528_stride1d_get(uint8_t idx, void *p)
{
    dma_block_copy_farmem((uint32_t)(uintptr_t)p + phys_ram_base,
                 (uint32_t)(uint16_t)((uint16_t)idx * 0x1d + 0x8528) + phys_ring_base,
                 0x1d);
}

void far_tbl8528_restore(void)
{
    dma_block_copy_farmem((uint32_t)(uintptr_t)&((uint8_t *)0)[0x8528] + phys_ring_base,
                 (uint32_t)(uintptr_t)&((uint8_t *)0)[0x88c8] + phys_ring_base,
                 0x3a0);
}

void far_tbl8000_stride14_get(uint8_t idx, void *p)
{
    dma_block_copy_farmem((uint32_t)(uintptr_t)p + phys_ram_base,
                 (uint32_t)(uint16_t)((uint16_t)idx * 20 + 0x8000) + phys_ring_base,
                 20);
}

void far_tbl8000_stride14_put(uint8_t idx, void *p)
{
    dma_block_copy_farmem((uint32_t)(uint16_t)((uint16_t)idx * 20 + 0x8000) + phys_ring_base,
                 (uint32_t)(uintptr_t)p + phys_ram_base,
                 20);
}

uint16_t bank03_stub_ret0_705d(uint16_t param_1)

{
  return 0;
}

uint16_t bank03_stub_ret0_706b(uint16_t param_1)

{
  return 0;
}
