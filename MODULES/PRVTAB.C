/* PRVTAB.C -- Provisioning table load/audit/verify and VFD bring-up step.
 * 8 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
struct NccQueue;
struct ncc_queue_desc;
struct opc_rec;
struct ring;
extern uint8_t coin_enable_table_send_next();
extern void  periph_rx_frame_handle();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void stats_alarm_leds_update(void);
extern void stats_record_clear_and_seal(void);
extern void ncc_queue_rebuild_pointers(struct ncc_queue_desc *q);
extern void ring_reset_desc_state(struct ring *r);
extern void  stats_report_block_rebuild();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void ncc_queue_reset(struct NccQueue *q);
extern uint16_t cdr_summary_slot_crc(uint8_t i);
extern uint16_t opcode_buf_read_dispatch();
extern uint16_t opcode_len_by_class();
extern void opcode_buf_load_dispatch(struct opc_rec *p);
extern uint8_t opcode_data_ptr_by_class();
extern void opcode_flag_byte_set();
extern uint8_t ring_audit_slot_range(struct ring *r, uint8_t type, int16_t start, int16_t count);
extern void ring_rec_addr_calc_copy(struct ring *r);
extern uint8_t ring_header_init();
extern void ui_noop_stub();
extern void cmd_table_scan_from_start();

#include "TCB.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "NCCRING.H"
#include "NCCQUEUE.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "NCCQDESC.H"
#include "NCCPROV.H"
#include "CFGTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "EEPROM.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "BUFRING.H"
#include "CMDTAB.H"
#include "ERRCTR.H"
#include "EVTFLAG.H"
#include "HWBOOT.H"
#include "KIPC.H"
#include "KSCHED.H"
#include "KTIME.H"
#include "KUTIL.H"
#include "OPCBUF.H"
#include "PERLINK.H"
#include "PRVTAB.H"
#include "RNGREC.H"
#include "UISTATE.H"
#include "VFDDRV.H"

#include <STRING.H>

struct ptab;

struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };

/* ---- functions this module calls ---- */

extern uint8_t crc16_table_calc(uint16_t len, uint8_t *data, uint16_t *crc);

/* ---- functions defined in this module ---- */
void ring_audit_chunk_advance(uint8_t ring, uint16_t n);
int16_t ram_table_audit_step(void);
void ncc_slot_table_reinit_mismatch(uint8_t mode);
uint8_t verify_sum8_record(struct sum8_rec *rec, uint16_t len);
uint8_t provision_table_load(struct ptab *rec, uint8_t mode);
void provision_tables_load_all(void);
void error_report_gated(uint16_t code);
void vfd_bringup_step(uint8_t arg);

void ring_audit_chunk_advance(uint8_t ring, uint16_t n)
{
    ring_audit_chunk_pos += n;
    if (ring_audit_chunk_pos >= ((struct ring *)(cdr_list_ring.raw + (uint16_t)ring * 0x18))->capacity.s)
        ring_audit_chunk_pos = 0;
    else
        craft_error_count_clear--;
}

