/* ramviews.h -- view unions over RAM cells.
 * Types only. Each `union <cell>_view` joins the canonical type of a RAM cell with the typed
 * views other modules take of the same bytes (arms f/p/t/raw/blk/rows... and role-named arms),
 * so every RAM address has exactly one name and one definition (the cell, in the RAM units)
 * and a view is spelled <cell>.<arm>. Kept apart from globals_ram.h so the RAM-definition units
 * can include just the types (SC180 1.60d per-TU symbol budget: 3,903 names).
 * An arm named like a typedef gets a `_v` suffix (SC180 Error 310). */
#ifndef RAMVIEWS_H
#define RAMVIEWS_H
#include <STDINT.H>
#include "nccframe.h"   /* struct ncc_ctl_frame / ncc_data_frame / ncc_terminal_id_s */
#include "nccprov.h"
#include "apdufn.h"
#include "descblk.h"
#include "cdrrec.h"
#include "nccrecs.h"
#include "callbufs.h"
#include "coinuart.h"
#include "cardsec.h"    /* struct stats_record / provision_table */
#include "slottab.h"    /* struct slot_ent only (slot_tab[] needs a complete element type; 8 members) */
#include "cardtype.h"   /* struct card_type only (card_type_tbl[] needs a complete element type) */
#include "pchan_rec.h"   /* pchan_a_state_t / pchan_b_state_t only (pchan_a/pchan_b are OBJECTS used whole: struct assignment) */
#include "rec33.h"   /* struct rec33 (rec33_table[0x21]) */
#include "nccqueue.h"   /* struct NccQueue (ncc_alarm_queue / ncc_maint_queue) */
#include "nccring.h"   /* struct ring (cdr_list_ring / table_ack_ring) */
#include "RAMBLKS.H"   /* small cell record types */
#include "pmsg.h"   /* struct periph_msg_slot */
#include "pchanq.h"   /* pchan_inq_t / pchan_outq_t */
#include "BUFPOOL.H"   /* bufh_t (4 B) */
#include "TCB.H"   /* Tcb (24 B): task_table[] / cur_tcb */
#include "cardslot.h"   /* struct card_slot (objects card_slot_a / card_op_status_slot) */
#include "NVHDR.H"   /* nv_hdr_t (11 B) */
#include "CONFIGTY.H"   /* struct config_rec (config_image is an OBJECT: complete type, no forward; 32 members) */

union card_cb_ctx_view {
    struct card_ctx *p;
    uint8_t raw;   /* view: card_cb_ctx_raw */
};

union card_cur_slot_view {
    struct card_slot *p;
    struct q5a_cs *q5a_cs;   /* view: card_cur_slot_q5a_cs */
};

union card_op_status_slot_view {
    struct card_slot f;
    uint8_t raw[0x27e];   /* view: card_op_status_slot_raw */
};

union card_slot_ctl_ptr_view {
    struct q5a_cs *p;
    struct card_slot *card_slot;   /* view: the record as a card slot */
};

union card_slot_table_view {
    struct card_slot_reg t[5];
    uint8_t raw;   /* view: card_slot_table_raw */
};

union menu_aux_raw_view {
    uint8_t *p;
    struct rs_rec *rs_rec;   /* view: menu_aux_rs_rec */
};

union menu_list_items_base_view {
    uint16_t w;
    struct menu_item *menu_item_v;   /* view: menu_list_items_base_menu_item */
};

union menu_cur_raw_view {
    uint8_t *p;
    struct l0c_item *l0c_item_v;   /* view: menu_cur_l0c_item */
};

union ui_slot_ctl_state_a_view {
    struct p24_b f;
    uint8_t raw[1];   /* view: ui_slot_ctl_state_a_raw */
};

union slot_b_p24_b_view {
    struct p24_b f;
    uint8_t raw[1];   /* view: slot_b */
};

union line_rec_cur_ptr_view {
    uint8_t *p;
    uint16_t w;   /* view: line_rec_cur_ptr_w */
    struct route_ent_s *route_ent;   /* view: line_rec_cur_ptr_route_ent */
};

union tariff_blk1_view {
    r53_buf_t f;
    m54_s19 m54_s19_v;   /* view: r53_buf_97a9_m54_s19 */
    struct tar_blk tar_blk;   /* view: r53_buf_97a9_tar_blk */
    struct tar6_blk tar6;   /* view: tar6_tbl_97aa */
};

union tariff_blk2_view {
    uint8_t b[19];
    r53_buf_t r53_s19_v;   /* view: tar9_97c5_r53_s19 */
    rate_elt_t r53_s9_v;   /* view: tar9_97c5_r53_s9 */
    m54_s19 m54_s19_v;   /* view: tar9_97c5_m54_s19 */
    m54_s9 m54_s9_v;   /* view: tar9_97c5_m54_s9 */
    struct tar_blk tar_blk;   /* view: tar9_97c5_tar_blk */
    struct tar9_wtail tar9_wtail;   /* view: tar9_97c5_tar9_wtail */
    struct rate_elt_words w;   /* view: a rate element (rate_elt_install) */
    struct tar6_blk tar6;   /* view: a copy of tariff_blk1 (mode byte + three tar6 entries, tariff_default_block_select) */
};

