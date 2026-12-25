/* CRDT1.C -- Card ASCI0 driver and T=1 protocol engine; card T=1 tx done. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 5d, logical 5000-6C19; 58 C function(s), 10 assembly routine(s).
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
#include "TCB.H"
#include "SLOTTAB.H"
#include "REC33.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "PCHANREC.H"
#include "NCCRING.H"
#include "NCCQUEUE.H"
#include "DESCBLK.H"
#include "CARDTYPS.H"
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
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "Z180.H"
#include "APDSEND.H"
#include "CRCRNG.H"
#include "CRDT1.H"
#include "CRDTABLE.H"











#pragma pack(push, 1)

struct card_req { uint8_t id, ins, mode; uint16_t len; uint8_t data[5]; };

#pragma pack(pop)

#define PCB_I 0x00



/* ---- functions this module calls ---- */
extern void card_asci0_rx_stop_far(void);
extern void card_asci0_tx_int_disable_far(void);
extern void card_asci0_tx_start_far(void);
extern void card_asci0_tx_stop_far(void);
extern void  card_set_handler_table();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void card_task_event_dispatch(struct card_ctx *c, uint8_t ev);
extern uint16_t  memcpy();   /* K&R: this module's ROM code passes default-promoted arguments */
extern uint8_t *memset_alt(uint8_t *d, uint8_t c, uint16_t n);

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
uint8_t card_atr_tck_required(void);
void card_atr_rx_store_byte(uint8_t b);
void card_atr_rx_tck_byte(uint8_t b);
void card_atr_rx_historical_byte(uint8_t b);
void card_atr_rx_interface_byte(uint8_t b);
void card_atr_rx_t0_byte(uint8_t b);
void card_atr_rx_byte_dispatch(struct card_ctx *c, uint8_t raw);
void card_atr_rx_flag_check_dispatch(struct card_ctx *p, uint8_t fl, uint8_t c);
uint16_t card_atr_rx_timeout(struct card_ctx *c);
void card_slot_init_dir_ts(struct card_slot *slot);
void card_t0_after_store(void);
void card_t0_rx_store_byte(uint8_t b);
void card_t0_tx_wait_count_next(struct card_ctx *c);
void card_t0_ack_all(void);
void card_t0_rx_procedure_byte(uint8_t b);
void card_t0_send_header(void);
void card_t0_clear_rxlen_variant(struct card_ctx *c);
void card_t0_rx_byte_dispatch(struct card_ctx *c, uint8_t raw);
uint16_t card_t0_tx_next_byte(struct card_ctx *c);
uint8_t card_t1_epilogue_is_crc(void);
uint8_t card_t1_ck_clear_and_no_flag8(void);
void card_t1_checksum_update(uint8_t b);
void card_t1_rx_inf_byte(uint8_t b);
void card_t1_rx_epilogue_byte(uint8_t b);
void card_t1_tx_block_start(void);
void card_t1_send_s_block(uint8_t type);
void card_t1_send_s_block_with_inf(uint8_t type, uint8_t *inf);
void card_t1_send_r_block(uint8_t nr, uint8_t err);
void card_t1_send_first_i_block(void);
void card_t1_resend_block(void);
void card_t1_error_retry(uint8_t err);
void card_t1_rx_s_block_handler(uint8_t type);
void card_t1_rx_finish(void);
void card_t1_exchange_ctx_init(void);
void card_t1_next_rx_len(void);
void card_t1_rx_done_callback(uint8_t b);
void card_t1_set_rx_len_from_cmd(struct card_ctx *c);
void card_t1_wait_count_next_state(struct card_ctx *c);
void card_t1_timer_expiry_by_mode(struct card_ctx *p);
void card_t1_start_exchange(struct card_ctx *c);
void card_t1_rx_byte_dispatch_direct(struct card_ctx *c, uint8_t b);
void card_t1_rx_byte_dispatch_inv(struct card_ctx *c, uint8_t b);
void card_t1_tx_state_call(struct card_ctx *c);
uint16_t card_t1_tx_state_call_inverse(struct card_ctx *c);
uint16_t card_t1_tx_done(struct card_ctx *c);
void card_t0_rx_ack_byte(struct card_ctx *c, uint8_t b);
void card_t0_tx_wait_count_setup_buf(struct card_ctx *c);
void card_t1_rx_prologue_byte(struct card_ctx *c, uint8_t b);
uint8_t card_t1_tx_byte(struct card_ctx *c);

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

/* ---- natural boundary: the ASCI0 driver above, the protocol engine (timeouts, ATR, T=0/T=1) below.  Not split into two modules: the part above
   (346 bytes) would have fitted the 6303-byte free tail of window 5a, so SLINK's next-fit would
   have placed it there; the ROM keeps it here, which one object explains without a bank break. ---- */

