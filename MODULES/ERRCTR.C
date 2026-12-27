/* ERRCTR.C -- Error counters clear (split out of MSGREQ: diagnostics, not UI messaging).
 * 1 C function(s), 1 assembly routine(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "ERRCTR.H"
#include "HWBOOT.H"
#include "NCCSESS.H"

#undef diag_inc_thunk

#define diag_inc_thunk(a) ncc_diag_inc((uint16_t *)(uintptr_t)(a))

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void error_counters_clear(uint8_t force);

void error_counters_clear(uint8_t force)
{
    if (force != 0 || cfg_ram_init_magic != 0xa55a) {
        uint8_t *p;
        for (p = cfg_ram_block; p < cfg_ram_block + sizeof(cfg_ram_block); p++)
            *p = 0;
        event_error_count = 0;
        event_flag_tables_update(0, 0x80, 0);
        event_flag_tables_update(1, 0xe0, 0);
    }
    cfg_ram_init_magic = 0xa55a;
}

/* error_report (24:76c5) -- hand assembly, ASM\ERRCTR.ASI */
#asm
	.cseg
	.include	"ASM\ERRCTR.ASI"
#endasm