int16_t ram_table_audit_step(void)
{
    int16_t X;
    uint8_t *q;
    uint8_t *r;
    uint8_t *s;
    struct trec *t;
    uint16_t v;
    uint8_t b1;
    uint8_t b2;
    uint16_t w;
    if ((ring_flags.b.lo & 0x20) && !(ring_flags.b.craft_error_flags & 0x10))
        X = 0;
    else
        X = 0x40;
    if (event_grp0.b.ctl_events)
        vfd_bringup_step(event_grp0.b.ctl_events);
    if (vfd_bringup_stage == 0 && X != 0) {
        vfd_bringup_step(0);
        ncc_slot_table_reinit_mismatch(0);
        memset(cdr_list_ring.raw, 0, 0xc0);
        b1 = 0;
        q = cdr_list_ring.raw;
        r = ncc_audit_default_rows;
        while (b1 < 8) {
            if (ram_u8_9877 == 1) {
                if (r == ncc_audit_default_rows || r == ncc_audit_default_rows + 9 || r == ncc_audit_default_rows + 18 ||
                    r == ncc_audit_default_rows + 45 || r == ncc_audit_default_rows + 63)
                    ring_rec_addr_calc_copy(r);
            }
            memcpy(q, r, 9);
            ((struct rent *)q)->idx = b1;
            *(uint16_t *)(q + 0x16) = tbl_entry_find_by_key(*r);
            b1++;
            q += 0x18;
            r += 9;
        }
        ram_u8_9877 = 0;
        if (ui_cardslot_flags.b.ncc_call_req_flags & 0x40)
            ncc_queue_reset(ncc_alarm_queue.raw);
    }
    if (terminal_status & 0x80)
        return 0;
    if (X == 0) {
        if (ui_cardslot_flags.b.lo & 8)
            return X;
        sram_integrity_chk_repair(0);
    } else if (ring_flags.b.craft_error_flags & 0x10) {
        if ((v = sram_integrity_chk_repair(1))) {
            error_report_gated(v);
            return 0;
        }
    }
    switch (craft_error_count_clear) {
    case 0:
        ring_audit_chunk_pos = 0;
        ncc_rec_tab_a_cursor = 0;
        ncc_rec_tab_b_cursor = 0;
        if (X)
            craft_error_count_clear = 7;
    case 1: case 2: case 3: case 4: case 5: case 6: case 7:
        if (X)
            break;
        q = (uint8_t *)(cdr_list_ring.raw + (uint16_t)craft_error_count_clear * 0x18);
        if (q == cdr_list_ring.raw || q == ring_rec_pending_class38 || q == ring_rec_pending_class25 ||
            q == (uint8_t *)&ring_big_buf.ring_desc_last || q == ring_rec_index_image)
            ring_reset_desc_state(q);
        else
            ncc_queue_rebuild_pointers(q);
        w = 0;
        switch (craft_error_count_clear) {
        case 0:
            if (ui_cardslot_flags.b.lo & 0x20)
                w = route_entry_pool.raw[631];
            else
                w = route_entry_pool.raw[601];
            break;
        case 1:
            w = route_entry_pool.raw[621];
            break;
        case 2:
            w = route_entry_pool.raw[664];
            break;
        }
        if (w) {
            if (!(*(int16_t *)(q + 0x0a) < (int16_t)w)) {
                if (!(ncc_dla_state_flags.b.lo & 0x80))
                    task_signal(TASK_DLA, 0x10);
            }
        }
        break;
    case 8:
        if (ring_audit_slot_range((struct ring *)cdr_list_ring.raw, 1, ring_audit_chunk_pos, 0x0a) == 1)
            X = 1;
        else
            X = 0;
        ring_audit_chunk_advance(0, 0x0a);
        break;
    case 11:
    case 12:
        b1 = 0;
        b2 = 0;
        q = (uint8_t *)(cdr_list_ring.raw + (uint16_t)(uint8_t)(craft_error_count_clear - 8) * 0x18);
        if (!(ncc_rec_tab_a_cursor++))
            audit_rec_cursor = *(struct rent **)(q + 5);
        if (audit_rec_cursor->idx & 0x80) {
            if (crc16_table_calc(*(uint16_t *)(q + 3) - 3, audit_rec_cursor->data, &v)) {
                error_report_gated(0x0d97);
                return 0;
            }
            if (v != audit_rec_cursor->crc || !tbl_entry_find_by_key(**(uint8_t **)(q + 0x16))) {
                b2 = 1;
                if (ring_flags.b.lo & 0x20) {
                    b1 = 1;
                    error_report_gated(audit_ring_err_codes[(uint8_t)(craft_error_count_clear - 7)]);
                }
            } else {
                if (!(ring_flags.b.lo & 0x20))
                    audit_rec_cursor->idx = 0x80;
            }
        } else
            b2 = 1;
        if (b2) {
            audit_rec_cursor->idx = 0;
            audit_rec_cursor->crc = 0;
            if (audit_rec_cursor->crc != 0 || audit_rec_cursor->idx != 0) {
                error_report_gated(0x0d97);
                return 0;
            }
        }
        audit_rec_cursor = (struct rent *)((uint8_t *)audit_rec_cursor + *(uint16_t *)(q + 3));
        if (*(uint16_t *)(q + 7) == (uint16_t)audit_rec_cursor)
            ncc_rec_tab_a_cursor = 0;
        if (b1 || !ncc_rec_tab_a_cursor) {
            q[9] = 2 - b1;
            ncc_queue_rebuild_pointers(q);
        }
        if (!ncc_rec_tab_a_cursor)
            break;
        return X;
    case 9:
        if (ring_audit_slot_range((struct ring *)ring_rec_pending_class38, 1, ring_audit_chunk_pos, 2) == 1)
            X = 1;
        else
            X = 0;
        ring_audit_chunk_advance(1, 2);
        break;
    case 10:
        if (ring_audit_slot_range((struct ring *)ring_rec_pending_class25, 2, ring_audit_chunk_pos, 2) == 1)
            X = 1;
        else
            X = 0;
        ring_audit_chunk_advance(2, 2);
        break;
    case 13:
        if (ring_audit_slot_range((struct ring *)ring_rec_index_image, 5, ring_audit_chunk_pos, 2) == 1)
            X = 1;
        else
            X = 0;
        ring_audit_chunk_advance(5, 2);
        break;
    case 14:
        break;
    case 15:
    case 16:
        craft_error_count_clear = 0x11;
    case 17:
        for (t = (struct trec *)TIMER_TABLE_BASE; t < (struct trec *)TIMER_TABLE_END; t++) {
            b2 = 0;
            if (t->flags & TE_IN_USE) {
                b1 = sum8_buf(t->d, 0x0d);
                if (b1 != t->sum || !task_id_valid(t->d[0]) || t->l7 < 0x259e9d80L) {
                    b2 = 1;
                    if (ring_flags.b.lo & 0x20)
                        error_report_gated(0x8213);
                } else {
                    if (!(ring_flags.b.lo & 0x20)) {
                        if (t->flags & 8)
                            b2 = 1;
                        else
                            t->flags &= 0xbf;
                    }
                }
            } else
                b2 = 1;
            if (b2) {
                t->flags = 0;
                t->sum = 0;
                if (t->sum != 0 || t->flags != 0) {
                    error_report_gated(0x0d97);
                    return 0;
                }
            }
        }
        break;
    case 18:
        if (!(ring_flags.b.lo & 0x20) && !(ui_cardslot_flags.w & 0x1000))
            break;
        s = (uint8_t *)((uint16_t)(ncc_rec_tab_a_cursor++) * 10 + NCC_REC_TAB_A_BYTES);
        if (s == (const uint8_t *)ncc_rec_tab_a_end_w) {
            ncc_rec_tab_a_cursor--;
            if (ncc_rec_tab_b_cursor < ncc_rec_tab_b_count) {
                s = (uint8_t *)((uint16_t)(ncc_rec_tab_b_cursor++) * 10 + NCC_REC_TAB_B_BYTES);
                if (provision_table_load((struct ptab *)s, ram_u8_9876 + 1))
                    X = 0;
                return X;
            }
            if (provision_flags_sync(1)) {
                if (!X)
                    stat_flags_update_by_op(0, 0);
            }
            ncc_rec_tab_a_cursor = 0;
            ncc_rec_tab_b_cursor = 0;
            ram_u8_9876 = 0;
            break;
        } else {
            if (provision_table_load((struct ptab *)s, ram_u8_9876 + 1))
                X = 0;
            return X;
        }
    case 19:
        if (ncc_status_flags_b4d9 & 0x10) {
            if (cdr_list_ring.f.stored.s < cdr_list_ring.f.capacity.s) {   /* keep-cast: signed int16 compare; naming to uint16 ring_index_9aaa/wr flips signedness + mixes with the 1309 use -> drops bank_06 */
                event_flag_clear(0x294, 0);
                break;
            }
        }
        if (ncc_status_flags_b4d9 & 0x10)
            break;
        if (cdr_list_ring.f.stored.u != cdr_list_ring.f.capacity.u)   /* keep-cast: ring_index_9aaa/wr, paired with the signed compare above */
            break;
        error_report(0x294);
        break;
    case 20:
        if (!verify_sum8_record((struct sum8_rec *)(uint8_t *)&provision_table_checksum, 0x3b))
            break;
        stats_report_block_rebuild((stats_block_dirty_flags & 2) ? (void *)&stats_block_tail_7b[3] : (void *)0);
        break;
    case 22:
        if (verify_sum8_record((struct sum8_rec *)rec_b2d8_hdr.p, 0x3a))
            error_report(0x1c3e);
        break;
    case 21:
        if (verify_sum8_record((struct sum8_rec *)stats_record_block.raw, 0x47))
            stats_record_clear_and_seal();
        if (X == 0)
            break;
        craft_error_count_clear = 0;
        if (!(ring_flags.b.lo & 0x20)) {
            ui_cardslot_flags.b.ncc_call_req_flags &= 0xef;
            task_signal(TASK_STARTUP, 8);
        } else {
            task_signal(TASK_MENU, 0x1000);
            ring_flags.b.craft_error_flags &= 0xef;
        }
        return 0;
    case 23:
        if (verify_sum8_record((struct sum8_rec *)call_stats_record_ptr.p, 0x51))
            call_stats_record_ptr.w = 0;
        if (index_image_valid) {
            if (ring_header_init(0))
                index_image_valid = 0;
        }
        break;
    case 24:
        if (verify_sum8_record((struct sum8_rec *)rec_b2d2_hdr.p, 0x63))
            rec_b2d2_hdr.w = 0;
        break;
    case 25:
        if (ui_cardslot_flags.b.lo & 1)
            boot_nvram_restore_q_init(0);
        if ((term_fault_word_b.b.lo & 3) || (ncc_status_flags_b4d9 & 4) ||
            (term_fault_word_a.b.lo & 0x11) || (term_fault_word_a.b.craft_oos_flags & 1)) {
            if (!(ncc_call_req_pend & 0x1000) && !(ncc_dla_state_flags.b.lo & 0x10)) {
                task_signal(TASK_DLA, 0x1000);
                craft_status_flags_9845 |= 4;
            }
        }
        stats_alarm_leds_update();
        break;
    case 26:
        ncc_slot_table_reinit_mismatch(1);
        ui_noop_stub();
        break;
    case 27:
        cmd_table_scan_from_start();
        break;
    default:
        craft_error_count_clear = 0;
        return X;
    }
    craft_error_count_clear++;
    return X;
}