void card_call_timeout_cb(void)
{
    card_ctx((struct card_ctx *)&card_cb_ctx.p);
}

void card_asci0_timeout_tick(void)
{
    if (card_timeout_ticks > 0 && --card_timeout_ticks == 0 && card_ctx != 0)
        card_ctx((struct card_ctx *)&card_cb_ctx.p);   /* arg = &8a13 immediate == ROM */
}

uint8_t card_atr_tck_required(void)
{
    /* frameless-from-global (re-read per access, no local/param); D9 *(aux+1)=inc; D10 chained +5=inc-run;
     * flat goto layout == ROM: both &0xf and &0x80 return 1 (shared ld a,1 @51ce); shared ret0 @51d2.
     * NB the ROM's `return a[5]&0xf` was wrong -- ROM returns 1 for that case too. */
    if ((*(card_atr_ctx->aux + 1) & 0x80) == 0) goto ret0;
    if (*(((((card_atr_ctx->aux + 1) + 1) + 1) + 1) + 1) & 0x0f) goto ret1;
    if ((*(((((card_atr_ctx->aux + 1) + 1) + 1) + 1) + 1) & 0x80) == 0) goto ret0;
ret1:
    return 1;
ret0:
    return 0;
}

void card_atr_rx_store_byte(uint8_t b)
{
    if (--card_atr_ctx->count != 0)
        *card_atr_ctx->ptr++ = b;
}

void card_atr_rx_tck_byte(uint8_t b)
{
    card_atr_ctx->aux[0x51] = b;
    card_atr_ctx->ck[0] ^= b;
    if (card_atr_ctx->ck[0] == 0) card_task_event_dispatch(card_atr_ctx, 1);
    else card_task_event_dispatch(card_atr_ctx, 6);
}

void card_atr_rx_historical_byte(uint8_t b)
{
    *card_atr_ctx->ptr++ = b;
    card_atr_ctx->ck[0] ^= b;
    if (--card_atr_ctx->count == 0) {
        if (card_atr_tck_required())
            card_atr_ctx->rx_state = (card_state_fn)card_atr_rx_tck_byte;   /* 0x5203 */
        else
            card_task_event_dispatch(card_atr_ctx, EV_ATR_OK);                        /* ROM pushes 1 */
    }
}

void card_atr_rx_interface_byte(uint8_t b)
{
    while ((card_atr_ctx->count & 0x10) == 0) {   /* skip absent TAi/TBi/TCi slots in the Y nibble */
        card_atr_ctx->ptr++;
        card_atr_ctx->count = (uint16_t)card_atr_ctx->count >> 1;   /* ROM promotes to 16-bit (ld h,0;srl h;rr l) + materializes in BC before storing low byte */
    }
    *card_atr_ctx->ptr = b;
    card_atr_ctx->ck[0] ^= b;
    card_atr_ctx->count &= 0xef;
    if ((card_atr_ctx->count & 0xf0) == 0) {
        if ((card_atr_ctx->count & 1) != 0 && (b & 0xf0) != 0) {   /* TDi announces another group */
            card_atr_ctx->ptr++;
            card_atr_ctx->count = (b & 0xf0) | 8;
        } else {                                                   /* -> historical bytes */
            if ((card_atr_ctx->count = card_atr_ctx->aux[1] & 0x0f) != 0) {   /* K from T0; ROM reuses the value (no reload) */
                card_atr_ctx->rx_state = (card_state_fn)card_atr_rx_historical_byte;  /* 0x5256 */
                card_atr_ctx->ptr = card_atr_ctx->aux + 0x42;
            } else if (card_atr_tck_required()) {
                card_atr_ctx->rx_state = (card_state_fn)card_atr_rx_tck_byte;         /* 0x5203 */
            } else {
                card_task_event_dispatch(card_atr_ctx, EV_ATR_OK);
            }
        }
    }
}

void card_atr_rx_t0_byte(uint8_t b)
{
    card_atr_ctx->ck[0] ^= b;
    if (((card_atr_ctx->aux[1] = b) & 0xf0) != 0) {   /* T0 byte; interface bytes present (ROM reuses b, no reload) */
        card_atr_ctx->rx_state = (card_state_fn)card_atr_rx_interface_byte;   /* 0x52b6 */
        card_atr_ctx->ptr = card_atr_ctx->aux + 2;
        card_atr_ctx->count = (b & 0xf0) | 8;
    } else {
        if (((card_atr_ctx->count = b) & 0x0f) != 0) {
            card_atr_ctx->rx_state = (card_state_fn)card_atr_rx_historical_byte; /* 0x5256 */
            card_atr_ctx->ptr = card_atr_ctx->aux + 0x42;
        }
    }
}

