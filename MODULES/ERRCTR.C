/* ERRCTR.C -- Error counters clear (split out of MSGREQ: diagnostics, not UI messaging).
 * Window 24, logical 6B31-6BA8; 1 C function(s).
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
#include "GLOBALS.H"
#include "HW.H"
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
