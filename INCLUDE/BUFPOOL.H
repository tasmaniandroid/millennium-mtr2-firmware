/* BUFPOOL.H -- descriptor pool and buffer chains */
#ifndef BUFPOOL_H
#define BUFPOOL_H

#include "TYPES.H"
#include "DESCBLK.H"

typedef struct bufh { uint16_t lo, hi; } bufh_t;

#define BUF_CLASS      9      /* the class argument every bank_42 caller passes */
#define BLK_SIZE       100    /* bytes per chain data block */
#define BLK_NONE       0xfa   /* "no next block" / empty node ring sentinel (250 blocks) */
#define Q_NONE         100    /* "no id" sentinel of the descriptor-id queue rings */
#define SVC_FREE       0x10   /* svc table entry owner byte / session id meaning "free" (2.11: 0x0f) */
#define PCHAN_SW_OK        0x9000  /* status word: done */
#define PCHAN_SW_LINK_DOWN 0x970b  /* status word: link closed / session reset */

/* Chain descriptor = the 0x14-byte pool descriptor (periph/descpool_full_env.h struct desc), only the
 * fields bank_42 touches. */
#pragma pack(push, 1)
struct chain_desc {
    uint8_t  owner;        /* +0x00 */
    uint8_t  tag;          /* +0x01 */
    uint16_t gen;          /* +0x02 */
    uint32_t stamp;        /* +0x04 last-activity tick (entry 0998 stores it) */
    uint16_t capacity;     /* +0x08 bytes of blocks allocated (multiple of 100) */
    uint16_t length;       /* +0x0a bytes valid */
    uint16_t cursor;       /* +0x0c last access end (offset+n), used when c88e is set */
    uint8_t  paylen;       /* +0x0e */
    uint8_t  payload[2];   /* +0x0f */
    uint8_t  link;         /* +0x11 */
    uint8_t  head;         /* +0x12 first data block (node id), 0xfa = none */
    uint8_t  pending;      /* +0x13 queued flag (svc6 queues set it) */
};

/* Walk cursor produced by bufchain_seek_cursor (9 bytes, a stack local in every caller). */
struct chain_cur {
    uint8_t  node;         /* +0 current block id */
    uint16_t addr;         /* +1 logical RAM address of the byte at the cursor (0x87d0 + node*100 + in-block off) */
    uint16_t chunk;        /* +3 bytes to move in this block (min(remaining, bytes left in block)) */
    uint16_t left;         /* +5 bytes left in this block */
};
extern uint16_t phys_rom_split;      /* 01a3  near addresses below this use phys_ram_base */
extern uint32_t phys_base_ram;       /* 01c1  added to near RAM addrs */
/* ROM 69bf / 69ef: 2-entry A/B (chan A=0, chan B=1) dispatch pairs indexed by b42_sess[1]; entry 2 would read the NEXT fn's
 * `push ix` bytes (0xE5DD) -- guarded by sess[1]!=2. 69ef = {0x69c3,0x69d9} -> stubs 36ac far_b45_733b / 36a6 far_b4b_6741 =
 * "deliver rx data chain" (aka b42_chan_rx_chain_tab). Same tables are also typed as fn-ptr arrays pchan_op_flush_tbl / pchan_op_send3_tbl in bank_42.c (2.12: 69b5 / 69e5). */
extern const uint16_t b42_mode_tab_cb[2];   /* ROM 69bf per-mode state handlers */
extern const uint16_t b42_mode_tab_ef[2];   /* ROM 69ef per-mode data handlers */
extern const uint8_t  svc6_entry_template[4];/* ROM 64b1 template written by svc6_handle_reset */
extern const uint8_t  b42_sess_template[7];  /* ROM 68d2 template for the session block (pchan_mgr_sess_tmpl) */
#define BUF_CLASS_9 9

