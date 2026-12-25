/* HKDISP.C -- ASCI1 ISR hook dispatch, hook call/countdown, hook table reset default.
 * Window 03, logical 5587-6008; 1 C function(s), 9 assembly routine(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_REG_HL_HIGH_TO_A
	.public	_REG_HL_LOW_TO_A
	.public	_L_03_5FB4
	.public	_RX_RING_POP_RECORD
	.public	_B03_GAP_5587
	.public	_L_03_5B05
	.public	_L_03_5B51
	.public	_L_03_5E4F
	.public	_L_03_5FD8
	.public	_hook_table_reset_default
#endasm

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
#include "Z180.H"










/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void hook_table_reset_default(void);

/* b03_gap_5587 (03:5587) -- hand assembly, ASM\HKDISP.ASI */
#asm
	.cseg
	.include	"ASM\HKDISP.ASI"
#endasm

/* asci1_isr_hook_dispatch (03:564f) -- hand assembly, ASM\HKDISP_2.ASI */
#asm
	.cseg
	.include	"ASM\HKDISP_2.ASI"
#endasm

/* b03_gap_5662 (03:5662) -- hand assembly, ASM\HKDISP_3.ASI */
#asm
	.cseg
	.include	"ASM\HKDISP_3.ASI"
#endasm

/* hook_call (03:5c2c) -- hand assembly, ASM\HKDISP_4.ASI */
#asm
	.cseg
	.include	"ASM\HKDISP_4.ASI"
#endasm

/* b03_gap_5c30 (03:5c30) -- hand assembly, ASM\HKDISP_5.ASI */
#asm
	.cseg
	.include	"ASM\HKDISP_5.ASI"
#endasm

/* hook_countdown_call (03:5f50) -- hand assembly, ASM\HKDISP_6.ASI */
#asm
	.cseg
	.include	"ASM\HKDISP_6.ASI"
#endasm

/* rx_ring_pop_record (03:5f67): ROM: 03:5f67 (was b03_gap_5f67) -- hand assembly, ASM\HKDISP_7.ASI */
#asm
	.cseg
	.include	"ASM\HKDISP_7.ASI"
#endasm

void hook_table_reset_default(void)
{
    di();
    hook_vec_ptr_1 = 0x5586;
    hook_vec_ptr_2 = 0x5a3b;
    hook_vec_ptr_3 = 0x5c21;
    ei();
}

/* reg_hl_high_to_a (03:6005): ROM: 03:6005 (was bank03_stub_ret_6005) -- hand assembly, ASM\HKDISP_8.ASI */
#asm
	.cseg
	.include	"ASM\HKDISP_8.ASI"
#endasm

/* reg_hl_low_to_a (03:6007): ROM: 03:6007 (was bank03_stub_ret_a_6007) -- hand assembly, ASM\HKDISP_9.ASI */
#asm
	.cseg
	.include	"ASM\HKDISP_9.ASI"
#endasm