/* card_atr_rx_ts_byte (5d:5469): hand-written routine in ASM\CRDT1.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
void card_atr_rx_ts_byte()
{
#asm
	.include	"ASM\CRDT1.ASI"
#endasm
}

void card_atr_rx_byte_dispatch(struct card_ctx *c, uint8_t raw)
{
    card_atr_ctx = c;
    card_task_event_dispatch(card_atr_ctx, EV_BYTE);
    if (card_atr_ctx->rx_state != 0) {
        ((void (*)())card_atr_ctx->rx_state)(card_byte_inverse_convert(card_atr_ctx->cfg[1], raw));
    }
}

void card_atr_rx_flag_check_dispatch(struct card_ctx *p, uint8_t fl, uint8_t c)
{
    if (!(fl & (STAT_OVRN | STAT_FE))) {
        if ((uint16_t)card_atr_rx_ts_byte == *(uint16_t *)((uint8_t *)p + 0x14)) {
            *(uint8_t *)(*(uint16_t *)((uint8_t *)p + 3) + 1) = 0x3f;
            card_atr_rx_byte_dispatch(p, c);
        } else {
            card_task_event_dispatch(p, 6);
        }
    } else {
        card_task_event_dispatch(p, 2);
    }
}

uint16_t card_atr_rx_timeout(struct card_ctx *c)
{
    card_asci0_tx_stop_far();
    card_task_event_dispatch(c, EV_ERROR);
    return 0;
}

void card_slot_init_dir_ts(struct card_slot *slot)
{
    card_asci0_disable();
    card_asci0_configure(2, 2);
    slot->ts = TS_DIRECT;
    (&slot->protocol)[0xe] = 0;
    (&slot->protocol)[0xf] = 0;
    memset_alt(slot->atr, 0, 0x52);
    card_set_handler_table(slot, 0, (uint16_t)card_atr_rx_byte_dispatch, (uint16_t)card_atr_rx_timeout, (uint16_t)card_atr_rx_flag_check_dispatch, 0);
    *(uint16_t *)((uint8_t *)(slot->card_slot2_buf_ptr + 0xa) + 0x14) = (uint16_t)card_atr_rx_ts_byte;
    *(uint16_t *)((uint8_t *)(slot->card_slot2_buf_ptr + 0xa) + 5) = (uint16_t)slot->atr;
    *(uint16_t *)((uint8_t *)(slot->card_slot2_buf_ptr + 0xa) + 3) = (uint16_t)&slot->protocol;
}

void card_t0_after_store(void)
{
    card_t0_ctx->timeout = 0;                            /* frameless-from-global */
    if (*(card_t0_ctx->rx_dst - 2) == 0x61) {            /* D9: *(p-N) -> dec hl;dec hl, not ld de,-N;add */
        card_apdu_hdr_build_c0(card_t0_ctx, 0, *(card_t0_ctx->rx_dst - 1));  /* stub 34ea (ctx, 0, SW2) */
        card_t0_send_header();                           /* 5aa9 (now 0-arg) */
    } else {
        card_task_event_dispatch(card_t0_ctx, EV_CTX_DONE);        /* stub 358c */
    }
}

void card_t0_rx_store_byte(uint8_t b)
{
    *card_t0_ctx->rx_dst++ = b;
    (*(uint16_t *)(void *)(card_t0_ctx->resp + 2))++;
    card_t0_after_store();
}

/* card_t0_rx_ack_byte (5d:5796): hand-written routine in ASM\CRDT1_2.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
void card_t0_rx_ack_byte()
{
#asm
	.include	"ASM\CRDT1_2.ASI"
#endasm
}

void card_t0_tx_wait_count_next(struct card_ctx *c)
{
    if (--card_t0_ctx->wait == 0) {
        card_t0_ctx->count = (uint16_t)(card_t0_ctx->cmd + 4 + 4 + 1) + *(card_t0_ctx->cmd + 4 + 4) - (uint16_t)card_t0_ctx->ptr;
        card_t0_ctx->rx_state = (card_state_fn)card_t0_rx_procedure_byte;     /* (ctx+0x14 := 0x592c) */
    }
}

void card_t0_ack_all(void)
{
    if (*(uint16_t *)(void *)(card_t0_ctx->cmd + 2) > 5) {   /* frameless-from-global; word read */
        card_t0_ctx->rx_state = (card_state_fn)card_t0_tx_wait_count_next;
        card_t0_ctx->wait = card_t0_ctx->count;
        card_asci0_tx_start();                           /* 5027 */
    } else {
        card_t0_ctx->rx_state = (card_state_fn)card_t0_rx_ack_byte;
        card_t0_ctx->timeout = (uint16_t)(*(uint16_t *)(void *)(card_t0_ctx->cfg + 5) + 1);
        card_t0_ctx->mode = 0;
    }
}

