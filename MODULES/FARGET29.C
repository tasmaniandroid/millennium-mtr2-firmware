/* FARGET29.C -- Far table accessor: tbl8d70 stride-0x29 get and put. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 03, logical 6D20-6DCB; 2 C function(s).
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
#include "HW.H"
#include "KERNEL.H"
#include "NCC.H"
#include "UI.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "NVSTORE.H"
#include "Z180.H"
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