/* ---- the descriptor itself: 0x14 (20) bytes, template-reset from ROM bank_3f:5f6f -------------
 * Field meanings: +0/+1/+2..3 and +0x0e/+0x0f/+0x11/+0x13 are read directly by the checks;
 * +4 (u32 stamp), +0x0a (length) and +0x0c (cursor) are INFERRED from how the lookup, seek,
 * get/set payload and expire-sweep functions use them. Bytes +8..9 are never touched here. */
#pragma pack(push, 1)
struct desc {
    uint8_t  owner;        /* +0x00 owner class (0x0f = free/none in the sweep test)              */
    uint8_t  tag;          /* +0x01 allocation tag (from tag counter cb02)                        */
    uint16_t gen;          /* +0x02 generation = tick_get() at allocation                         */
    uint32_t stamp;        /* +0x04 u32 last-activity tick (stored by helper 0998)  (inferred)    */
    uint8_t  unk08[2];     /* +0x08 never referenced in bank_3f                                    */
    uint16_t length;       /* +0x0a stream length (get_0a returns it; seek's upper bound)         */
    uint16_t cursor;       /* +0x0c stream position (get_0c returns it; seek writes it)           */
    uint8_t  paylen;       /* +0x0e inline payload length (1 or 2)                                 */
    uint8_t  payload[2];   /* +0x0f inline payload bytes                                           */
    uint8_t  link;         /* +0x11 linked/parent descriptor id (0x14 = none)                      */
    uint8_t  chain;        /* +0x12 head of a node chain in the ca08 node pool (0xfa = none)       */
    uint8_t  pending;      /* +0x13 in-use/pending flag (validation flag 2 rejects when nonzero)   */
};

/* One RAM cache entry. The 100 real descriptors do not live in RAM; two of them are cached here,
 * stride 0x16, at c972 and c988. */
struct desc_cache_entry {
    uint8_t     pinned;    /* +0 nonzero = in use, may not be evicted (mark_used sets, table_clear clears) */
    uint8_t     id;        /* +1 descriptor id cached here; 100 = empty                                  */
    struct desc d;         /* +2 the 0x14-byte descriptor image                                          */
};

/* 4-byte caller-held handle (matches periph/descpool.c): id, tag, generation. */
struct desc_handle {
    uint8_t  id;
    uint8_t  tag;
    uint16_t gen;
};
#pragma pack(pop)

typedef char desc_size_check_a[(sizeof(struct desc) == 0x14) ? 1 : -1];
typedef char desc_size_check_b[(sizeof(struct desc_cache_entry) == 0x16) ? 1 : -1];
typedef char desc_size_check_c[(sizeof(struct desc_handle) == 4) ? 1 : -1];

#define DESC_POOL_SLOTS      100      /* ids 0..99                                       */
#define DESC_CACHE_ENTRIES   2        /* RAM cache entries (c972, c988)                  */
#define DESC_ID_NONE         100      /* "empty" id in a cache entry / list sentinel     */
#define DESC_LINK_NONE       0x14     /* +0x11 value meaning "no link"                   */
#define DESC_CHAIN_NONE      0xfa     /* +0x12 value meaning "no chain"; node pool = 250 */
#define DESC_CLASS_MAX       0x0f     /* pool_gate rejects class > 0xf (2.12; 2.11 0xe) */
#define DESC_OWNER_NONE      0x10     /* free/none owner class (2.12; 2.11 0x0f)         */
#define ROUTE_EP_NONE        0x10     /* route_cur / route_pair value "no endpoint" (2.12; 2.11 0x0f) */
#define ROUTE_EP_LAST        0x0f     /* last route_pair[] entry: 16 entries in 2.12 (2.11: 15, last 0x0e) */
#define DESC_BACKING_PHYS    0x8000UL /* 32-bit physical addr of the 100*0x14 backing store (inferred) */
#define TRACE_RING_PHYS      0x8c80UL /* 32-bit physical addr of record 0 of the trace ring (inferred) */
#define TRACE_RING_RECORDS   0x5dc    /* 1500 records of 16 bytes (index wraps after 0x5db) */

