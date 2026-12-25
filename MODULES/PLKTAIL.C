/* PLKTAIL.C -- Bank-4E tail: descriptor table, pointer pairs, banner, void/ret stubs and gap blocks.
 * Window 4e, logical 7205-731D; 13 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_b4e_stub_void_7300
	.public	_b4e_stub_void_72f5
	.public	_b4e_stub_void_72ea
	.public	_b4e_stub_void_72df
	.public	_b4e_stub_void_72d4
#endasm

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
#include "PCHANST.H"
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
#include "PCHAN.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "Z180.H"


#include <STRING.H>


#include "CPUZ180.H"
#include "PCHBMAIN.H"
#include "PLKTAIL.H"
























/* ---- functions this module calls ---- */
extern void desc_pool_release(uint8_t cls, uint32_t *p);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void event_log_post(uint8_t a, uint8_t b, uint8_t c, void *d);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void pchan_b_close_link(void);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
uint32_t b4e_split_72b1(void);
void periph_noop_one_arg_stub(uint16_t param_1);
void b4e_stub_void_72d4(uint16_t param_1);
void b4e_stub_void_72df(uint16_t param_1);
void b4e_stub_void_72ea(uint16_t param_1);
void b4e_stub_void_72f5(uint16_t param_1);
void b4e_stub_void_7300(uint16_t param_1);
void ret_stub_b4e_730b(void);
void periph_empty_stub_a(void);
void periph_empty_stub_b(void);
void periph_empty_stub_c(void);
void periph_empty_stub_d(void);
uint16_t pchan_b_stub_ret_ff(uint16_t param_1);

/* pchan_b_desc_tbl @ 4e:7205-7295: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t pchan_b_desc_tbl[144] = {
    0xff, 0x06, 0x01, 0x02, 0x00, 0x00, 0x90,
    0xff, 0x06, 0x01, 0x02, 0x00, 0x06, 0x90,
    0xff, 0x06, 0x01, 0x02, 0x00, 0x05, 0x90,
    0xff, 0x06, 0x01, 0x02, 0x00, 0x02, 0x93,
    0xff, 0x06, 0x01, 0x02, 0x00, 0x00, 0x6d,
    0x04, 0x06, 0x01, 0x02, 0x00, 0x05, 0x93,
    0x04, 0x06, 0x01, 0x02, 0x00, 0x00, 0x6f,
    0x03, 0x06, 0x00, 0x05, 0x00, 0xec, 0x02, 0x00, 0x00, 0x00,
    0x03, 0x06, 0x00, 0x05, 0x00, 0xec, 0x00, 0x00, 0x00, 0x00,
    0x05, 0x06, 0x00, 0x09, 0x00, 0xec, 0xc4, 0x00, 0x00, 0x03, 0x01, 0x00, 0x00, 0xfe,
    0x05, 0x06, 0x00, 0x09, 0x00, 0xec, 0xc4, 0x00, 0x00, 0x03, 0x02, 0x00, 0x00, 0xfe,
    0x05, 0x06, 0x00, 0x09, 0x00, 0xec, 0xc4, 0x00, 0x00, 0x03, 0xff, 0x00, 0x00, 0xfe,
    0x05, 0x06, 0x00, 0x08, 0x00, 0xec, 0xc6, 0x00, 0x00, 0x03, 0x01, 0x00, 0x00, 0x00,
    0x06, 0x00, 0x05, 0x00, 0xec, 0x18, 0x00, 0x00, 0x00, 0x05, 0x06, 0x00, 0xfe, 0x00, 0x00, 0x06, 0x00, 0xfe, 0x00,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* pchan_b_ptr_pairs @ 4e:7295-729d: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const struct b4e_ptr_pair pchan_b_ptr_pairs[2] = { { 0xc0ec, 0 }, { 0xc2ec, 0 } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* pchan_b_banner @ 4e:729d-72b1: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t pchan_b_banner[20] = { 'M','i','l','l','e','n','n','i','u','m',' ','P','a','y','p','h','o','n','e', 0 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

uint32_t b4e_split_72b1(void)
{
    if (plk_tail_flags & 0x80)
        return plk_tail_result_dword;
    return 0;
}

void periph_noop_one_arg_stub(uint16_t param_1) { (void)param_1; }

void b4e_stub_void_72d4(uint16_t param_1) { (void)param_1; }

void b4e_stub_void_72df(uint16_t param_1) { (void)param_1; }

void b4e_stub_void_72ea(uint16_t param_1) { (void)param_1; }

void b4e_stub_void_72f5(uint16_t param_1) { (void)param_1; }

void b4e_stub_void_7300(uint16_t param_1) { (void)param_1; }

void ret_stub_b4e_730b(void) { }

void periph_empty_stub_a(void) { }

void periph_empty_stub_b(void) { }

void periph_empty_stub_c(void) { }

void periph_empty_stub_d(void) { }

uint16_t pchan_b_stub_ret_ff(uint16_t param_1)

{
  return 0xff;
}
