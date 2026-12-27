/* const_tables.h -- the FW 2.12 resident CONST pool (0x19E1-0x30F2): record types and declarations of every object defined in
 * const_tables.c, in address order. */
#ifndef CONST_TABLES_H
#define CONST_TABLES_H
#include "TYPES.H"

/* NCC record descriptor (10 B): ncc_rec_tab_a / ncc_rec_tab_b */
struct ncc_rec { uint8_t id; uint8_t type; uint16_t len; uint16_t ref; uint16_t w6; const uint8_t *dflt; };
/* task descriptor (8 B): the first 6 bytes seed the TCB, entry = the task handler */
struct task_desc { uint8_t flags; uint8_t period; uint16_t w2; uint16_t w4; void (*entry)(); };
/* craft operation sub-record (13 B) */
struct craft_sub_rec { uint8_t b[11]; void (*poll)(); };
/* craft menu record (11 B): node code, flag, message numbers, node handler, sub-record */
struct menu_rec { uint16_t node; uint8_t flag; uint16_t msg; uint16_t msg2; void (*handler)(); const struct craft_sub_rec *sub; };
typedef int (*menu_fn)();
typedef void (*far_fn)();   /* a far entry: 16-bit, the veneer address of the function */
/* craft menu group (15 B): group code, flags, timer cell, its records, gate / done / leave hooks */
struct menu_group { uint16_t code; uint8_t mode; uint8_t level; const uint16_t *tmo; const struct menu_rec *recs; uint8_t count;
                    menu_fn enter; menu_fn done; menu_fn leave; };
/* call-route step entry (4 B): step kind, step handler */
struct step_ent { uint16_t kind; uint8_t (*fn)(uint16_t flags, uint8_t *p); };

