/* DSCVTBL.C -- Descriptor vtable return stubs (desc_vtbl_stub_*).
 * Window 3f, logical 5000-5057; 36 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_desc_vtbl_stub_ret_5057
	.public	_desc_vtbl_stub_ret_5053
	.public	_desc_vtbl_stub_ret_504f
	.public	_desc_vtbl_stub_ret_504b
	.public	_desc_vtbl_stub_ret_5039
	.public	_desc_vtbl_stub_ret_5038
	.public	_desc_vtbl_stub_ret_5026
	.public	_desc_vtbl_stub_ret_5014
	.public	_desc_vtbl_stub_ret_5012
	.public	_desc_vtbl_stub_ret_5011
	.public	_desc_vtbl_stub_ff03_503d
	.public	_desc_vtbl_stub_ff03_502a
	.public	_desc_vtbl_stub_ff03_5018
	.public	_desc_vtbl_stub_ff03_5003
	.public	_desc_vtbl_stub_ret_5056
	.public	_desc_vtbl_stub_ret_5055
	.public	_desc_vtbl_stub_ret_5054
	.public	_desc_vtbl_stub_ret_5052
	.public	_desc_vtbl_stub_ret_5051
	.public	_desc_vtbl_stub_ret_5050
	.public	_desc_vtbl_stub_ret_504e
	.public	_desc_vtbl_stub_ret_504d
	.public	_desc_vtbl_stub_ret_504c
	.public	_desc_vtbl_stub_ret_503c
	.public	_desc_vtbl_stub_ret_503b
	.public	_desc_vtbl_stub_ret_503a
	.public	_desc_vtbl_stub_ret_5029
	.public	_desc_vtbl_stub_ret_5028
	.public	_desc_vtbl_stub_ret_5027
	.public	_desc_vtbl_stub_ret_5017
	.public	_desc_vtbl_stub_ret_5016
	.public	_desc_vtbl_stub_ret_5015
	.public	_desc_vtbl_stub_ret_5013
	.public	_desc_vtbl_stub_ret_5002
	.public	_desc_vtbl_stub_ret_5001
	.public	_periph_stub_noop_0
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
#include "CDR.H"



#include "CPUZ180.H"
#include "DSCVTBL.H"
#include "TBLCOPY.H"













struct o3f_ce2 { uint8_t pinned; uint8_t id; o3f_s20 img; };







/* ---- functions this module calls ---- */
extern void dma_block_copy_farmem(uint32_t dst, uint32_t src, uint32_t len);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
void periph_stub_noop_0(void);
void desc_vtbl_stub_ret_5001(void);
void desc_vtbl_stub_ret_5002(void);
uint16_t desc_vtbl_stub_ff03_5003(uint16_t param_1);
void desc_vtbl_stub_ret_5011(void);
void desc_vtbl_stub_ret_5012(void);
void desc_vtbl_stub_ret_5013(void);
void desc_vtbl_stub_ret_5014(void);
void desc_vtbl_stub_ret_5015(void);
void desc_vtbl_stub_ret_5016(void);
void desc_vtbl_stub_ret_5017(void);
uint16_t desc_vtbl_stub_ff03_5018(uint16_t param_1);
void desc_vtbl_stub_ret_5026(void);
void desc_vtbl_stub_ret_5027(void);
void desc_vtbl_stub_ret_5028(void);
void desc_vtbl_stub_ret_5029(void);
uint16_t desc_vtbl_stub_ff03_502a(uint16_t param_1);
void desc_vtbl_stub_ret_5038(void);
void desc_vtbl_stub_ret_5039(void);
void desc_vtbl_stub_ret_503a(void);
void desc_vtbl_stub_ret_503b(void);
void desc_vtbl_stub_ret_503c(void);
uint16_t desc_vtbl_stub_ff03_503d(uint16_t param_1);
void desc_vtbl_stub_ret_504b(void);
void desc_vtbl_stub_ret_504c(void);
void desc_vtbl_stub_ret_504d(void);
void desc_vtbl_stub_ret_504e(void);
void desc_vtbl_stub_ret_504f(void);
void desc_vtbl_stub_ret_5050(void);
void desc_vtbl_stub_ret_5051(void);
void desc_vtbl_stub_ret_5052(void);
void desc_vtbl_stub_ret_5053(void);
void desc_vtbl_stub_ret_5054(void);
void desc_vtbl_stub_ret_5055(void);
void desc_vtbl_stub_ret_5056(void);
void desc_vtbl_stub_ret_5057(void);

void periph_stub_noop_0(void) { }

void desc_vtbl_stub_ret_5001(void) { }

void desc_vtbl_stub_ret_5002(void) { }

uint16_t desc_vtbl_stub_ff03_5003(uint16_t param_1)

{
  return 0xff03;
}

void desc_vtbl_stub_ret_5011(void) { }

void desc_vtbl_stub_ret_5012(void) { }

void desc_vtbl_stub_ret_5013(void) { }

void desc_vtbl_stub_ret_5014(void) { }

void desc_vtbl_stub_ret_5015(void) { }

void desc_vtbl_stub_ret_5016(void) { }

void desc_vtbl_stub_ret_5017(void) { }

uint16_t desc_vtbl_stub_ff03_5018(uint16_t param_1)

{
  return 0xff03;
}

void desc_vtbl_stub_ret_5026(void) { }

void desc_vtbl_stub_ret_5027(void) { }

void desc_vtbl_stub_ret_5028(void) { }

void desc_vtbl_stub_ret_5029(void) { }

uint16_t desc_vtbl_stub_ff03_502a(uint16_t param_1)

{
  return 0xff03;
}

void desc_vtbl_stub_ret_5038(void) { }

void desc_vtbl_stub_ret_5039(void) { }

void desc_vtbl_stub_ret_503a(void) { }

void desc_vtbl_stub_ret_503b(void) { }

void desc_vtbl_stub_ret_503c(void) { }

uint16_t desc_vtbl_stub_ff03_503d(uint16_t param_1)

{
  return 0xff03;
}

void desc_vtbl_stub_ret_504b(void) { }

void desc_vtbl_stub_ret_504c(void) { }

void desc_vtbl_stub_ret_504d(void) { }

void desc_vtbl_stub_ret_504e(void) { }

void desc_vtbl_stub_ret_504f(void) { }

void desc_vtbl_stub_ret_5050(void) { }

void desc_vtbl_stub_ret_5051(void) { }

void desc_vtbl_stub_ret_5052(void) { }

void desc_vtbl_stub_ret_5053(void) { }

void desc_vtbl_stub_ret_5054(void) { }

void desc_vtbl_stub_ret_5055(void) { }

void desc_vtbl_stub_ret_5056(void) { }

void desc_vtbl_stub_ret_5057(void) { }
