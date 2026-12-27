/* RAMBLKS.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef RAMBLKS_H
#define RAMBLKS_H

#include "TYPES.H"
#include "BUFPOOL.H"

/* one 32-bit buffer handle slot read as bufh_t (pass by value), uint32_t or int32_t (distinct tag) */
union bufh_view { bufh_t h; uint32_t l; int32_t sl; };
struct b3 { uint8_t b[3]; };            /* n0_c205 / n0_c208 (bank_00) */
struct t3_b42 { uint8_t b[3]; };         /* g_b66a / g_b66d (bank_42) */
struct rec9 { uint8_t b[9]; };            /* tariff_rec_cur / tariff_rec_read (bank_1b) */
typedef struct m54_s8_s { uint8_t b[8]; } m54_s8;   /* rate_tbl_ad8b row (bank_54) */
struct tar_ctx {             /* tariff_ctx (12 bytes, bank_1b) */
    uint8_t  k;       /* +0 */
    int16_t  a;       /* +1 */
    int16_t  b;       /* +3 */
    int16_t  c;       /* +5 */
    uint8_t  d;       /* +7 */
    int16_t  e;       /* +8 */
    uint8_t *ptr;     /* +a */
};
/* current rate element (9 B, 97d9) */
typedef struct rate_elt_u {
    uint8_t rsv_0; /* +0 */
    uint16_t rate_init_period; /* +1  seeds tariff entry 0 word a (seconds, see tariff_table_normalize) */
    uint16_t rate_init_charge; /* +3 */
    uint16_t rate_addl_period; /* +5  seeds tariff entry 2 word a */
    uint16_t rate_addl_charge; /* +7 */
} rate_elt_t;
/* tariff block 1 (19 B, 97a9): byte 0 = mode, +1.. = three struct tar_ent (a,b,c) words */
typedef struct r53_buf_u {
    uint8_t mode;  /* +0 */
    uint16_t tariff_entries; /* +1 */
    uint16_t rate_adjust_word_a; /* +3 */
    uint16_t tariff_entry0_c; /* +5 */
    uint8_t tariff_table_entry_head[2]; /* +7 */
    uint16_t rate_adjust_word_b; /* +9 */
    uint16_t tariff_entry1_c; /* +11 */
    uint8_t tariff_table_entry_end[2]; /* +13 */
    uint16_t rate_adjust_word_c; /* +15 */
    uint16_t tariff_sentinel_word; /* +17 */
} r53_buf_t;
typedef struct a_rx_stash { uint8_t buf[0x15]; uint8_t count; uint8_t can_run; } a_rx_stash_t;   /* a_rxbuf @cb0e (0x17 bytes) */
/* pchan A session block (34 B, shared with bank_48): members at the old stand-alone cells (cb3b..cb5c) */
typedef struct a_sess_blk {
    uint16_t stream_window_max; /* +0 */
    uint16_t stream_window_size; /* +2 */
    uint16_t stream_window_count; /* +4 */
    uint8_t opt_flag_bit0; /* +6 */
    uint8_t opt_flag_bit1; /* +7 */
    uint8_t escape_ctl; /* +8 */
    uint8_t hdr_pending_flag; /* +9 */
    uint8_t send_started_flag; /* +10 */
    uint8_t stream_hold_flag; /* +11 */
    union bufh_view h47; /* +12 */
    union bufh_view h4b; /* +16 */
    union bufh_view h4f; /* +20 */
    uint32_t tx_stream_pos; /* +24 */
    uint32_t hdr_saved_pos; /* +28 */
    uint16_t win_sent; /* +32 */
} a_sess_blk_t;
/* pchan B receive hold block (10 B, cb84) */
typedef struct b4e_hold_u {
    uint8_t hold_flag; /* +0 */
    uint16_t rx_low_threshold; /* +1 */
    uint8_t rx_pending_flag; /* +3 */
    uint8_t rx_flow_off_flag; /* +4 */
    uint8_t rx_ack_flag; /* +5 */
    union bufh_view h8a; /* +6 */
} b4e_hold_t;
/* pchan B tx-pending block (10 B, cb8e) */
typedef struct b4e_txp_u {
    uint8_t pending_flag; /* +0 */
    uint8_t tx_hold_flag; /* +1 */
    union bufh_view h90; /* +2 */
    union bufh_view h94; /* +6 */
} b4e_txp_t;
typedef union evgrp0_u {         /* event_grp0 @c00b: task event group of the current task */
    uint16_t w;
    volatile uint16_t vw;
    struct { uint8_t ctl_events, line_call_status_flags; } b;
    struct { volatile uint8_t ctl_events, line_call_status_flags; } v;
} evgrp0_t;
typedef union evgrp23_u {        /* event_grp23 @c00d: queue/aux event bits */
    uint16_t w;
    volatile uint16_t vw;
    struct { uint8_t queue_events, menu_event_flags; } b;
} evgrp23_t;
struct p24_b { uint8_t b; };               /* ui_slot_ctl_state_a / slot_b_p24_b (bank_24) */
/* ---- module-private view types of RAM cells (views_apply4): arms of the cell unions in globals_ram.h ---- */
struct tar_blk { uint8_t mode; uint8_t rest[18]; };   /* 19-byte block at 97a9 / 97c5 */
struct tar9_wtail { uint8_t b[9]; };
struct tar_rec { uint8_t type, p1, p2; uint16_t val; };
struct tar6 { int16_t a; uint16_t b; int16_t c; };
struct x54_t9 { uint8_t b[9]; };
typedef struct m54_s9_s { uint8_t b[9]; } m54_s9;
typedef struct m54_s19_s { uint8_t b[19]; } m54_s19;
struct lrec_aafd { uint8_t pad; uint8_t phase; uint8_t rest[0x37]; };
struct aafd_ent { uint8_t b[0x39]; };
typedef struct line_rec_s { uint8_t flags; /* +0 bit6 tested */ uint8_t unk_01[0x37]; uint8_t unk_38; /* +0x38 bit0 tested */ } line_rec_t;   /* 0x39 B */
struct rec39 { uint8_t pad[0x33]; struct { uint8_t pad[4]; uint8_t f; } sub; uint8_t pad2[0x39 - 0x33 - 5]; };
struct lrec_a0d8 { uint8_t pad[0x1b]; uint8_t flags; uint8_t rest[5]; };
typedef struct q12_coin_ent_s { uint8_t unk_00[0x1b]; uint8_t flags; /* +0x1b */ uint8_t unk_1c[5]; } q12_coin_ent_t;   /* 0x21 B */
struct ae1f_ent { uint8_t b[0x24]; };
struct card_pr {
    uint8_t a;
    uint8_t b;
};
struct card36 {
    uint8_t r0[3];
    uint8_t r1[3];
    uint8_t t6;
    uint8_t f;
    uint8_t b8;
    uint8_t b9;
    uint8_t b10;
    struct card_pr ent[8];
    uint8_t pad3[4];
    uint8_t b1f;
    uint8_t b20;
    uint8_t b21;
    uint8_t tail[2];
};
struct card_sub { uint8_t pad[0x0e]; uint8_t t[5]; };
struct card_rec { uint8_t pad0[7]; uint8_t flags7; uint8_t pad8[3]; struct card_sub sub; uint8_t pad_end[0x24 - 0x0b - 0x13]; };
struct cr_sub { uint8_t a[6]; uint8_t b[8]; uint8_t c[5]; };
struct cr_rec { uint8_t lo[3]; uint8_t hi[3]; uint8_t pad6[5]; struct cr_sub sub; uint8_t pad_end[0x24 - 0x0b - 0x13]; };
struct m54_inner { uint8_t p[10]; uint8_t a[8]; uint8_t f; uint8_t g; uint8_t q[0x24 - 0xb - 0x14]; };
struct m54_rec { uint8_t pad[0xb]; struct m54_inner in; };
struct m54_rec2 { uint8_t p[0x23]; uint8_t f23[1]; };
typedef struct q12_card_ent_s { uint8_t unk_00[0x21]; uint8_t flags; /* +0x21 */ uint8_t unk_22[2]; } q12_card_ent_t;   /* 0x24 B */
struct rec36 { uint8_t pad[0x21]; uint8_t f; uint8_t pad2[2]; };
struct svc6_entry { uint8_t owner, tag, head, tail; };   /* 4 bytes, 6 entries @ c8f4 [from -0x370c] */
struct svc5_entry { uint8_t owner, tag; };               /* 2 bytes, 5 entries @ c944 [from -0x36bc] */
struct b42_sess_t { uint8_t b[7]; };
typedef struct b48_hdr6_s { uint8_t b[6]; } b48_hdr6_t;   /* 6-byte copy of pchan_a / the event header (bank_48) */
typedef struct b_blk10_s { uint8_t b[10]; } b_blk10_t;
typedef struct b4e_b6_s { uint8_t b[6]; } b4e_b6_t;   /* 6-byte copy of pchan_b (bank_4e) */
#pragma pack(push, 1)
struct card_slot_reg {
    uint8_t  flags;      /* +0  bit7 = registered; bit1/bit2/bit4 are arbiter bits (see card_slot_acquire) */
    uint16_t start_cb;   /* +1  callback run when the slot is granted the card (called via call-DE) */
    uint16_t end_cb;     /* +3  callback run when the slot is pre-empted */
};
#pragma pack(pop)
typedef struct route_ent_s { uint8_t prev, next, flags, type, param, len, data[1]; } route_ent_t;   /* dial-plan route entry (line_rec_cur_ptr.route_ent) */
struct tar6_blk { uint8_t mode; struct tar6 tbl[3]; };   /* tariff_blk1 viewed from +0: the mode byte then three tar6 entries (bank_1b) */
/* dl status block (0x1b B, 8005): the record dl_block_fill_status assembles from the config / line cells (bank_24) */
struct dl_status_block_s {
    uint8_t task_evt_flags_1;        /* +00  low byte of cfg_task_evt_flags_1 */
    uint8_t step_retry_limit;        /* +01  line_call_step_retry_limit */
    uint8_t call_retry_limit;        /* +02  cfg_call_retry_limit */
    uint16_t line_dial_evt_flags_a;  /* +03  cfg_line_dial_evt_flags_a */
    uint16_t line_dial_evt_flags_c;  /* +05  cfg_line_dial_evt_flags_c */
    uint8_t line_dial_evt_flags_b;   /* +07  low byte of cfg_line_dial_evt_flags_b */
    uint8_t task_evt_flags_2;        /* +08  low byte of cfg_task_evt_flags_2 */
    uint8_t ledger_lo;               /* +09  ledger_aaca low byte */
    uint8_t ledger_hi;               /* +0a  ledger_aaca high byte */
    uint8_t call_status_flags_2;     /* +0b  line_call_status_flags_2 */
    uint8_t slot_cfg[0x0f];          /* +0c  copy of slot_cfg_b9b1 (15 B) */
};
/* dl_settings_block (b54c): the 100-byte download-settings record image (provisioning record type 0x5e, length 0x64 in
 * the record descriptor table). Offsets from the 2.11 accesses (06 hook_count_*; 21 ncc_table5e_code_download,
 * dl_schedule_timer_arm; 24 dl_block_fill_settings / dl_block_fill_misc; boot startup_poll_service); one layout shared
 * with the FW 2.12 scaffold (where the record sits at b4bc). */