/* validation flag bits for desc_pool_lookup_validated */
#define DESC_CHK_OWNER       0x01     /* desc.owner must equal the caller's class            */
#define DESC_CHK_NOT_PENDING 0x02     /* desc.pending must be 0                              */
#define DESC_CHK_NO_LINK     0x04     /* desc.link must be DESC_LINK_NONE                    */
#define DESC_CHK_TOUCH       0x40     /* on success, refresh desc.stamp (helper 0998)        */

/* ---- pool RAM -------------------------------------------------------------------------------- */
#define DESC_CACHE ((struct desc_cache_entry *)desc_pool_table.desc_cache)  /* c972: struct member of desc_pool_table (+2) */
typedef uint8_t class_rec2_t[2];
typedef uint8_t class_rec4_t[4];

/* ---- task wake words (current event for the running task) ---------------------------------- */

/* ---- card route (15-endpoint pair table) ---------------------------------------------------- */
typedef uint8_t route_pair_t[2];
extern const uint8_t route_pair_template[2];       /* rom bank_3f:5058  {0xf,0xf}          */

/* ---- ROM templates in bank_3f ------------------------------------------------------------ */
/* desc_template (bank_3f:5f6f, 20-byte descriptor reset image) is declared in descpool_full.c */
extern const uint16_t desc_template_cursor; /* bank_3f:5f7b == desc_template + 0x0c       */
extern const uint8_t class_rec2_tmpl_raw[2]; /* bank_3f:5f83                              */
extern const uint8_t class_rec4_tmpl_raw[4]; /* bank_3f:5f85                              */

/* ---- types the modules of one bank shared (one definition each) ---- */
typedef uint8_t (*b42_fn2_t)(uint8_t, uint8_t);
typedef void (*blkq_push_fn)(uint8_t *, uint8_t *, uint8_t, uint8_t);
typedef uint8_t (*pchan_close_op_t)(uint16_t);
typedef uint8_t (*pchan_flush_op_t)(uint8_t);
typedef uint8_t (*pchan_params_op_t)(uint8_t, struct out3_b42 *);
typedef uint8_t (*pchan_send3_op_t)(uint32_t *);
typedef void (*pchan_send4_op_t)(uint32_t *);
struct b42_dqh { uint8_t id, tag; uint16_t gen; };
struct b42_rep { uint8_t a, b, c; uint16_t d; uint16_t e; };
struct blkq_ctl { uint8_t head, tail; };
struct chain_curp { uint8_t node; uint8_t *addr; uint16_t chunk; uint16_t left; };
struct o3f_b1 { uint8_t b; };
struct o3f_ce { uint8_t pinned; uint8_t id; uint8_t img[0x14]; };
struct o3f_desc { uint8_t owner; uint8_t pad[0x0b]; uint16_t cursor; };
struct o3f_desc2 { uint8_t pad[0x0a]; uint16_t len; uint16_t cursor; };
struct o3f_desc3 { uint8_t owner; uint8_t tag; uint16_t gen; uint8_t stamp[4]; uint8_t pad[9]; uint8_t link; uint8_t chain; uint8_t pending; };
struct o3f_pair { uint8_t a; uint8_t b; };
struct o3f_rrec { uint8_t b[16]; };
struct out3_b42 { uint8_t a; uint16_t w; };
struct z42_ce { uint8_t pinned; uint8_t rest[0x15]; };
struct z42_desc { uint8_t pad[0x0a]; uint16_t length; uint16_t cursor; };
union svc_h { uint16_t w; struct { uint8_t id, tag; } b; };

/* ---- data declared by more than one module (one declaration each) ---- */
extern const o3f_s2 class_rec2_tmpl;
extern const o3f_s4 class_rec4_tmpl;
extern const o3f_s20 desc_template;

#endif
