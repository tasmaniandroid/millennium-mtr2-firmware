/* ERASE.C -- from src/flash1/dl_b/dlb_erase.c */
#pragma SEG(CONST,CODE)
/* Z180 port numbers for the in0/out0 intrinsics (they emit the port NAME) */
#asm
BBR	.equ	039h
#endasm
/* FLASH1 image B ("Download Appl 0.95"): flash sector erase with retry (3718-3861).
 * SC180-compiled C (__fent frame).  The erase itself runs from the RAM copy of the flash programming code
 * (dl_ram_sector_erase), because the flash chips cannot be read while a command is in progress. */
#include <STDINT.H>
#include "CPUZ180.H"
#include "DLBCELLS.H"

extern char dl_str_erase_sector[];              /* "Erase sector " */
extern char dl_str_erase_failed[];              /* "Erase FAILED " */

extern uint8_t dl_ram_sector_erase(uint16_t win, uint16_t sect, uint16_t page);  /* RAM copy of 4577 at f676 */

/* 3718 dl_sector_erase -- store `code` as dl_progress.state and reseal the record, never touch sector C (the boot loader), report
 * "Erase sector <page>", resolve the physical address to (window word, sector) and erase through the RAM routine, up to
 * three attempts: on success return, on failure report "Erase FAILED <page>".  After three failures: dl_line_release, serial
 * state machine reset, then spin forever. */
void dl_sector_erase(uint32_t phys, uint8_t code)
{
    uint8_t tries;
    uint16_t win;                /* bank-area address of the sector, BBR in the low byte */
    uint8_t sect;

    tries = 0;
    dl_progress.state = code;
    dl_progress_seal(&dl_progress);
    if ((phys & 0xF0000UL) == 0xC0000UL)
        return;
    display_label_u32(dl_str_erase_sector, phys >> 12, 0x1a, 0);
    if ((phys & 0xF0000UL) == 0xD0000UL)
        phys_to_bank_window((uint32_t)(uint8_t)(phys - 0xD0000UL), &win, &sect);
    else
        phys_to_bank_window(phys, &win, &sect);
    do {
        if (dl_ram_sector_erase(win, sect, (uint8_t)(phys >> 16)))
            return;
        display_label_u32(dl_str_erase_failed, phys >> 12, 0x1a, 0);
        tries++;
    } while (tries < 3);
    dl_line_release();
    dl_xm_init();
    dl_xm_idle();
    for (;;)
        ;
}
