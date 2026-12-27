/* CARD.H -- smartcard: ISO7816 T=0/T=1, ATR, SLE4406, magstripe, card slots */
#ifndef CARD_H
#define CARD_H

#include "TYPES.H"
#include "CARDSLOT.H"
#include "CONST_TA.H"

/* constants moved from bank_5a.c for the allocator extractor */
#define SLOT_STRIDE 5
#define SLOT_NONE   0x0b

typedef void (*card_handler_fn)(void);

/* ---- ROM tables in bank_5a (CONST; extracted values noted) ---- */
extern const uint16_t card_pow2_tab[16];   /* 605f: 1,2,4,...,32768 (2^n) */
extern const uint16_t card_dx64_tab_617f[16];   /* 617f: D*64 by DI: 0,64,128,256,512,1024,0,0,0,0,32,16,8,4,2,1 */
extern const uint16_t card_fbaud_tab[16];  /* 619f: 9600*372/F by FI: 9600,9600,6400,4800,3200,2400,1920,0,0,6975,4650,3487,2325,1743,0,0 */
extern const uint8_t  card_inv_tab_607f[256];   /* 607f: ~bitreverse(b) (verified against the ROM: all 256 entries) */

/* ---- RAM ---- */

/* ---- cross-bank / resident callees ---- */

/* ---- defined in bank_5a.c ---- */

/* ---- names as the C modules call them ---- */
#ifdef BANK5A_SRC_ALIASES
/* iso7816_env.h declares card_calc_rate(uint8_t fidi) with ONE argument.  The real routine takes
 * (FI, DI) = (TA1 >> 4, TA1 & 0xf); the SC180 shift is rendered by helper 0f55, which a plain call listing shows as spin_delay(4, x). */
#define card_calc_rate(ta1) card_calc_rate_fi_di((uint8_t)((ta1) >> 4), (uint8_t)((ta1) & 0xf))
/* card_calc_gt(tb): the real routine takes the high nibble of TBi (BWI is the low nibble, see card_calc_bwt). */
#define card_calc_gt(tb) card_calc_gt_hi((uint8_t)((tb) >> 4))
#define card_ctx_event(c, ev)        card_task_event_dispatch((c), (ev))
#define card_apdu_start(s, a, b, l, d) card_slot_request_build((s), (a), (b), (l), (d))
/* src: card_ctx_init_engine(ctx, u8, a, rx, to, err, u8) -- 7 args; the real routine is 6 args (slot, h0..h4).
 * The src call passes (0, 0, slot, rx, to, err, 0) = (junk, h0, slot, rx, to, err, h4) shifted by one, so
 * this shim re-orders:  slot = 3rd, h0 = 2nd, h1..h3 = 4th..6th, h4 = 7th. */
#define card_ctx_init_engine(unused, h0, slot, rx, to, err, h4) card_set_handler_table((struct card_slot *)(slot), (card_handler_fn)(uintptr_t)(h0), (card_handler_fn)(uintptr_t)(rx), (card_handler_fn)(uintptr_t)(to), (card_handler_fn)(uintptr_t)(err), (card_handler_fn)(uintptr_t)(h4))
#endif
/* real ISO-7816 status words that appear on the wire / in records */
#define SW_OK           0x9000u

#define P40_BIT4 0x10               /* port 0x40 bit4 = tone-path / line relay bit (tentative)        */

/* ---- swipe (Track 2) receiver state ------------------------------------------------------------ */
#define SAMPLE_BUF_LEN   0xFF       /* 255 raw bit-cell samples captured by DMA from port 0x40        */
#define CHAR_BUF_LEN     0x28       /* 40 decoded 5-bit characters                                    */

/* ---- card-type (issuer) table @ ram:ae1f, 0x24-byte entries, indexed 0..0x1f ------------------- */
#define CARD_TBL_ENTRIES 0x20
#define CARD_TBL_STRIDE  0x24

/* ---- ISO7816 constants (shared by iso7816.c and the bank modules; Z180 STAT_ and CNTLA_ bits come from
 * z180.h above) ---- */
#define STAT_ERR  0x70            /* OVRN | PE | FE (not a z180.h bit) */
#define SW_NOT_READY      0x9532u /* slot not ready / not owned */
#define SW_NOT_PRESENT    0x9700u
#define SW_PENDING        0xFF06u /* async: completes later via card_op_pending */
#define SW_WRONG_LEN      0x6700u
#define SW_WRONG_P1P2     0x6B00u
#define SW_SEND_FAIL      0x6F00u
#define SW_REPLY_BUSY     0xFFF0u
#define EV_ATR_OK  1
#define EV_ERROR   2
#define EV_TS_SEEN 3
#define EV_BYTE    5
#define EV_BAD_CKSUM 6
#define EV_SBLOCK  7              /* posted after an IFS answer (see card_t1_rx_s_block_handler) */
#define TS_DIRECT  0x3b           /* ';' */
#define TS_INVERSE 0x3f           /* '?' */
#define PCB_S      0xC0
#define PCB_R      0x80
#define PCB_I_NS   0x40
#define PCB_I_MORE 0x20
#define S_RESYNC   0x00           /* S(request) types: resync 0, IFS 1, abort 2, WTX 3 */
#define S_IFS      0x01
#define S_ABORT    0x02
#define S_WTX      0x03
#define S_RESP     0x20           /* response bit in the S-block PCB */
/* cfg helpers: cfg == &slot->protocol, so cfg[7] is slot flags, cfg[8] IFSC */
#define CFG_FLAGS(c)  ((c)->cfg[7])
#define CFG_IFSC(c)   ((c)->cfg[8])
#define CFG_NS(c)     ((c)->cfg[0xe])
#define CFG_NR(c)     ((c)->cfg[0xf])
#define CFG_FLAG_CRC  0x02
#define CFG_FLAG_IFS  0x04
extern const uint8_t      card_inv_tab[256];    /* 60:5ca7 const table: ~bitreverse8(b), the inverse-convention byte translate */
/* card_handler_table indices (2.12: the 2.11 entry 3 is gone, so 2.11 indices 4..6 are 3..5 here) */
#define CARD_HDL_IDX_CB_C      0   /* card_call_op_cb_27c_c */
#define CARD_HDL_IDX_CB_B      1   /* card_call_op_cb_27c_b (window-60 copy; index 2 = the window-6f copy) */
#define CARD_HDL_IDX_CB_A      3   /* card_call_op_cb_27c_a (2.11 index 4) */
#define CARD_HDL_IDX_A013_B    5   /* card_slot_activate_a0_13_b (2.11 index 5 was card_slot_activate_a0_13_a) */

