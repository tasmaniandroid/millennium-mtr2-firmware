/* CALL.H -- call state, routing, rating, dial plan, DTMF dialling */
#ifndef CALL_H
#define CALL_H

#include "TYPES.H"
#include "DIALTYPE.H"
#include "KERNEL.H"

/* ---- event ring + RTC image ---- */
extern uint32_t phys_ram_base;           /* ROM long at ram:01a9 (= 0x000b8000): logical RAM -> phys offset */

/* ---- route-entry pool and the dial-plan match state (shared with routing.c) ---------- */
#define ENTRY_POOL_BASE   RA_route_entry_pool
#define ENTRY_POOL_SIZE   0xB4u               /* index range 0..0xB3; > 0xB3 triggers error_report(0x853) */
/* Entry layout (routing.c, confirmed here by the matcher's accesses):
 *   +0 prev/parent link   +1 next link (0 = end)   +2 eflags   +3 type|sub   +4 param
 *   +5 n = number of class bytes   +6.. class bytes (low 5 bits = class, see CLASS_*)               */
#define ENT_PREV   0
#define ENT_NEXT   1
#define ENT_FLAGS  2
#define ENT_TYPE   3
#define ENT_PARAM  4
#define ENT_LEN    5
#define ENT_DATA   6
#define EF_OPTIONAL  0x01     /* entry may be skipped / loops (pushes a frame on the match stack)       */
#define EF_TERMINAL  0x02     /* matching this entry may end the string                                 */
#define EF_MARK4     0x04     /* "flagged" bit: causes status 4 on pop-complete                         */
#define EF_SKIPPABLE 0x08

/* digit-class codes found in the class bytes (low 5 bits).  Key values: 1..9 = digits, 10 = '0',
 * 11 = '*'(?) used as terminator, 12 = '#'(?)  [decoded from dialstr_pattern_tbl_scan / class_compatible] */
#define CLASS_0_OR_1   0x10   /* matches key 1 or key 10 ('0')            */
#define CLASS_ANY_DIG  0x11   /* matches 1..9 and 10 ('0')   = "X"        */
#define CLASS_2_TO_9   0x12   /* matches 2..9               = "N"        */
#define CLASS_2_9_OR_0 0x13   /* (only seen in class_compatible)           */
#define CLASS_ANY_KEY  0x14   /* matches 1..12 (digits, '*', '#') = ".."  */

/* ---- helpers --------------------------------------------------------------------------------- */

/* modem datapump mode setters (bank_03, drivers/modem.c) */

/* ---- prototypes of this module ---- */

/* 2.12: call_route_hdr (9343) doubles as the alternate dial-plan match record (decode pass) */
#define dial_alt_match (*(match_result_t *)&call_route_hdr)

extern const uint16_t crc16_ccitt_tbl_bank51[256];

/* ---- types the modules of one bank shared (one definition each) ---- */
typedef struct { uint8_t b[1]; } b00_dial_ctx_t;
typedef struct { uint8_t code; uint8_t kind; uint32_t h; } b4e_evt2_t;
typedef struct { uint8_t unk_00, cls_01, kind_02; uint16_t body_len; uint8_t unk_05[5]; uint16_t thr_0a; uint16_t lim_0c; uint8_t unk_0e; } b4e_hdr15_t;
typedef struct { uint8_t unk_00, cls_01, kind_02; uint16_t body_len; uint8_t unk_05[5]; uint32_t h; uint8_t unk_0e; } b4e_hdrh_t;
typedef struct { uint8_t unk_00, cls_01, kind_02; uint16_t body_len; uint8_t flag_05; uint16_t sw_06; } b4e_msgA_t;
typedef struct { uint8_t unk_00, cls_01, kind_02; uint16_t body_len; uint32_t rx_len_05; uint8_t flag_09; uint16_t sw_0a; } b4e_msgB_t;
typedef uint8_t (*b4e_sfn_t)(b4e_evt2_t *evt);
typedef struct { int32_t quot; int32_t rem; } ldiv_t2;
typedef struct mnode { uint8_t a, nxt, fl, x, tab[1]; } mnode_t;
struct blk7 { uint8_t f0, f1, f2, f3; uint8_t f4; uint8_t f5; uint8_t f6; };
struct ncc_qslot { uint8_t state; uint8_t h[2]; uint8_t d[0x30]; };
struct ncc_rd { uint8_t b; };
struct ncc_rec_dsc { uint8_t id; uint8_t cls; uint16_t len; uint8_t *src; };
struct ncc_rec_hdr { uint8_t id; uint8_t type; uint16_t pad; uint16_t len; };
struct r57_rec { uint8_t pad[7]; int32_t x; };
struct rec_desc_5000 { uint8_t pad[4]; uint8_t *p; };
struct sm_cfg { uint8_t unk_00[2]; uint16_t t_seize; uint16_t t_settle; uint16_t t_dial; uint16_t unk_08; uint8_t unk_0a[4]; uint16_t t_connect; uint8_t unk_10[0x22 - 0x10]; uint8_t flags_22; };
struct stats_sub { uint8_t pad0[7]; uint8_t flags; uint8_t pad1[4]; uint8_t pct; int32_t total; uint16_t arr[16]; uint8_t pad2[0x39 - 0x11 - 32]; };
struct t2_rec { uint8_t a; uint8_t b; uint8_t buf[40]; uint8_t c; };
struct wrap20_rec { uint8_t b0; uint8_t b1; uint8_t x2[2]; uint8_t x4[4]; };

/* ---- data declared by more than one module (one declaration each) ---- */
extern const uint8_t dl_settings_defaults[100];
extern const b4e_sfn_t pchan_b_state_tbl[4];
extern const uint8_t slot_bit_tbl[6];

#endif