void card_t0_rx_procedure_byte(uint8_t b)
{
    if (b == 0x60) {
        card_t0_ctx->timeout = (uint16_t)(*(uint16_t *)(void *)(card_t0_ctx->cfg + 5) + 1);
        card_t0_ctx->mode = 0;
        return;
    }
    switch ((uint8_t)(b ^ card_t0_ctx->hdr[1])) {            /* hdr[1] = INS */
    case 0xfe:
    case 0xff:                                           /* ~INS / ~INS+1: one byte at a time */
        if (card_t0_ctx->count > 0) { card_t0_ctx->count = 1; card_t0_ack_all(); }
        break;
    case 0:
    case 1:                                              /* INS / INS+1: rest as one block */
        if (card_t0_ctx->count > 0) card_t0_ack_all();
        break;
    default:                                             /* SW1 */
        *card_t0_ctx->rx_dst++ = b;
        (*(uint16_t *)(void *)(card_t0_ctx->resp + 2))++;
        card_t0_ctx->rx_state = (card_state_fn)card_t0_rx_store_byte;   /* SW2 next (ctx+0x14 := 0x575d) */
        card_t0_ctx->timeout = (uint16_t)(*(uint16_t *)(void *)(card_t0_ctx->cfg + 5) + 1);
        card_t0_ctx->mode = 0;
        break;
    }
}

/* card_t0_tx_wait_count_setup_buf (5d:5a1e): hand-written routine in ASM\CRDT1_3.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
void card_t0_tx_wait_count_setup_buf()
{
#asm
	.include	"ASM\CRDT1_3.ASI"
#endasm
}

void card_t0_send_header(void)
{
    memcpy(card_t0_ctx->hdr, card_t0_ctx->cmd + 4, 5);         /* 1219 memcpy, not inline loop */
    *(uint16_t *)(void *)(card_t0_ctx->resp + 2) = 0;          /* word store */
    memset_alt(card_t0_ctx->resp + 4, 0, 0x100);                  /* 1239 memset_alt, not inline loop */
    card_t0_ctx->count = card_t0_ctx->wait = 5;   /* chain: wait stored first (A=5), count reuses A */
    card_t0_ctx->ptr = card_t0_ctx->hdr;
    card_t0_ctx->rx_dst = card_t0_ctx->resp + 4;
    card_t0_ctx->rx_state = (card_state_fn)card_t0_tx_wait_count_setup_buf;   /* (ctx+0x14 := 0x5a1e) */
    card_asci0_rx_start();
    card_asci0_tx_start();
}

void card_t0_clear_rxlen_variant(struct card_ctx *c)
{
    (void)c;
    card_t0_ctx->timeout = 0;
    card_task_event_dispatch(card_t0_ctx, 2);
}

/* card_t0_ctx_set_send_header (5d:5b74): ROM: 5d:5b74 (was b5d_gap_5b74) -- hand assembly, ASM\CRDT1_4.ASI */
#asm
	.cseg
	.include	"ASM\CRDT1_4.ASI"
#endasm

void card_t0_rx_byte_dispatch(struct card_ctx *c, uint8_t raw)
{
    card_t0_ctx = c;
    if (card_t0_ctx->rx_state != 0) {
        ((void (*)())card_t0_ctx->rx_state)(card_byte_inverse_convert(card_t0_ctx->cfg[1], raw));
    }
}

uint16_t card_t0_tx_next_byte(struct card_ctx *c)
{
    card_t0_ctx = c;
    if (card_t0_ctx->count != 0) {
        if (--card_t0_ctx->count == 0)
            card_asci0_tx_int_disable_far();
        return card_byte_inverse_convert(card_t0_ctx->cfg[1], *card_t0_ctx->ptr++);
    }
    while (1) { }                             /* ROM: dead loop on underflow (firmware bug trap) */
    return 0;
}

/* b5d_t0_tx_done_cb_5c76 (5d:5c76): bank 5d 5c76-5ca9, 52 B)  hand-asm, transcribed the transcription step -- hand assembly, ASM\CRDT1_5.ASI */
#asm
	.cseg
	.include	"ASM\CRDT1_5.ASI"
#endasm