/* ---- helpers in other banks (mid-function entry points have no firmware symbol) ---- */

/* call_fptr_de @ ram:0x12bd is `push de; ret` -- a register-ABI thunk: fn-ptr in DE, byte on the
 * stack, ctx read from the global (not pushed). Expressed as an _asm intrinsic (two _asm statements
 * because _HL and _DE can't share one _asm). The callback reads the just-set global ctx itself. */
#define CALL_FPTR_DE(fn, byte)  { _asm( _HL = (byte), "\tpush\thl" ); \
                                  _asm( _DE = (unsigned)(fn), "\tcall\t012bdh" ); \
                                  _asm("\tpop\thl"); }
#define EV_CTX_DONE   4            /* event posted when an exchange is complete (stub 358c / 5daa) */
#define SW_BAD_LEN      0x6700u
#define SW_BAD_P1P2     0x6B00u
#define SW_BAD_INS      0x6D00u
#define SW_BUSY         0x6F00u   /* an operation is already in flight (card_op_pending != 0) */
#define SW_BAD_CHECK    0x9304u
#define SW_NOT_OWNED    0xFFF3u   /* precheck failed: slot not owned / no card */
#define SW_NOT_OWNED_D3 0xFFF2u
/* request frame (iso7816.c): [0]=id [1]=class [2]=mode [3..4]=len LE [5]=CLA [6]=INS [7]=P1 [8]=P2
 * [9]=P3 [10..]=data. addr = (P1 << 8) | P2 (the firmware reads the u16 and byte-swaps it). */
#define REQ_LEN(r)   ((uint16_t)((r)[3] | ((r)[4] << 8)))
#define REQ_ADDR(r)  ((uint16_t)(((r)[7] << 8) | (r)[8]))

/* ---- helpers in other banks / resident region ---------------------------------------------------- */

/* ---- bank_6f / bank_5d card helpers used by dev1_card_cmd (not referenced from src/, so not in the
 *      assigned worklist; declared extern here) ------------------------------------------------------ */

/* card slot handler-set index for card_slot_set_handler (word table of slot handlers; FW 2.12 dropped the 2.11
 * entry 3, so the later entries moved down by one): 2 = card_call_op_cb_27c_b (this window), 3 = card_call_op_cb_27c_a */
#ifndef CARD_SLOT_HDL_CB_B
#define CARD_SLOT_HDL_CB_B  2
#define CARD_SLOT_HDL_CB_A  3
#endif
#define SW_BAD_PARAM   0x9304
#define SW_NO_LOCK_D3  0xfff2
#define SW_NO_LOCK     0xfff3

#define OP_RESET  0xd3
#define OP_READ   0xd4
#define OP_WRITE5 0xd5
#define OP_WRITE6 0xd6
#define OP_COUNT  0xd7

/* constants shared with sle4406.c */
#define CARD_DO_BIT  0x02        /* DO on 0xC0 bit1                                              */
#define CARD_SK_BIT  0x08        /* SK on 0xC1 bit3                                              */
#define SW_MISMATCH  0x9525      /* region did not verify after the retry budget                */

/* ---- types the modules of one bank shared (one definition each) ---- */
struct rr1 { uint8_t v; };
struct rrbuf { uint8_t b0, b1, b2; uint16_t len; };
struct rrmsg { uint8_t b0, b1; uint16_t len; };
struct z_msg { uint8_t b0, b1; uint8_t pad[7]; uint8_t b9; };
struct z_rep { uint8_t b0, b1, b2; uint8_t n[2]; };
struct z_rep2 { uint8_t pad[3]; uint16_t n; };

/* ---- data declared by more than one module (one declaration each) ---- */
extern const uint16_t des_pc1_tab[64];
extern const uint16_t des_pc2_tab[64];
extern const uint32_t des_sp1[64];
extern const uint32_t des_sp2[64];
extern const uint32_t des_sp3[64];
extern const uint32_t des_sp4[64];
extern const uint32_t des_sp5[64];
extern const uint32_t des_sp6[64];
extern const uint32_t des_sp7[64];
extern const uint32_t des_sp8[64];

#endif
