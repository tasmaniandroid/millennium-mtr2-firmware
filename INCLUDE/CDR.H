/* CDR.H -- call detail records and event log */
#ifndef CDR_H
#define CDR_H

#include "TYPES.H"
#include "DESCBLK.H"
#include "KERNEL.H"

/* ---- CDR summary table (shared with cdr.c) ---- */
#define CDR_SLOT_COUNT   0x18                       /* 24 slots: even = active bank, odd = pending bank */
#define CDR_SLOT_STRIDE  0x10
#define CDR_SLOT_BASE    ((uint8_t *)RA_ncc_slot_table)        /* slot i at 9920 + 16*i; +6 = call_count (16-bit) */
extern const uint32_t event_ring_phys_base_01c5;    /* ROM long at ram:01c5 (= 0x000f0000): physical base of the event ring */

/* -- globals (addresses from the ROM code) --------------------------------------------------- */
#define SLOT_COUNT   0x18                 /* indices 0..0x17 */
#define SLOT_BASE    ((uint8_t *)RA_ncc_slot_table)
#define SLOT(i)      (SLOT_BASE + (uint16_t)(i) * 0x10)

struct CdrList;   /* single file-scope forward; SC180 gives a second forward its own incomplete type. ram:9aa0 ring descriptor, layout not recovered (nothing to define) */
extern struct CdrList cdr_list;

/* ---- data declared by more than one module (one declaration each) ---- */
extern const o3f_s2 route_pair_tmpl;

#endif
