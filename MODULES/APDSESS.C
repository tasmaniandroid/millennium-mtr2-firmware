/* APDSESS.C -- APDU session state clear aliases, ctl dispatch and ret stubs.
 * Window 78, logical 60D9-6130; 7 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_apdu_op_ret_0_stub_a
	.public	_apdu_op_ret_0_stub_c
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
/* prototypes from APDSESS.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern uint16_t apdu_op_ret_0_stub_a(uint16_t arg);
extern uint8_t apdu_op_ret_0_stub_c(void);



/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
uint16_t apdu_op_return_sw_ok_stub(uint16_t arg);
void apdu_session_state_clear(void);
void apdu_sess_state_clear_alias_a(void);
void apdu_sess_state_clear_alias_b(void);
uint16_t apdu_session_ctl_dispatch(uint8_t ctl);
uint8_t apdu_op_ret_0_stub_c(void);
uint16_t apdu_op_ret_0_stub_a(uint16_t arg);

uint16_t apdu_op_return_sw_ok_stub(uint16_t arg) { return SW_OK; }

void apdu_session_state_clear(void)       { apdu_sess_state = 0; }        /* 60e7 */

void apdu_sess_state_clear_alias_a(void) { apdu_session_state_clear(); }

void apdu_sess_state_clear_alias_b(void) { apdu_session_state_clear(); }

uint16_t apdu_session_ctl_dispatch(uint8_t ctl)
{
    switch (ctl) {
    case 0: apdu_sess_state_clear_alias_a(); break;
    case 1: apdu_session_state_clear(); break;
    case 2: apdu_sess_state_clear_alias_b(); break;
    }
    return SW_OK;
}

uint8_t  apdu_op_ret_0_stub_c(void)         { return 0; }        /* 6121: xor a / ret (byte ret, no frame) */

uint16_t apdu_op_ret_0_stub_a(uint16_t arg) { return 0; }        /* 6123 */