/* card_inv_tab @ 5d:5caa-5daa: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const uint8_t card_inv_tab[256] = {
    0xff, 0x7f, 0xbf, 0x3f, 0xdf, 0x5f, 0x9f, 0x1f, 0xef, 0x6f, 0xaf, 0x2f, 0xcf, 0x4f, 0x8f, 0x0f,
    0xf7, 0x77, 0xb7, 0x37, 0xd7, 0x57, 0x97, 0x17, 0xe7, 0x67, 0xa7, 0x27, 0xc7, 0x47, 0x87, 0x07,
    0xfb, 0x7b, 0xbb, 0x3b, 0xdb, 0x5b, 0x9b, 0x1b, 0xeb, 0x6b, 0xab, 0x2b, 0xcb, 0x4b, 0x8b, 0x0b,
    0xf3, 0x73, 0xb3, 0x33, 0xd3, 0x53, 0x93, 0x13, 0xe3, 0x63, 0xa3, 0x23, 0xc3, 0x43, 0x83, 0x03,
    0xfd, 0x7d, 0xbd, 0x3d, 0xdd, 0x5d, 0x9d, 0x1d, 0xed, 0x6d, 0xad, 0x2d, 0xcd, 0x4d, 0x8d, 0x0d,
    0xf5, 0x75, 0xb5, 0x35, 0xd5, 0x55, 0x95, 0x15, 0xe5, 0x65, 0xa5, 0x25, 0xc5, 0x45, 0x85, 0x05,
    0xf9, 0x79, 0xb9, 0x39, 0xd9, 0x59, 0x99, 0x19, 0xe9, 0x69, 0xa9, 0x29, 0xc9, 0x49, 0x89, 0x09,
    0xf1, 0x71, 0xb1, 0x31, 0xd1, 0x51, 0x91, 0x11, 0xe1, 0x61, 0xa1, 0x21, 0xc1, 0x41, 0x81, 0x01,
    0xfe, 0x7e, 0xbe, 0x3e, 0xde, 0x5e, 0x9e, 0x1e, 0xee, 0x6e, 0xae, 0x2e, 0xce, 0x4e, 0x8e, 0x0e,
    0xf6, 0x76, 0xb6, 0x36, 0xd6, 0x56, 0x96, 0x16, 0xe6, 0x66, 0xa6, 0x26, 0xc6, 0x46, 0x86, 0x06,
    0xfa, 0x7a, 0xba, 0x3a, 0xda, 0x5a, 0x9a, 0x1a, 0xea, 0x6a, 0xaa, 0x2a, 0xca, 0x4a, 0x8a, 0x0a,
    0xf2, 0x72, 0xb2, 0x32, 0xd2, 0x52, 0x92, 0x12, 0xe2, 0x62, 0xa2, 0x22, 0xc2, 0x42, 0x82, 0x02,
    0xfc, 0x7c, 0xbc, 0x3c, 0xdc, 0x5c, 0x9c, 0x1c, 0xec, 0x6c, 0xac, 0x2c, 0xcc, 0x4c, 0x8c, 0x0c,
    0xf4, 0x74, 0xb4, 0x34, 0xd4, 0x54, 0x94, 0x14, 0xe4, 0x64, 0xa4, 0x24, 0xc4, 0x44, 0x84, 0x04,
    0xf8, 0x78, 0xb8, 0x38, 0xd8, 0x58, 0x98, 0x18, 0xe8, 0x68, 0xa8, 0x28, 0xc8, 0x48, 0x88, 0x08,
    0xf0, 0x70, 0xb0, 0x30, 0xd0, 0x50, 0x90, 0x10, 0xe0, 0x60, 0xa0, 0x20, 0xc0, 0x40, 0x80, 0x00,
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* card_t1_xchg_done_clr_ctx30 (5d:5daa): hand-written routine in ASM\CRDT1_6.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
void card_t1_xchg_done_clr_ctx30()
{
#asm
	.include	"ASM\CRDT1_6.ASI"
#endasm
}

uint8_t card_t1_epilogue_is_crc(void) { return ((card_t1_ctx->cfg[7] & CFG_FLAG_CRC) == CFG_FLAG_CRC) ? 1 : 0; }

uint8_t card_t1_ck_clear_and_no_flag8(void)
{
    return (uint8_t)((((card_t1_ctx->ck[0] | card_t1_ctx->ck[1]) == 0) && ((card_t1_ctx->flags & 0x08) == 0)) ? 1 : 0);
}

void card_t1_checksum_update(uint8_t b)
{
    if ((CFG_FLAGS(card_t1_ctx) & 2) == 2)
        crc16_table_lookup_bank51(card_t1_ctx->ck, b);
    else
        card_t1_ctx->ck[0] ^= b;
}

/* card_t1_rx_prologue_byte (5d:5e5d): hand-written routine in ASM\CRDT1_7.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
void card_t1_rx_prologue_byte()
{
#asm
	.include	"ASM\CRDT1_7.ASI"
#endasm
}

void card_t1_rx_inf_byte(uint8_t b)
{
    if ((card_t1_ctx->flags & 4) == 0) {
        card_t1_checksum_update(*card_t1_ctx->rx_dst++ = b);
    }
    if (--card_t1_ctx->count == 0) {
        card_t1_ctx->done = card_t1_rx_epilogue_byte;
        card_t1_ctx->count = (card_t1_epilogue_is_crc() == 1) ? 2 : 1;
    }
}

void card_t1_rx_epilogue_byte(uint8_t b)
{
    if (--card_t1_ctx->count == 0)
        card_t1_ctx->done = 0;
    card_t1_ctx->ck[card_t1_ctx->count] ^= b;
}

/* card_t1_tx_byte (5d:5fd7): hand-written routine in ASM\CRDT1_8.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
uint8_t card_t1_tx_byte()
{
#asm
	.include	"ASM\CRDT1_8.ASI"
#endasm
}

void card_t1_tx_block_start(void)
{
    *(uint16_t *)card_t1_ctx->ck = 0;                  /* ck (ctx+0x23) */
    card_t1_ctx->count = 3;                            /* ctx+0x12 */
    card_t1_ctx->ptr = &card_t1_ctx->tx_nad;           /* ctx+0x10 := ctx+0x1b */
    card_t1_ctx->tx_state = (card_state_fn)card_t1_tx_byte;   /* ctx+0x16 := card_t1_tx_byte */
    card_t1_ctx->wait = (uint8_t)(((&card_t1_ctx->tx_nad)[2] + 3) + (card_t1_epilogue_is_crc() == 1 ? 2 : 1)); /* ctx+0x13; tx_len via &tx_nad+2 */
    card_t1_ctx->timeout = (uint16_t)(*(uint16_t *)(void *)(card_t1_ctx->cfg + 0xc) + 1); /* ctx+0x30 */
    card_t1_ctx->mode = 1;                             /* ctx+0x2f */
    card_t1_ctx->rx_state = (card_state_fn)card_t1_set_rx_len_from_cmd;   /* ctx+0x14 := card_t1_set_rx_len_from_cmd */
}

