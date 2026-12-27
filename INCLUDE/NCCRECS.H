/* NCCRECS.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef NCCRECS_H
#define NCCRECS_H

#include "TYPES.H"

struct craft_tel_number_rec_s {            /* 0x5 bytes */
    uint8_t raw_0[1];  /* +00 */
    uint8_t dl_settings_byte_b2a4;  /* +01 */
    uint8_t raw_2[3];  /* +02 */
};
union craft_tel_number_rec_u { struct craft_tel_number_rec_s f; uint8_t raw[0x5]; };   /* .f = typed members, .raw = byte view of the same cell */
struct ncc_record_b40a_base_s {            /* 0x1c bytes */
    uint8_t raw_0[1];  /* +00 */
    uint8_t dl_settings_field_b40b[7];  /* +01 */
    uint8_t dl_settings_field_b412[0xf];  /* +08 */
    uint8_t ncc_record_end_marker[1];  /* +17 */
    uint8_t periph_frame_copy[4];  /* +18  copy of the 4-byte 0xff frame */
};
union ncc_record_b40a_base_u { struct ncc_record_b40a_base_s f; uint8_t raw[0x1c]; };   /* .f = typed members, .raw = byte view of the same cell */
struct ev_pend_c_s {            /* 0x5 bytes */
    uint8_t raw_0[4];  /* +00 */
    uint8_t ncc_call_status_flags_b4ba;  /* +04 */
};
struct boot_state_tab_copy_b_s {            /* 0xb bytes */
    uint8_t raw_0[6];  /* +00 */
    struct ev_pend_c_s ev_pend_c;  /* +06  [inferred] "cleared-while-not-reported" bits */
};
struct bitmap_b4c1_base_s {            /* 0x5 bytes */
    uint8_t raw_0[1];  /* +00 */
    uint8_t input_status_b4c2;  /* +01  ram:b4c1..b4c5 input/status bytes */
    uint8_t input_status_b4c3;  /* +02  ram:b4c1..b4c5 input/status bytes */
    uint8_t input_status_b4c4;  /* +03  ram:b4c1..b4c5 input/status bytes */
    uint8_t ncc_call_status_flags_b4c5;  /* +04  ram:b4c1..b4c5 input/status bytes */
};
struct ncc_input_status_rec_s {            /* 0xb bytes */
    uint8_t raw_0[1];  /* +00 */
    uint8_t ncc_record_field_1[5];  /* +01 */
    struct bitmap_b4c1_base_s bitmap_b4c1_base;  /* +06  bit per event code (code & 0x7f, max 0x26) */
};
union ncc_input_status_rec_u { struct ncc_input_status_rec_s f; uint8_t raw[0xb]; };   /* .f = typed members, .raw = byte view of the same cell */
struct ev_reported_s {            /* 0x5 bytes */
    uint8_t raw_0[3];  /* +00 */
    uint8_t ui_craft_answer_flag;  /* +03 */
    uint8_t raw_4[1];  /* +04 */
};
struct boot_state_tab_copy_c_s {            /* 0xb bytes */
    uint8_t raw_0[6];  /* +00 */
    struct ev_reported_s ev_reported;  /* +06  [inferred] reported/latched bits */
};
struct ev_latched_s {            /* 0x5 bytes */
    uint8_t raw_0[2];  /* +00 */
    uint8_t ncc_status_flags_b4d9;  /* +02 */
    uint8_t svc_ui_status_flags;  /* +03 */
    uint8_t ncc_call_status_flags_b4db;  /* +04 */
};
struct boot_state_tab_master_s {            /* 0xb bytes */
    uint8_t raw_0[6];  /* +00 */
    struct ev_latched_s ev_latched;  /* +06  [inferred] set-counted latch bits */
};
struct lrec_current_record_s {            /* 0x10 bytes */
    uint8_t raw_0[2];  /* +00  byte 0 nonzero = the record (copy) is valid */
    uint8_t number_field[10];  /* +02  number digits (75 lrec_current_equals_prev / lrec_number_differs_from_prev compare these 10 bytes) */
    uint32_t cardslot_time_ref_u32;  /* +0c */
};
union lrec_current_record_u { struct lrec_current_record_s f; uint8_t raw[0x10]; };   /* .f = typed members, .raw = byte view of the same cell */
/* View macros (the exception: leaf names used across several modules; the container is named on each line). */
#define input_status_b4c2            (ncc_input_status_rec.f.bitmap_b4c1_base.input_status_b4c2)   /* view macro: ncc_input_status_rec */
#define input_status_b4c3            (ncc_input_status_rec.f.bitmap_b4c1_base.input_status_b4c3)   /* view macro: ncc_input_status_rec */
#define input_status_b4c4            (ncc_input_status_rec.f.bitmap_b4c1_base.input_status_b4c4)   /* view macro: ncc_input_status_rec */
#define ncc_call_status_flags_b4c5   (ncc_input_status_rec.f.bitmap_b4c1_base.ncc_call_status_flags_b4c5)   /* view macro: ncc_input_status_rec */
#define ncc_status_flags_b4d9        (boot_state_tab_master.ev_latched.ncc_status_flags_b4d9)   /* view macro: boot_state_tab_master */

#endif