union rate_elt_cur_view {
    rate_elt_t f;
    m54_s9 m54_s9_v;   /* view: rate_elt_cur_m54_s9 */
    struct tar9_wtail tar9_wtail;   /* view: rate_elt_cur_tar9_wtail */
    struct x54_t9 x54_t9;   /* view: rate_elt_cur_x54_t9 */
    struct rate_elt_words w;   /* view: kind + period/charge words (bank_1b) */
};

union tariff_rec_read_view {
    struct rec9 f;
    struct tar_rec tar_rec;   /* view: rec9_97ee_tar_rec */
};

union stats_blk_ptr_view {
    uint8_t *p;
    struct stats_blk *stats_blk;   /* view: ptr_9837_stats_blk */
};

union cdr_list_ring_view {
    struct ring f;
    uint8_t raw[0x18];   /* view: cdr_list_ring_raw */
};

union ncc_alarm_queue_view {
    struct NccQueue f;
    uint8_t raw[0x18];   /* view: ncc_alarm_queue_raw */
};

union ncc_maint_queue_view {
    struct NccQueue f;
    uint8_t raw[0x18];   /* view: ncc_maint_queue_raw */
};

union table_ack_ring_view {
    struct ring f;
    uint8_t raw[0x18];   /* view: ring_9b30_raw */
};

union rec33_table_view {
    struct rec33 t[0x21];
    uint8_t raw[0x441];   /* view: rec33_table_raw */
    uint8_t rows[0x21][0x21];   /* view: rec33_table_rows */
    struct rec33_v v[0x21];   /* view: rec33_table_v */
    struct lrec_a0d8 lrec_a0d8[0x21];   /* view: rec33_table_lrec_a0d8 */
    q12_coin_ent_t q12_coin_ent[0x21];   /* view: rec33_table_q12_coin_ent */
};

union line_records_view {
    uint8_t raw[0x1c5];
    uint8_t rows[7][0x39];   /* view: line_records_rows */
    struct lrec_aafd aafd[7];   /* view: line_records_aafd */
    struct aafd_ent aafd_ent[7];   /* view: line_records_aafd_ent */
    line_rec_t line_rec[7];   /* view: line_records_line_rec */
    struct rec39 rec39[7];   /* view: line_records_rec39 */
};

union card_type_tbl_view {
    struct card_type t[0x20];
    struct ae1f_ent ae1f_ent[0x20];   /* view: card_type_tbl_ae1f_ent */
    struct card36 card36[0x20];   /* view: card_type_tbl_card36 */
    struct card_rec card_rec[0x20];   /* view: card_type_tbl_card_rec */
    struct cr_rec cr_rec[0x20];   /* view: card_type_tbl_cr_rec */
    struct m54_rec m54_rec[0x20];   /* view: card_type_tbl_m54_rec */
    struct m54_rec2 m54_rec2[0x20];   /* view: card_type_tbl_m54_rec2 */
    q12_card_ent_t q12[0x20];   /* view: card_type_tbl_q12 */
    uint8_t raw[0x480];   /* view: card_type_tbl_raw */
    struct rec36 rec36[0x20];   /* view: card_type_tbl_rec36 */
    uint8_t rows[0x20][0x24];   /* view: card_type_tbl_rows */
};

union route_pair_view {             /* one {a,b} pair per bus endpoint: 2.12 has 16 (2.11: 15) */
    uint8_t b[16][2];
    rec2_blk_t blk[16];   /* view: route_pair_blk */
};

union class_rec4_view {
    uint8_t b[20][4];
    rec4_blk_t blk[20];   /* view: class_rec4_blk */
    struct svc6_entry svc6_entry[6];   /* view: class_rec4_svc6_entry */
};

union class_rec2_view {
    uint8_t b[20][2];
    rec2_blk_t blk[20];   /* view: class_rec2_blk */
    struct svc5_entry svc5_entry[5];   /* view: class_rec2_svc5_entry */
};

union b42_sess_view {
    uint8_t b[7];
    struct b42_sess_t blk;   /* view: b42_sess_cb07 */
};

union pchan_a_view {
    pchan_a_state_t f;
    b48_hdr6_t hdr6;   /* view: pchan_a_b48_hdr6 */
};

union b4e_hold_view {
    b4e_hold_t f;
    b_blk10_t blk10;   /* view: b4e_hold_b_blk10 */
};

union b4e_tx_pend_flag_view {
    b4e_txp_t f;
    b_blk10_t blk10;   /* view: b4e_tx_pend_flag_b_blk10 */
};

union pchan_b_view {
    pchan_b_state_t f;
    b4e_b6_t b4e_b6;   /* view: pchan_b_b4e_b6 */
};

union sm_cba5_dial_ctx_view {
    struct dial_ctx *p;
    struct sm_rec *sm_rec;   /* view: sm_cba5 */
};

#endif