void card_t1_send_s_block(uint8_t type)
{
    (&card_t1_ctx->tx_nad)[1] = (uint8_t)(type | PCB_S);   /* tx_pcb: ROM computes ctx+0x1b then ++ */
    *(&card_t1_ctx->tx_nad + 2) = 0;                       /* tx_len */
    card_t1_tx_block_start();
}

void card_t1_send_s_block_with_inf(uint8_t type, uint8_t *inf)
{
    (&card_t1_ctx->tx_nad)[1] = (uint8_t)(type | PCB_S);
    *(&card_t1_ctx->tx_nad + 2) = 1;
    card_t1_ctx->tx_src = inf;
    card_t1_tx_block_start();
}

void card_t1_send_r_block(uint8_t nr, uint8_t err)
{
    (&card_t1_ctx->tx_nad)[1] = (uint8_t)((err | PCB_R) | (nr ? 0x10 : 0));
    *(&card_t1_ctx->tx_nad + 2) = 0;
    card_t1_tx_block_start();
}

/* card_t1_send_i_block (5d:6229): hand-written routine in ASM\CRDT1_9.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
void card_t1_send_i_block()
{
#asm
	.include	"ASM\CRDT1_9.ASI"
#endasm
}

void card_t1_send_first_i_block(void)
{
    card_t1_ctx->tx_src = card_t1_ctx->tx_base;        /* ctx+0x25 := ctx+0x27 */
    card_t1_send_i_block();
}

void card_t1_resend_block(void)
{
    card_t1_ctx->tx_src -= *(&card_t1_ctx->tx_nad + 2);   /* tx_len as tx_nad+2 (0x1b+2) == ROM, frameless */
    card_t1_tx_block_start();
}

void card_t1_error_retry(uint8_t err)
{
    card_t1_ctx->flags &= 0xfb;
    if (++card_t1_ctx->err_retry <= 2) {
        if ((*(&card_t1_ctx->tx_nad + 1) & 0xe0) != 0xc0) {
            if (err != 0) {
                card_t1_send_r_block(card_t1_ctx->cfg[0xf], err);
            } else {
                if ((card_t1_ctx->cfg[0xe] == 0) == ((*(&card_t1_ctx->rx_nad + 1) & 0x10) == 0))
                    card_t1_send_first_i_block();
                else
                    card_t1_resend_block();
            }
        } else {
            card_t1_resend_block();
        }
        card_t1_ctx->resync_retry = 0;
    } else {
        if (card_t1_ctx->cfg[7] & 1) {
            if (++card_t1_ctx->resync_retry <= 3) { card_t1_send_s_block(0); return; }
        }
        card_t1_ctx->timeout = 0;
        card_task_event_dispatch(card_t1_ctx, 2);
    }
}

