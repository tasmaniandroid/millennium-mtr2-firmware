/* const_tables.h -- the FW 2.11 resident CONST pool (0x1930-0x324D): record types and declarations of every object defined in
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

extern const uint8_t vfd_bringup_msg_a[7];                 /* 1930 */
extern const uint8_t vfd_bringup_msg_b[7];                 /* 1937 */
extern const uint16_t audit_ring_err_codes[6];             /* 193e */
extern const uint8_t ncc_audit_default_rows[72];           /* 194a */
extern const char fw_ident_mark[1];                        /* 1992 */
extern const char fw_load_id_text[7];                      /* 1993 */
extern const char fw_version_text[20];                     /* 199a */
extern const uint16_t pool_w_19ae;                         /* 19ae */
extern const uint8_t pool_zero_19b0[649];                  /* 19b0 */
extern const uint8_t pool_b_1c39[1];                       /* 1c39 */
extern const uint16_t opcode_86_default_len;               /* 1c3a */
extern const uint8_t pool_dflt_1c3c[13];                   /* 1c3c */
extern const uint8_t pool_zero_1c49[4];                    /* 1c49 */
extern const uint8_t name_rec_tab_1c4d[651];               /* 1c4d */
extern const uint8_t pool_zero_1ed8[441];                  /* 1ed8 */
extern const uint8_t cfg_dflt_2091[12];                    /* 2091 */
extern const uint8_t pool_zero_209d[13];                   /* 209d */
extern const uint8_t cfg_dflt_20aa[15];                    /* 20aa */
extern const uint8_t pool_zero_20b9[10];                   /* 20b9 */
extern const uint8_t cfg_dflt_20c3[110];                   /* 20c3 */
extern const uint8_t pool_zero_2131[20];                   /* 2131 */
extern const uint8_t cfg_dflt_2145[115];                   /* 2145 */
extern const uint8_t pool_zero_21b8[257];                  /* 21b8 */
extern const uint8_t cfg_dflt_22b9[35];                    /* 22b9 */
extern const uint8_t pool_zero_22dc[19];                   /* 22dc */
extern const uint8_t cfg_dflt_22ef[93];                    /* 22ef */
extern const uint8_t pool_zero_234c[87];                   /* 234c */
extern const uint8_t cfg_dflt_23a3[73];                    /* 23a3 */
extern const uint8_t pool_zero_23ec[91];                   /* 23ec */
extern const uint8_t pool_b_2447[1];                       /* 2447 */
extern const uint16_t opcode_1d_default_len;               /* 2448 */
extern const uint8_t pool_dflt_244a[2];                    /* 244a */
extern const uint8_t pool_zero_244c[25];                   /* 244c */
extern const uint8_t install_mode_phase_map[4];            /* 2465 */
extern const uint8_t pool_2469[4];                         /* 2469 */
extern const int32_t secs_per_day;                         /* 246d */
extern const uint16_t mins_per_day;                        /* 2471 */
extern const uint8_t rtc_month_len[24];                    /* 2473 */
extern const uint8_t pool_248b[6];                         /* 248b */
extern const uint16_t crc16_arc_res_tbl[256];              /* 2491 */
extern const struct ncc_rec ncc_rec_tab_b[20];             /* 2691 */
extern const uint16_t ncc_rec_tab_b_count;                 /* 2759 */
extern const struct ncc_rec ncc_rec_tab_a[59];             /* 275b */
extern const uint8_t ncc_rec_tab_a_count[1];               /* 29a9 */
extern const struct ncc_rec *ncc_rec_tab_a_end_w;          /* 29aa */
extern const struct task_desc task_desc_table[];           /* 29ac */
extern const uint8_t msg_pair_tab_dflt[10];                /* 2b5c */
extern const uint8_t msg_pair_tab_0[232];                  /* 2b66 */
extern const uint8_t msg_pair_tab_2[232];                  /* 2c4e */
extern const uint8_t msg_pair_tab_1[232];                  /* 2d36 */
extern const uint8_t msg_pair_tab_3[232];                  /* 2e1e */
extern const uint8_t msg_char_map[23];                     /* 2f06 */
extern const uint8_t vfd_glyph_tab[17];                    /* 2f1d */
extern const uint8_t coin_code_chars[16];                  /* 2f2e */
extern const uint8_t tariff_call_mode_idx[16];             /* 2f3e */
extern const uint8_t card_bit_mask_tbl[8];                 /* 2f4e */
extern const uint16_t card_unit_weight[5];                 /* 2f56 */
extern const uint8_t card_mult_lut[4];                     /* 2f60 */
extern const uint8_t config_sel_slot_tbl[2];               /* 2f64 */
extern const uint8_t config_sel_code_tbl[4];               /* 2f66 */
extern const uint8_t config_sel_slot_count;                /* 2f6a */
extern const uint8_t config_sel_code_inv[16];              /* 2f6b */
extern const uint8_t config_sel_slot_inv[16];              /* 2f7b */
extern const uint16_t menu_tmo_default;                    /* 2f8b */
extern const uint16_t menu_tmo_short;                      /* 2f8d */
extern const uint16_t menu_session_tmo;                    /* 2f8f */
extern const uint16_t menu_tmo_mid;                        /* 2f91 */
extern const uint8_t craft_op_msg_tbl[13];                 /* 2f93 */
extern const struct craft_sub_rec craft_op_sub_recs[5];    /* 2fa0 */
extern const uint8_t menu_cb_ret_true[3];                  /* 2fe1 */
extern const struct menu_rec menu_recs_grp1002[1];         /* 2fe4 */
extern const struct menu_rec menu_recs_grp1004[1];         /* 2fef */
extern const struct menu_rec menu_recs_grp1000[5];         /* 2ffa */
extern const struct menu_rec menu_recs_grp1003[22];        /* 3031 */
extern const struct menu_rec menu_recs_grp1001[11];        /* 3123 */
extern const struct menu_group menu_groups_raw[5];         /* 319c */
extern const uint8_t menu_group_count;                     /* 31e7 */
extern const struct step_ent step_tab[4];                  /* 31e8 */
extern const uint16_t des_key_xor_tbl[8];                  /* 31f8 */
extern const uint8_t dial_special_tbl[9];                  /* 3208 */
extern const uint8_t dial_special_count;                   /* 3211 */
extern const uint8_t nibble_key_code_tbl[10];              /* 3212 */
extern const far_fn card_handler_table[7];                 /* 321c */
extern const uint8_t pool_322a[16];                        /* 322a */
extern const uint16_t nv_store_size;                       /* 323a */
extern const far_fn apdu_session_cells[4];                 /* 323c */
extern const uint8_t pool_3244[10];                        /* 3244 */

/* reader views of pool objects (the same object, read with another element type) */
#define NCC_REC_TAB_A_BYTES  ((const uint8_t *)ncc_rec_tab_a)   /* the 10-byte records walked as bytes (03, 06); 06 indexes as n * 10 + view (table address added last, as the ROM does) */
#define NCC_REC_TAB_B_BYTES  ((const uint8_t *)ncc_rec_tab_b)

#endif