void ncc_slot_table_reinit_mismatch(uint8_t mode)
{
    uint8_t i;
    for (i = 0; i < 0x18; i++) {
        if (cdr_summary_slot_crc(i) != *(uint16_t *)(RA_ncc_slot_table + (uint16_t)i * 16)) {
            memset((void *)(ncc_slot_table + (uint16_t)i * 16), 0, 16);
            if (mode == 1)
                error_report(0x8213);
        }
    }
}

uint8_t verify_sum8_record(struct sum8_rec *rec, uint16_t len)
{
    uint8_t s;
    struct sum8_rec *q = rec;
    if (q) {
        s = sum8_buf(&q->flag, len);
        if (s != q->sum || q->flag == 0) {
            if (ring_flags.b.lo & 0x20) {
                q->sum = 0;
                if (q->sum)
                    error_report_gated(0x0d97);
                else
                    error_report_gated(0x8213);
            }
            return 1;
        }
    }
    return 0;
}

uint8_t provision_table_load(struct ptab *rec, uint8_t mode)
{
    uint8_t *x;
    uint8_t *y;
    uint8_t z;
    if (rec->w8 == 0) {
        switch (rec->op) {
        case 0x5d:
        case 0x5e:
            break;
        default:
            return 0;
        }
    }
    x = (uint8_t *)(rec->w4 - 3);
    z = opcode_data_ptr_by_class(rec);
    if (mode == 1 && z) {
        if (opcode_buf_read_dispatch(rec, (uint8_t *)&y)) {
            error_report_gated(0x0d97);
            return 1;
        }
        if (!opcode_len_by_class(rec, y))
            return 0;
    }
    opcode_buf_load_dispatch(rec);
    opcode_flag_byte_set(rec, 0);
    switch (rec->op) {
    case 0x15:
        if (mode) {
            memcpy(craft_tel_number_rec.raw, config_image.prov_craft_tel_number, 5);
            memcpy(craft_ncc_num1_head, config_image.prov_ncc_num1_head, 6);
            memcpy(craft_ncc_num1_tail, config_image.prov_ncc_num1_tail, 4);
            memcpy(craft_ncc_num2_head, config_image.prov_ncc_num2_head, 6);
            memcpy(craft_ncc_num2_tail, config_image.prov_ncc_num2_tail, 4);
        }
        break;
    case 0x1a:
        if (mode) {
            menu_gate_cfg_block_cmd = config_image.install_mode;
            config_sel_aabd = config_image.sel_count;
            config_sel_byte_lo_aabb = config_image.config_sel_lo_byte;
            config_sel_byte_hi_aabc = config_image.config_sel_hi_byte;
        }
        provision_param_9879 = ledger_aaca.b.lo;
        tone_param_9878 = ledger_aaca.b.hi;
    case 0x5c:
        periph_rx_frame_handle(1);
        break;
    case 0x37:
        periph_rx_frame_handle(1);
        break;
    case 0x1f:
        if (mode) {
            memcpy(dial_prefix_a_packed, config_image.prov_dial_prefix_ab, 8);
            dial_select_flags = config_image.prov_dial_select_flags;
            memcpy(dial_prefix_c_packed, config_image.prov_dial_prefix_c, 6);
        }
        break;
    case 0x54:
        if (mode)
            memcpy(msg_record_bytes_a0c6, config_image.prov_msg_record_bytes, 5);
        break;
    case 0x21:
        if (mode)
            ncc_speed_flag = config_image.prov_ncc_speed_flag;
        break;
    case 0x22:
        route_entry_pool.f.provision_cleared_a82f = 0;
        break;
    case 0x20:
        route_entry_pool.f.provision_cleared_a857 = 0;
        break;
    case 0x23:
        route_entry_pool.f.nvram_time_window_a815 = 0;
        break;
    case 0x32:
        coin_enable_table_send_next(1);
        break;
    }
    if (opcode_buf_read_dispatch(rec, 0)) {
        error_report_gated(0x0d97);
        return 1;
    }
    if (mode) {
        if (ring_flags.b.lo & 0x20)
            error_report_gated(0x8212);
    }
    if (*x)
        return 0;
    return 0;
}