void card_t1_rx_s_block_handler(uint8_t type)
{
    card_t1_ctx->rx_dst = card_t1_ctx->rx_base;
    switch (type) {
    case 1:
        if (*(&card_t1_ctx->rx_nad + 2) == 1) {
            card_t1_ctx->cfg[8] = *card_t1_ctx->rx_dst;
            card_t1_send_s_block_with_inf(0x21, card_t1_ctx->rx_dst);
            card_t1_ctx->err_retry = 0;
        } else {
            card_t1_error_retry(2);
        }
        break;
    case 2:
        if (card_t1_ctx->flags & 1) {
            card_t1_send_s_block(0x22);
            card_t1_ctx->err_retry = 0;
        } else if (card_t1_ctx->flags & 2) {
            card_t1_send_s_block(0x22);
            card_t1_ctx->err_retry = 0;
        } else {
            card_t1_error_retry(2);
        }
        break;
    case 3:
        card_t1_ctx->bwt = *card_t1_ctx->rx_dst * *(uint16_t *)(void *)(card_t1_ctx->cfg + 10);
        card_t1_send_s_block_with_inf(0x23, card_t1_ctx->rx_dst);
        card_task_event_dispatch(card_t1_ctx, 7);
        card_t1_ctx->err_retry = 0;
        break;
    default:
        card_t1_error_retry(2);
        break;
    }
}

/* card_t1_rx_i_block_handler (5d:656e): hand-written routine in ASM\CRDT1_10.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
void card_t1_rx_i_block_handler()
{
#asm
	.include	"ASM\CRDT1_10.ASI"
#endasm
}

void card_t1_rx_finish(void)
{
    if (card_t1_ck_clear_and_no_flag8()) {
        switch ((&card_t1_ctx->rx_nad)[1] & 0xc0) {
        case PCB_I:
        case PCB_I_NS:                                                /* 6664: I-block */
            if (card_t1_ctx->flags & 0x01) {                          /* chaining in progress: protocol error */
                card_t1_send_s_block(0);
            } else if ((CFG_NR(card_t1_ctx) == 0) == (((&card_t1_ctx->rx_nad)[1] & PCB_I_NS) == 0)) {   /* N(S) == N(R) */
                CFG_NR(card_t1_ctx) = (uint8_t)(CFG_NR(card_t1_ctx) == 0);   /* toggle N(R) */
                *(uint16_t *)(card_t1_ctx->resp + 2) += (&card_t1_ctx->rx_nad)[2]; /* resp length += this block's INF */
                if ((&card_t1_ctx->rx_nad)[1] & PCB_I_MORE) {         /* M bit: acknowledge and continue */
                    card_t1_send_r_block(CFG_NR(card_t1_ctx), 0);
                    card_t1_ctx->rx_base = card_t1_ctx->rx_dst;
                    card_t1_ctx->flags |= 0x02;
                    card_t1_ctx->err_retry = 0;
                } else {
                    CFG_NS(card_t1_ctx) = (uint8_t)(CFG_NS(card_t1_ctx) == 0);   /* toggle N(S) */
                    card_t1_ctx->resp[0] = (uint8_t)(card_t1_ctx->rx_nad & 7);
                    card_t1_ctx->resp[1] = (card_t1_ctx->rx_nad >> 4) & 7;
                    card_t1_xchg_done_clr_ctx30();                     /* 5daa */
                }
            } else {                                                  /* 67ab: out-of-sequence */
                card_t1_error_retry(2);
            }
            break;
        case PCB_R:                                                   /* 67b6: R-block */
            if ((CFG_NS(card_t1_ctx) == 0) != (((&card_t1_ctx->rx_nad)[1] & 0x10) == 0)
                && !((&card_t1_ctx->tx_nad)[1] & 0x80)) {
                if (card_t1_ctx->flags & 0x01) {                      /* chaining: next fragment acknowledged */
                    CFG_NS(card_t1_ctx) = (uint8_t)(CFG_NS(card_t1_ctx) == 0);   /* toggle N(S) */
                    card_t1_ctx->tx_base = card_t1_ctx->tx_src;
                    card_t1_send_i_block();                           /* 6229 */
                } else {
                    card_t1_error_retry(2);                           /* unexpected ACK */
                }
            } else {
                card_t1_error_retry(0);
            }
            break;
        case PCB_S:                                                   /* 684f: S-block */
            if ((&card_t1_ctx->rx_nad)[1] & 0x20)
                card_t1_rx_i_block_handler((uint8_t)((&card_t1_ctx->rx_nad)[1] & 0x1f));   /* 656e */
            else
                card_t1_rx_s_block_handler((uint8_t)((&card_t1_ctx->rx_nad)[1] & 0x1f));   /* 6422 */
            break;
        }
    } else {
        card_t1_error_retry(1);                                       /* 689b */
    }
}

void card_t1_exchange_ctx_init(void)
{
    card_t1_ctx->tx_nad = (card_t1_ctx->cmd[0] & 7) | ((card_t1_ctx->cmd[1] & 7) << 4); /* 0x1b; cmd[0] first, int expr (16-bit to BC) */
    card_t1_ctx->tx_src = card_t1_ctx->tx_base = card_t1_ctx->cmd + 4; /* 0x27 then 0x25, cmd+4 reused in BC */
    card_t1_ctx->rx_base = card_t1_ctx->resp + 4;                    /* 0x2b */
    card_t1_ctx->bwt     = *(uint16_t *)(void *)(card_t1_ctx->cfg + 0x0a); /* 0x21 := *(cfg+0x0a) */
    card_t1_ctx->err_retry = 0;                                     /* 0x2d */
    card_t1_ctx->resync_retry = 0;                                  /* 0x2e */
    card_t1_ctx->flags = 0;                                         /* 0x00 */
}

