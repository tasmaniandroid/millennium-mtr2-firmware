/* CRDASCI0.C -- Card ASCI0 driver: rx/tx start/stop, interrupt dispatch, format and error mask, configure, timeout tick.
 * 13 C function(s).
 */
/* Z180 port numbers for the in0/out0 intrinsics */
#asm
CNTLA0	.equ	000h
CNTLB0	.equ	002h
RDR0	.equ	008h
STAT0	.equ	004h
TDR0	.equ	006h
#endasm

#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDTYPS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "APDUFN.H"
#include "HW.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "Z180.H"
#include "CRDASCI0.H"

#pragma pack(push, 1)

struct card_req { uint8_t id, ins, mode; uint16_t len; uint8_t data[5]; };

#pragma pack(pop)

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void card_asci0_rx_start(void);
void card_asci0_rx_stop(void);
void card_asci0_tx_start(void);
void card_asci0_tx_stop(void);
void card_asci0_tx_int_disable(void);
void card_asci0_disable(void);
void card_asci0_isr_dispatch(void);
void card_jump_via_8a07_handler(void);
void card_asci0_set_format(char fmt);
void card_asci0_set_errmask_0x20(void);
void card_asci0_configure(char arg, char fmt_sel);
void card_call_timeout_cb(void);
void card_asci0_timeout_tick(void);

void card_asci0_rx_start(void)  { in0(RDR0); out0(CNTLA0, (uint8_t)((in0(CNTLA0) | CNTLA_RE) & ~CNTLA_EFR)); IO_SET(STAT0, STAT_RIE); }

void card_asci0_rx_stop(void)   { IO_CLR(STAT0, STAT_RIE); IO_CLR(CNTLA0, CNTLA_RE); }

void card_asci0_tx_start(void)  { IO_SET(CNTLA0, CNTLA_TE | CNTLA_EFR); IO_SET(STAT0, STAT_TIE); }

void card_asci0_tx_stop(void)   { IO_CLR(STAT0, STAT_TIE); out0(CNTLA0, (uint8_t)((in0(CNTLA0) & ~CNTLA_TE) | CNTLA_EFR)); }

void card_asci0_tx_int_disable(void) { IO_CLR(STAT0, STAT_TIE); }

void card_asci0_disable(void)   { IO_AND(CNTLA0, 0x9f); out0(STAT0, 0); }

void card_asci0_isr_dispatch(void)
{
    /* first test REUSES A from the store (assign-in-cond, no reload == ROM); later reads reload (per-site) */
    if ((card_asci0_stat_copy = in0(STAT0)) & (STAT_RDRF | STAT_ERR)) {
        card_asci0_rdr_copy = in0(RDR0);
        if (card_asci0_stat_copy & STAT_ERR)
            IO_CLR(CNTLA0, CNTLA_EFR);                          /* reset error flags */
        if (card_asci0_errmask ^ (card_asci0_stat_copy & STAT_ERR))   /* ROM uses xor l for the inequality; err_cb is the fall-through */
            card_err_cb((struct card_ctx *)&card_cb_ctx.p, card_asci0_stat_copy & STAT_ERR, card_asci0_rdr_copy);
        else
            card_rx_cb((struct card_ctx *)&card_cb_ctx.p, card_asci0_rdr_copy);
    }
    if ((card_asci0_stat_copy & (STAT_TDRE | STAT_TIE)) == (STAT_TDRE | STAT_TIE))
        out0(TDR0, card_tx_cb((struct card_ctx *)&card_cb_ctx.p));     /* The ROM shows a literal 0x13: noise, value is the callback result */
}

void card_jump_via_8a07_handler(void) { ((void (*)(void))(uintptr_t)card_proto_handler_vector)(); }

void card_asci0_set_format(char fmt)   /* ROM reads only the low byte (ld a,(ix+4); or a / cp 1) -- char, per byte-exact diff */
{
    if (fmt == 0) {
        IO_CLR(CNTLA0, CNTLA_MOD1);
    } else {
        IO_SET(CNTLA0, CNTLA_MOD1);
        if (fmt == 1)
            IO_SET(CNTLB0, 0x10);
    }
}

void card_asci0_set_errmask_0x20(void) { card_asci0_errmask = 0x20; }

void card_asci0_configure(char arg, char fmt_sel)
{
    out0(STAT0, 0);
    out0(CNTLB0, 9);                             /* divide ratio -- clock selection for ISO rate (inferred) */
    if (fmt_sel == 1)
        out0(CNTLA0, 6);
    else
        out0(CNTLA0, 7);
    card_asci0_set_format(arg);                  /* ROM passes the FIRST param here (the ROM's 0x5152 was return-addr noise) */
    card_asci0_errmask = 0;                      /* xor a; ld (cbc4),a -- the xor a is ONLY the errmask store; HL unset -> VOID, no return 0 (a return 0 adds a spurious ld hl,0) */
}

void card_call_timeout_cb(void)
{
    card_ctx((struct card_ctx *)&card_cb_ctx.p);
}

void card_asci0_timeout_tick(void)
{
    if (card_timeout_ticks > 0 && --card_timeout_ticks == 0 && card_ctx != 0)
        card_ctx((struct card_ctx *)&card_cb_ctx.p);   /* arg = &8a13 immediate == ROM */
}
