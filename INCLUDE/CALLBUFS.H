/* CALLBUFS.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef CALLBUFS_H
#define CALLBUFS_H

#include "TYPES.H"

/* 2.12 layout (92a9): the display state byte leads the buffer and the message text follows it; 2.11 kept the state
 * in a separate cell just below the buffer, the text at +00 and call_hook_return_flag at +19 (no 2.12 access). */
struct call_msg_digit_buf_s {            /* 0x34 bytes */
    uint8_t call_msg_display_state;  /* +00  display state machine 0..5 */
    uint8_t digits[25];  /* +01  message text: collected digit string, NUL-terminated (at most 0x18 digits) */
    uint8_t call_display_msg_4b_shown_flag;  /* +1a */
    uint8_t rate_msg_mode_state;  /* +1b */
    uint16_t call_route_step_idx;  /* +1c */
    uint8_t cdr_rec_valid_flag;  /* +1e */
    uint32_t call_tick_snapshot_u32;  /* +1f */
    uint8_t line_flags_93cc;  /* +23 */
    uint8_t dial_digit_count[0x10];  /* +24 */
};
struct call_route_hdr_s {            /* 0x8 bytes */
    uint8_t raw_0[1];  /* +00 */
    uint8_t dial_byte_9444;  /* +01  (allsyms name; the byte tested is 9444 bit1) */
    uint8_t call_state_9445;  /* +02 */
    uint8_t raw_3[3];  /* +03 */
    uint8_t dial_state_clear_flag;  /* +06 */
    uint8_t raw_7[1];  /* +07 */
};
struct route_scratch_a_s {            /* 0x34 bytes */
    uint8_t raw_0[3];  /* +00 */
    uint8_t call_record_digits_buf[0x31];  /* +03 */
};
union route_scratch_a_u { struct route_scratch_a_s f; uint8_t raw[0x34]; };   /* .f = typed members, .raw = byte view of the same cell */
struct tariff_step_work_blk_s {            /* 0xe bytes */
    uint8_t raw_0[1];  /* +00 */
    union tcur_97f8_u { int16_t sw; uint8_t raw[6]; struct { uint8_t raw_0[2]; uint16_t tariff_rate_amount; int16_t tariff_window_interval; } m; } tcur_97f8;  /* +01 */
    uint8_t tariff_time_block_index;  /* +07 */
    uint16_t tariff_time_block_offset;  /* +08 */
    uint16_t tariff_record_ptr;  /* +0a */
    uint16_t tariff_record_advance_count;  /* +0c */
};
struct craft_status_bytes_s {            /* 0x8 bytes */
    uint8_t raw_0[2];  /* +00 */
    uint8_t craft_status_flags_9843;  /* +02 */
    uint8_t raw_3[1];  /* +03 */
    uint8_t craft_status_flags_9845;  /* +04  maintenance/status latch (bit4 set), cf. config_env.h */
    uint8_t raw_5[3];  /* +05 */
};
union craft_status_bytes_u { struct craft_status_bytes_s f; uint8_t raw[0x8]; };   /* .f = typed members, .raw = byte view of the same cell */
struct rate_triple_0_s {            /* 0x3 bytes */
    uint8_t raw_0[2];  /* +00 */
    uint8_t cdr_accum_byte_cfg;  /* +02 */
};
union rate_triple_0_u { struct rate_triple_0_s f; uint8_t raw[0x3]; };   /* .f = typed members, .raw = byte view of the same cell */
struct route_entry_pool_s {            /* 0x2ac bytes */
    uint8_t raw_0[326];  /* +00 */
    uint16_t call_tone_timeout;  /* +146  timer value (ticks) */
    uint16_t call_tone_timeout_b;  /* +148 */
    uint8_t raw_14a[272];  /* +14a */
    uint8_t a80d_deadline[4];  /* +25a  32-bit deadline (u32 little-endian) */
    uint8_t raw_25e[2];  /* +25e */
    int16_t timer_expire_delta;  /* +260 */
    uint32_t nvram_time_window_a815;  /* +262 */
    uint8_t raw_266[6];  /* +266 */
    uint8_t call_stats_refresh_state;  /* +26c */
    uint8_t raw_26d[9];  /* +26d */
    uint8_t ring_flags_a829;  /* +276 */
    uint8_t raw_277[1];  /* +277 */
    uint8_t call_stats_sched_time_a[2];  /* +278 */
    uint8_t call_stats_sched_time_b[2];  /* +27a */
    uint32_t provision_cleared_a82f;  /* +27c */
    uint8_t raw_280[4];  /* +280 */
    uint16_t line_stats_threshold_tbl_a[2];  /* +284 */
    uint16_t line_stats_threshold_tbl_b[4];  /* +288 */
    uint16_t line_stats_threshold_tbl_c[2];  /* +290 */
    uint16_t line_stats_threshold_tbl_d[3];  /* +294 */
    uint8_t raw_29a[1];  /* +29a */
    uint8_t config_blk_stale_flag;  /* +29b */
    uint8_t raw_29c[8];  /* +29c */
    uint32_t provision_cleared_a857;  /* +2a4 */
    uint8_t raw_2a8[4];  /* +2a8 */
};
union route_entry_pool_u { struct route_entry_pool_s f; uint8_t raw[0x2ac]; };   /* .f = typed members, .raw = byte view of the same cell */
struct rtc_date_time_bytes_s {            /* 0x6 bytes */
    uint8_t raw_0[1];  /* +00 */
    uint8_t rtc_month;  /* +01  bffb/bffc current date (yy, mm) from the RTC */
    uint8_t rtc_day;  /* +02 */
    uint8_t raw_3[3];  /* +03 */
};
union rtc_date_time_bytes_u { struct rtc_date_time_bytes_s f; uint8_t raw[0x6]; };   /* .f = typed members, .raw = byte view of the same cell */
/* View macros (the exception: leaf names used across several modules; the container is named on each line). */
#define ring_flags_a829              (route_entry_pool.f.ring_flags_a829)   /* view macro: route_entry_pool */
#define craft_status_flags_9845      (craft_status_bytes.f.craft_status_flags_9845)   /* view macro: craft_status_bytes */

#endif