void card_t1_next_rx_len(void)
{
    *(uint16_t *)card_t1_ctx->ck = 0;                 /* ck[0]=ck[1]=0 (ctx+0x23) */
    card_t1_ctx->flags &= (uint8_t)~0x08;             /* ctx+0x00 */
    card_t1_ctx->count = 3;                           /* ctx+0x12 */
    card_t1_ctx->ptr = &card_t1_ctx->rx_nad;          /* ctx+0x10 := ctx+0x1e */
    card_t1_ctx->timeout = (uint16_t)(card_t1_ctx->bwt + 1);  /* ctx+0x30 := (ctx+0x21)+1 */
    card_t1_ctx->mode = 0;                            /* ctx+0x2f */
    card_t1_ctx->done = (card_state_fn)card_t1_rx_prologue_byte;  /* ctx+0x18 := 0x5e5d */
}

void card_t1_rx_done_callback(uint8_t b)
{
    ((void (*)(unsigned char))card_t1_ctx->done)(b);
    card_t1_ctx->timeout = (uint16_t)(*(uint16_t *)(void *)(card_t1_ctx->cfg + 5) + 1);
    card_t1_ctx->mode = 2;
    if (card_t1_ctx->done == 0) { card_asci0_rx_stop_far(); card_t1_rx_finish(); }
}

void card_t1_set_rx_len_from_cmd(struct card_ctx *c)
{
    card_t1_ctx->timeout = (uint16_t)(*(uint16_t *)(void *)(card_t1_ctx->cfg + 0xc) + 1);
    card_t1_ctx->mode = 1;
}

void card_t1_wait_count_next_state(struct card_ctx *c)
{
    if (--card_t1_ctx->wait == 0) {
        card_t1_next_rx_len();
        card_t1_ctx->rx_state = (card_state_fn)card_t1_rx_done_callback;
    }
}

void card_t1_timer_expiry_by_mode(struct card_ctx *p)
{
    switch (p->mode) {
    case 0:
        card_t1_error_retry(2);
        break;
    case 1:
        *(uint16_t *)((uint16_t)card_t1_ctx + 0x14) = 0x6a4c;
        card_asci0_rx_start();
        card_asci0_tx_start_far();
        break;
    case 2:
        card_t1_error_retry(2);
        break;
    }
}

void card_t1_start_exchange(struct card_ctx *c)
{
    card_t1_ctx = c;                                               /* ld (cbca),hl */
    card_t1_exchange_ctx_init();                                   /* call 68a4 (0-arg) */
    *(uint16_t *)(void *)(card_t1_ctx->resp + 2) = 0;              /* resp[2]=resp[3]=0 */
    memset_alt(card_t1_ctx->resp + 4, 0, 0x100);                     /* call 1239 */
    if ((card_t1_ctx->cfg[7] & 4) != 0)                           /* inverted: send_s_block is fall-through, send_first is jump target */
        card_t1_send_s_block_with_inf(1, card_t1_ctx->cfg + 9);   /* S_IFS=1; call 61ba */
    else
        card_t1_send_first_i_block();                             /* call 62f2 (0-arg) */
}

void card_t1_rx_byte_dispatch_direct(struct card_ctx *c, uint8_t b)
{ card_t1_ctx = c; ((void (*)())card_t1_ctx->rx_state)(b); }

void card_t1_rx_byte_dispatch_inv(struct card_ctx *c, uint8_t b)
{
    card_t1_ctx = c;
    ((void (*)(uint8_t))card_t1_ctx->rx_state)(card_inv_tab[b]);
}

void card_t1_tx_state_call(struct card_ctx *c)
{ card_t1_ctx = c; ((uint16_t (*)())card_t1_ctx->tx_state)(); }   /* ROM: reload ctx global, __callde on ctx+0x16 with no args, result discarded */

uint16_t card_t1_tx_state_call_inverse(struct card_ctx *c)
{
    card_t1_ctx = c;                                                     /* ld (cbca),hl */
    /* no stack local (inline-ix frame): call result stays in a reg, indexes the table */
    return (uint16_t)card_inv_tab[
               ((uint16_t (*)(void))(uintptr_t)card_t1_ctx->tx_state)()]; /* ld de,(ctx+0x16); call 12bd; 5caa[hl] */
}

uint16_t card_t1_tx_done(struct card_ctx *c)
{ card_t1_ctx = c; card_t1_ctx->flags |= 8; ((void (*)())card_t1_ctx->rx_state)(0); }  /* pcall result discarded (ROM pop hl, not pop de) */