void provision_tables_load_all(void)
{
    uint8_t *p;
    uint16_t i;
    for (p = NCC_REC_TAB_A_BYTES; p < (const uint8_t *)ncc_rec_tab_a_end_w; p += 10) {
        if (provision_table_load(p, 0))
            return;
        wdog_strobe();
    }
    for (i = 0, p = NCC_REC_TAB_B_BYTES; i < ncc_rec_tab_b_count; p += 10, i++) {
        if (provision_table_load(p, 0))
            return;
        wdog_strobe();
    }
    provision_flags_sync(1);
}

void error_report_gated(uint16_t code)
{
    if ((ring_flags.b.craft_error_flags & 0x10) == 0) {
        error_report(code);
        return;
    }
    if (code == 0x0d97) {
        task_signal(TASK_MENU, 0x2000);
        ring_flags.b.craft_error_flags &= 0xef;
        craft_error_count_clear = 0;
    } else {
        (craft_op_answer_flags.b.craft_op_status_flags) |= 4;
    }
}

void vfd_bringup_step(uint8_t arg)
{
    uint8_t *p;
    if (arg == 0)
        arg = 1;
    if (arg & 1) {
        switch (vfd_bringup_stage) {
        case 1:
            irq_disable();
            eeprom_ctrl_shadow |= 0x10;
            io_port_store_byte(0x42, eeprom_ctrl_shadow);
            crit_exit_keep_ix();
        case 0:
            task_set_flags_cur(1, 5);
            break;
        case 2:
            irq_disable();
            eeprom_ctrl_shadow &= 0xef;
            io_port_store_byte(0x42, eeprom_ctrl_shadow);
            crit_exit_keep_ix();
            task_set_flags_cur(1, 0x0c);
            break;
        case 3:
            vfd_ctrl_cmd(0x14, 0);
            for (p = vfd_bringup_msg_a; p < vfd_bringup_msg_b; p++)
                vfd_put_char(*p);
            vfd_ctrl_cmd(0x14, 0);
            for (p = vfd_bringup_msg_b; p < vfd_bringup_msg_b + 7; p++)
                vfd_put_char(*p);
            irq_disable();
            ctrl43_out_shadow |= 0x20;
            io_port_store_byte(0x43, ctrl43_out_shadow);
            crit_exit_keep_ix();
            task_set_flags_cur(1, 5);
            break;
        case 4:
            task_signal(TASK_STARTUP, 4);
            vfd_ctrl_cmd(0x14, 0);
            break;
        }
        vfd_bringup_stage++;
    }
}
