/* STBRET78.C -- Bank-78 return-value stubs and gap block (ret/ret0/ff03/nop).
 * 13 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
uint8_t apdu_stub_return_zero_void_args(void);
uint16_t apdu_op_ret_bad_arg_stub_a(uint16_t arg);
void apdu_op_noop_stub_a(void);
uint16_t apdu_op_ret_bad_arg_stub_b(uint16_t arg);
void apdu_op_noop_stub_b(void);
uint16_t apdu_op_ret_bad_arg_stub_c(uint16_t arg);
void apdu_stub_ret_after_bad_arg_c(void);
uint16_t apdu_stub_return_zero_one_arg(uint16_t param_1);
unsigned char apdu_stub_return_zero_u8(void);
void nop_stub(uint16_t a);
void nop_stub_one_arg(uint16_t a);
void apdu_empty_stub_void(void);
void bank78_empty_stub(void);

uint8_t apdu_stub_return_zero_void_args(void) { return 0; }

uint16_t apdu_op_ret_bad_arg_stub_a(uint16_t arg) { return ST_BAD_ARG; } /* 6136 */

void     apdu_op_noop_stub_a(void)       { }

uint16_t apdu_op_ret_bad_arg_stub_b(uint16_t arg) { return ST_BAD_ARG; } /* 6145 */

void     apdu_op_noop_stub_b(void)       { }

uint16_t apdu_op_ret_bad_arg_stub_c(uint16_t arg) { return ST_BAD_ARG; } /* 2.12 723a (new): third ff03 stub */

void     apdu_stub_ret_after_bad_arg_c(void) { }                        /* 2.12 7248 (new) */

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