extern const uint8_t vfd_bringup_msg_a[7];                 /* 19e1 */
extern const uint8_t vfd_bringup_msg_b[7];                 /* 19e8 */
extern const uint16_t audit_ring_err_codes[6];             /* 19ef */
extern const uint8_t ncc_audit_default_rows[63];           /* 19fb */
extern const char fw_build_text[2];                        /* 1a3a */
extern const char fw_ident_mark[1];                        /* 1a3c */
extern const char fw_load_id_text[7];                      /* 1a3d */
extern const char fw_version_text[20];                     /* 1a44 */
extern const uint16_t pool_w_1a58;                         /* 1a58 */
extern const uint8_t pool_zero_1a5a[649];                  /* 1a5a */
extern const uint8_t pool_b_1ce3[1];                       /* 1ce3 */
extern const uint16_t opcode_86_default_len;               /* 1ce4 */
extern const uint8_t pool_dflt_1ce6[13];                   /* 1ce6 */
extern const uint8_t pool_zero_1cf3[4];                    /* 1cf3 */
extern const uint8_t name_rec_tab_1cf7[651];               /* 1cf7 */
extern const uint8_t pool_zero_1f82[441];                  /* 1f82 */
extern const uint8_t cfg_dflt_213b[12];                    /* 213b */
extern const uint8_t pool_zero_2147[13];                   /* 2147 */
extern const uint8_t cfg_dflt_2154[15];                    /* 2154 */
extern const uint8_t pool_zero_2163[10];                   /* 2163 */
extern const uint8_t cfg_dflt_216d[110];                   /* 216d */
extern const uint8_t pool_zero_21db[20];                   /* 21db */
extern const uint8_t cfg_dflt_21ef[115];                   /* 21ef */
extern const uint8_t pool_zero_2262[257];                  /* 2262 */
extern const uint8_t cfg_dflt_2363[35];                    /* 2363 */
extern const uint8_t pool_zero_2386[19];                   /* 2386 */
extern const uint8_t cfg_dflt_2399[93];                    /* 2399 */
extern const uint8_t pool_zero_23f6[87];                   /* 23f6 */
extern const uint8_t cfg_dflt_244d[73];                    /* 244d */
extern const uint8_t pool_zero_2496[91];                   /* 2496 */
extern const uint8_t pool_b_24f1[1];                       /* 24f1 */
extern const uint16_t opcode_1d_default_len;               /* 24f2 */
extern const uint8_t pool_dflt_24f4[2];                    /* 24f4 */
extern const uint8_t pool_zero_24f6[25];                   /* 24f6 */
extern const uint8_t install_mode_phase_map[4];            /* 250f */
extern const uint8_t pool_2513[4];                         /* 2513 */
extern const int32_t secs_per_day;                         /* 2517 */
extern const uint16_t mins_per_day;                        /* 251b */
extern const uint8_t rtc_month_len[24];                    /* 251d */
extern const uint8_t pool_2535[6];                         /* 2535 */
extern const uint16_t crc16_arc_res_tbl[256];              /* 253b */
extern const struct ncc_rec ncc_rec_tab_b[20];             /* 273b */
extern const uint16_t ncc_rec_tab_b_count;                 /* 2803 */
extern const struct ncc_rec ncc_rec_tab_a[59];             /* 2805 */
extern const uint8_t ncc_rec_tab_a_count[1];               /* 2a53 */
extern const struct ncc_rec *ncc_rec_tab_a_end_w;          /* 2a54 */
extern const struct task_desc task_desc_table[];           /* 2a56 */
extern const uint8_t vfd_glyph_tab[17];                    /* 2bc6 */
extern const uint8_t coin_code_chars[16];                  /* 2bd7 */
extern const uint8_t tariff_call_mode_idx[16];             /* 2be7 */
extern const uint8_t card_bit_mask_tbl[8];                 /* 2bf7 */
extern const uint16_t card_unit_weight[5];                 /* 2bff */
extern const uint8_t card_mult_lut[4];                     /* 2c09 */
extern const uint8_t event_clear_report_map[5];            /* 2c0d */
extern const uint8_t config_sel_slot_tbl[3];               /* 2c12 */
extern const uint8_t config_sel_code_tbl[4];               /* 2c15 */
extern const uint8_t config_sel_slot_count;                /* 2c19 */
extern const uint8_t config_sel_code_inv[16];              /* 2c1a */
extern const uint8_t config_sel_slot_inv[16];              /* 2c2a */
extern const uint16_t menu_tmo_default;                    /* 2c3a */
extern const uint16_t menu_tmo_short;                      /* 2c3c */
extern const uint16_t menu_session_tmo;                    /* 2c3e */
extern const uint16_t menu_tmo_mid;                        /* 2c40 */
extern const uint8_t craft_op_msg_tbl[13];                 /* 2c42 */
extern const struct craft_sub_rec craft_op_sub_recs[5];    /* 2c4f */
extern const uint8_t menu_cb_ret_true[3];                  /* 2c90 */
extern const struct menu_rec menu_recs_grp1002[1];         /* 2c93 */
extern const struct menu_rec menu_recs_grp1004[1];         /* 2c9e */
extern const struct menu_rec menu_recs_grp1000[5];         /* 2ca9 */
extern const struct menu_rec menu_recs_grp1003[24];        /* 2ce0 */
extern const struct menu_rec menu_recs_grp1001[11];        /* 2de8 */
extern const struct menu_group menu_groups_raw[5];         /* 2e61 */
extern const uint8_t menu_group_count;                     /* 2eac */
extern const struct step_ent step_tab[4];                  /* 2ead */
extern const uint8_t des_key_xor_tbl[8];                   /* 2ebd */
extern const uint8_t dial_special_tbl[9];                  /* 2ec5 */
extern const uint8_t dial_special_count;                   /* 2ece */
extern const uint8_t nibble_key_code_tbl[10];              /* 2ecf */
extern const far_fn card_handler_table[6];                 /* 2ed9 */
extern const uint16_t nv_store_size;                       /* 2ee5 */
extern const far_fn apdu_session_cells[4];                 /* 2ee7 */
extern const uint8_t u64_dec125_tbl[58][8];                /* 2eef */
extern const uint8_t pool_30bf[10];                        /* 30bf */
extern const char str_set_timer_for_dl[21];                /* 30c9 */
extern const char str_delete_all_dl_timers[21];            /* 30de */

/* reader views of pool objects (the same object, read with another element type) */
#define NCC_REC_TAB_A_BYTES  ((const uint8_t *)ncc_rec_tab_a)   /* the 10-byte records walked as bytes (03, 06); 06 indexes as n * 10 + view (table address added last, as the ROM does) */
#define NCC_REC_TAB_B_BYTES  ((const uint8_t *)ncc_rec_tab_b)

#endif
