/* HKNOP.C -- No-op hook stub; default hook table init (ROM-pinned object: its declaration order is fixed). Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * 1 C function(s), 1 assembly routine(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "HW.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void hook_noop_stub(void);

/* hook_table_init_default (03:5546) -- hand assembly, ASM\HKNOP.ASI */
#asm
	.cseg
	.include	"ASM\HKNOP.ASI"
#endasm

void hook_noop_stub(void) { }
