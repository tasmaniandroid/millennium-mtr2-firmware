/* CDRRECT.H -- types only; kept small for SC180's per-TU symbol budget */
#ifndef CDRRECT_H
#define CDRRECT_H

#include "TYPES.H"

struct call_stats_record_buf_s {            /* 0x52 bytes */
    uint8_t raw_0[42];  /* +00 */
    uint8_t sched_snapshot_record_buf[0x28];  /* +2a */
};
union call_stats_record_buf_u { struct call_stats_record_buf_s f; uint8_t raw[0x52]; };   /* .f = typed members, .raw = byte view of the same cell */
struct cdr_open_record_buf_s {            /* 0x3b bytes */
    uint8_t raw_0[1];  /* +00 */
    uint8_t cdr_open_rec_type_byte;  /* +01 */
    uint8_t cdr_open_rec_flags;  /* +02 */
    uint8_t cdr_open_dial_digits[8];  /* +03 */
    uint8_t cdr_open_route_code[2];  /* +0b */
    uint8_t cdr_open_mode_sel;  /* +0d */
    uint8_t cdr_open_card_digits[0xa];  /* +0e */
    uint32_t cdr_open_charge_acc_a;  /* +18 */
    uint32_t cdr_open_charge_acc_b;  /* +1c */
    uint16_t cdr_open_charge_seq;  /* +20  call_charge_seq_counter at open */
    uint8_t cdr_open_date_time[6];  /* +22  rtc_date_time_bytes at open */
    uint8_t cdr_open_duration3[3];  /* +28 */
    uint8_t cdr_open_call_type;  /* +2b */
    uint8_t cdr_open_auth_stage[8];  /* +2c */
    uint8_t cdr_open_msg_flags;  /* +34 */
    uint8_t cdr_open_status_flags;  /* +35 */
    uint8_t cdr_open_v_copy;  /* +36 */
    uint8_t raw_37[4];  /* +37 */
};
struct cdr_call_record_buf_s {            /* 0x3b bytes */
    uint8_t raw_0[1];  /* +00 */
    uint8_t cdr_record_header_byte[1];  /* +01 */
    uint8_t cdr_record_flags_b3ce;  /* +02 */
    uint8_t cdr_record_type_nibble_field[8];  /* +03 */
    uint8_t cdr_record_2byte_field[2];  /* +0b */
    uint8_t cdr_record_byte_b3d9;  /* +0d */
    uint8_t cdr_call_card_digits[0xa];  /* +0e */
    int32_t cdr_close_charge_acc_a;  /* +18 */
    int32_t cdr_close_charge_acc_b;  /* +1c */
    uint16_t cdr_call_charge_word;  /* +20 */
    uint8_t cdr_call_date_time6[6];  /* +22 */
    uint8_t cdr_record_buf_b3f4[3];  /* +28 */
    uint8_t cdr_call_type;  /* +2b */
    uint8_t cdr_call_auth_stage[8];  /* +2c */
    uint8_t cdr_flags_b400;  /* +34 */
    uint8_t cdr_flags_b401;  /* +35 */
    uint8_t cdr_call_v_copy;  /* +36 */
    uint32_t cardslot_timestamp_seconds;  /* +37 */
};
union cdr_call_record_buf_u { struct cdr_call_record_buf_s f; uint8_t raw[0x3b]; };   /* .f = typed members, .raw = byte view of the same cell */
struct call_rec_dial_digits_s {            /* 0x2 bytes */
    uint8_t raw_0[1];  /* +00 */
    uint8_t tariff_load_byte;  /* +01 */
};
union call_rec_dial_digits_u { struct call_rec_dial_digits_s f; uint8_t raw[0x2]; };   /* .f = typed members, .raw = byte view of the same cell */
struct dial_digits_s {            /* 0xa bytes */
    uint8_t raw_0[1];  /* +00 */
    uint8_t dial_buf_digit_nibbles;  /* +01 */
    uint8_t raw_2[1];  /* +02 */
    uint8_t cdr_call_digits_bcd[7];  /* +03 */
};
union dial_digits_u { struct dial_digits_s f; uint8_t raw[0xa]; };   /* .f = typed members, .raw = byte view of the same cell */
struct cdr_card_bin_rec_s {            /* 0x4 bytes */
    uint8_t raw_0[1];  /* +00 */
    uint8_t cdr_card_bin_lo;  /* +01 */
    uint8_t cdr_swipe_byte_rec[1];  /* +02 */
    uint8_t cdr_swipe_x958e_lo;  /* +03 */
};
union cdr_card_bin_rec_u { struct cdr_card_bin_rec_s f; uint8_t raw[0x4]; };   /* .f = typed members, .raw = byte view of the same cell */
struct cdr_card_digits2_rec_s {            /* 0x2 bytes */
    uint8_t raw_0[1];  /* +00 */
    uint8_t cdr_swipe_flag_empty;  /* +01 */
};
union cdr_card_digits2_rec_u { struct cdr_card_digits2_rec_s f; uint8_t raw[0x2]; };   /* .f = typed members, .raw = byte view of the same cell */
struct cdr_pin_digits_rec_s {            /* 0x2 bytes */
    uint8_t raw_0[1];  /* +00 */
    uint8_t cdr_swipe_flag2_empty;  /* +01 */
};
union cdr_pin_digits_rec_u { struct cdr_pin_digits_rec_s f; uint8_t raw[0x2]; };   /* .f = typed members, .raw = byte view of the same cell */

#endif