struct dl_settings_blk {
    uint8_t rec_type;          /* +00  record type */
    uint8_t sched_flags;       /* +01  bit0 = arm the download schedule timer when the settings are applied */
    uint8_t sched_base_time[6];/* +02  date/time the schedule counts from (struct dt6) */
    uint8_t misc_fields[10];   /* +08  head of the 15-byte NV misc block */
    uint8_t misc_last_byte;    /* +12  byte 14 of the NV misc block */
    uint8_t fw_load_id[7];     /* +13  firmware load id text (7 chars) */
    uint8_t fw_version[4];     /* +1a  firmware version text (4 chars) */
    uint8_t rearm_delay[2];    /* +1e  {minutes, seconds}: with a hook count, the schedule timer runs to now + this */
    uint8_t hook_count_limit;  /* +20  hook-count target (0 = none) compared with config_hook_count */
    uint8_t misc_pair[2];      /* +21  bytes 10-11 of the NV misc block */
    uint8_t misc_word_lo;      /* +23  zero-extended into the word at bytes 12-13 of the NV misc block */
    uint8_t settings_ext[0x20];/* +24  bytes 32-63 of the 64-byte NV settings image */
    uint8_t tail_fields[0x20]; /* +44  the first 6 bytes form the NV settings tail image */
};

#endif
