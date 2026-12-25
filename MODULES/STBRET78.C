/* STBRET78.C -- Bank-78 return-value stubs and gap block (ret/ret0/ff03/nop).
 * Window 78, logical 6131-617B; 14 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_bank78_stub_ret_6153
	.public	_bank78_stub_ret_6144
	.public	_apdu_op_ret_bad_arg_stub_a
	.public	_apdu_op_ret_bad_arg_stub_b
	.public	_bank78_stub_ret_6133
	.public	_bank78_stub_ret_6132
	.public	_bank78_stub_ret_6131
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
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "STBRET78.H"



/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void bank78_stub_ret_6131(void);
void bank78_stub_ret_6132(void);
void bank78_stub_ret_6133(void);
uint8_t apdu_stub_return_zero_void_args(void);
uint16_t apdu_op_ret_bad_arg_stub_a(uint16_t arg);
void bank78_stub_ret_6144(void);
uint16_t apdu_op_ret_bad_arg_stub_b(uint16_t arg);
void bank78_stub_ret_6153(void);
uint16_t apdu_stub_return_zero_one_arg(uint16_t param_1);
unsigned char apdu_stub_return_zero_u8(void);
void nop_stub(uint16_t a);
void nop_stub_one_arg(uint16_t a);
void apdu_empty_stub_void(void);
void bank78_empty_stub(void);

void     bank78_stub_ret_6131(void)       { }

void bank78_stub_ret_6132(void) { }

void bank78_stub_ret_6133(void) { }

uint8_t apdu_stub_return_zero_void_args(void) { return 0; }

uint16_t apdu_op_ret_bad_arg_stub_a(uint16_t arg) { return ST_BAD_ARG; } /* 6136 */

/* bank78_stub_ret_6144: a bank78 routine between apdu routines -- the ROM places it here (link order kept) */

void     bank78_stub_ret_6144(void)       { }

/* apdu_op_ret_bad_arg_stub_b: a apdu routine between bank78 routines -- the ROM places it here (link order kept) */

uint16_t apdu_op_ret_bad_arg_stub_b(uint16_t arg) { return ST_BAD_ARG; } /* 6145 */

/* bank78_stub_ret_6153: a bank78 routine between apdu routines -- the ROM places it here (link order kept) */

void     bank78_stub_ret_6153(void)       { }

uint16_t apdu_stub_return_zero_one_arg(uint16_t param_1) { (void)param_1; return 0; }

unsigned char apdu_stub_return_zero_u8(void) { return 0; }

void nop_stub(uint16_t a)
{
}

void nop_stub_one_arg(uint16_t a)
{
}

void apdu_empty_stub_void(void) { }

void bank78_empty_stub(void) { }
