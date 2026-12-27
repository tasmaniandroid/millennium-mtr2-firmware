/* NCCSESS.C -- NCC session task: tx record build, record append, provisioning table write, link events; dL timer cancel/reset. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * 24 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_ncc_session_reset
	.public	_ncc_link_event
	.public	_ncc_tx_record_build
	.public	_ncc_session_task
#endasm

#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
struct ncc_rec_hdr;
struct ring;
extern uint8_t ncc_tx_select();
extern void index_image_rebuild_seal(void);
extern void line_call_state_update();
extern void timer20_window_arm_wrapper();
extern void scard_des_key_cache_clear();
extern uint8_t ring_record_validate_read(struct ring *r);
extern uint8_t ring_rec_write_with_header(struct ring *r);
extern void aux_dev_session_stop();
extern void dla_session_end_arm();
extern void dl_request_block_build();
extern void far_copy_by_opcode_class(struct ncc_rec_hdr *r, uint16_t a, uint16_t b, uint16_t c);

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "NCCRING.H"
#include "NCCQUEUE.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "NCCQDESC.H"
#include "NCCPROV.H"
#include "NCCFRAME.H"
#include "CFGTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "ALMLOG.H"
#include "AUXDEV.H"
#include "AUXSTAGE.H"
#include "CALWINDW.H"
#include "CDRSUM.H"
#include "CFGSEL.H"
#include "CRDTYPE.H"
#include "DIANUM.H"
#include "DIASTR.H"
#include "DLAHAND.H"
#include "EEPCFGRW.H"
#include "NCCL2.H"
#include "NCCSESS.H"
#include "PERLINK.H"
#include "PERTXQ.H"
#include "SIONCC1.H"
#include "STACLOSE.H"
#include "TMRSLOT.H"
#include "UTLCONV.H"

#include <STRING.H>

/* prototypes from CMDTAB.H, ERRCTR.H, EVTFLAG.H, FARFETCH.H, HWBOOT.H, KIPC.H, KUTIL.H, OPCBUF.H, RNGREC.H, RTCCAL.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void error_report(uint16_t err);   /* hand asm, ASM/ERRCTR.ASI */
extern void event_flag_clear(uint16_t code, uint8_t flag);
extern void event_flag_update(uint16_t code, uint8_t set, uint8_t extra);
extern void inc_u16_at(uint16_t *counter, uint16_t sum);   /* hand asm, RESIDENT/KUTIL.ASM */
extern void nvram_time_window_adjust(uint8_t mode);
extern uint8_t provision_flags_sync(uint8_t mode);
extern uint8_t rtc_datetime_to_epoch(const uint8_t *dt, uint32_t *out);
extern void rtc_field_to_epoch_5(const uint8_t *f, uint32_t *out);
extern void rtc_time_sync_apply(uint16_t key, uint32_t *base);
extern void sched_locked_snapshot2(uint16_t *src, uint16_t arg);   /* hand asm, RESIDENT/KUTIL.ASM */
extern void sched_locked_store8_clear_u16(uint8_t *dst, uint8_t val, uint16_t *clr);   /* hand asm, RESIDENT/KUTIL.ASM */
extern void startup_alarm_tmr_rearm(void);
extern void task_clear_flags_lo4_all(uint16_t task);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal_grp(uint8_t task, uint16_t flags);   /* hand asm, RESIDENT/KIPC.ASM */
extern uint8_t *tbl_entry_find_by_key(uint8_t k);

/* ---- functions this module calls ---- */

extern void error_counters_clear(uint16_t a);
extern uint8_t get_install_mode(void);
extern void modreg_init_all(uint16_t a);
extern void ncc_status_flags_merge(uint8_t *p);
extern uint16_t opcode_buf_read_dispatch(struct ncc_rec_hdr *r, uint16_t a);
extern void opcode_flag_byte_set(struct ncc_rec_hdr *r, uint16_t a);
extern void  ring_reset_desc_state();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void rtc_field_to_epoch_0(uint8_t *a, uint32_t *b);
extern uint8_t sum8_buf(uint16_t buf, uint16_t n);
extern void task_clear_flags(uint16_t a, uint16_t b);
extern void task_clear_flags4_locked(uint16_t a, uint16_t b);
extern void task_evt_clear_locked(uint16_t a);
extern void task_set_flags(uint16_t a, uint16_t b, uint16_t c);
extern void task_signal(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
uint8_t ncc_queue_slot_flag80_test(uint8_t id);
void msg_record_append(uint8_t *desc, uint8_t *dst);
uint16_t ncc_session_task(void);
uint8_t ncc_tx_record_build(void);
void provision_table_write(struct ncc_rec_hdr *rec, uint16_t a, uint16_t b, uint16_t c, uint32_t d);
void ncc_tx_next_type_select(void);
uint8_t ncc_link_event(uint16_t ev, uint8_t code, uint8_t sub);
void ncc_session_reset(void);
uint8_t ncc_queue_slot_alloc(struct ncc_queue_desc *q);
void ncc_queue_slot_ack_pop(struct ncc_queue_desc *q);
uint8_t ncc_queue_slot_matches(struct ncc_qslot *s, uint8_t mode);
uint8_t *ncc_queue_find_free_slot(struct ncc_queue_desc *q);
void ncc_queue_slot_finalize(struct ncc_queue_desc *q, struct ncc_qslot *s, uint16_t *clr);
uint8_t ncc_queue_slot_crc(struct ncc_queue_desc *q, uint8_t *slot);
void ncc_queue_reset(struct NccQueue *q);
void ncc_queue_rebuild_pointers(struct ncc_queue_desc *q);
uint8_t ncc_queue_pending(struct ncc_queue_desc *q, uint8_t flags);
uint16_t seq_counter_next_nonzero(void);
void read_b2a3_b2a4_pair_delay(uint8_t *p);
void ncc_diag_inc(uint16_t *counter);
void sched_timer_snapshot_setup(uint16_t *p, uint16_t delta);
void dl_schedule_timer_arm(void);
void ncc_table5e_code_download(void);
void dl_timer_cancel_reset(void);

uint8_t ncc_queue_slot_flag80_test(uint8_t id)
{
    struct rec_desc_5000 *d;
    uint8_t f;
    uint8_t r;

    r = 0;
    d = tbl_entry_find_by_key(id);
    if (d) {
        f = *(d->p - 3);
        if (f & 0x80)
            r = 1;
    }
    return r;
}

/* msg_record_append: a msg routine between ncc routines -- the ROM places it here (link order kept) */

void msg_record_append(uint8_t *desc, uint8_t *dst)
{
    uint8_t n;

    n = ((struct ncc_rec_dsc *)desc)->len;   /* 2.12 reads the 16-bit length word (2.11: its low byte) */
    if (desc[0] != 0x35)
        *dst = desc[0];
    memcpy(msg_record_buf_ptr.p, dst, n);
    if (*dst == 0x0a) {
        *(msg_record_buf_ptr.p + (&ncc_call_status_flags_b4c5 - (ncc_input_status_rec.raw + 0))) &= 0x7f;
        memcpy(msg_record_buf_ptr.p + (&ncc_input_status_rec.f.ncc_record_field_1[0] - (ncc_input_status_rec.raw + 0)), &msg_record_bytes_a0c6[0], 5);
        memcpy(&ncc_msg_record_flag_buf[0], msg_record_buf_ptr.p, n);
    }
    if (*dst == 0x3c)
        *(msg_record_buf_ptr.p + (&ncc_record_b40a_base.f.ncc_record_end_marker[0] - (ncc_record_b40a_base.raw + 0))) = get_install_mode();
    if (*dst == 0x33)
        ncc_dla_state_flags.b.lo &= 0xfb;
    msg_record_buf_ptr.p += n;
    ncc_data_frame_buf.ncc_tx_len += n;
}

uint16_t ncc_session_task(void)
{
    uint16_t t;

    if (event_grp0.b.ctl_events & 1) {
        ncc_link_event(0x40, 0, 0);
        return 0;
    }
    if (event_grp0.b.ctl_events & 8) {
        ncc_tx_next_type_select();
        return 0;
    }
    if ((uint8_t)event_grp23.w & 4) {
        t = RA_cdr_list_ring;
        while (t < RA_cdr_list_ring + 8 * 0x18) {
            if (RA_ring_rec_pending_class38 == t || RA_ring_rec_pending_class25 == t || RA_ring_rec_index_image == t
                || RA_cdr_list_ring == t || RA_ring_big_buf == t)
                ring_reset_desc_state(t);
            else
                ncc_queue_rebuild_pointers((struct ncc_queue_desc *)t);
            t += 0x18;
        }
        if (ncc_speed_flag)
            ncc_session_timeout_ticks = 0x1770;
        else
            ncc_session_timeout_ticks = 0x5dc0;
        ncc_msg_record_flag_buf[0] = 0;
        ncc_session_flag_b4a9 = 0;
        ncc_session_flag_b4a2 = 0;
        ncc_session_tx_flag = 0;
        ncc_link_event_flags = 0;
        ncc_link_event_code = 0;
        ncc_provision_rec_len = 0;
        ncc_next_tx_type = 0;
        ncc_tx_build_flags = 0;
        ui_cardslot_flags.b.lo &= 0xef;
        ncc_queue_reset(table_ack_ring.raw);
    }
    dla_handoff_pending_a = ncc_tx_select();
    task_signal(TASK_NCC_L2, event_grp23.w);
    return 0;
}

uint8_t ncc_tx_record_build(void)
{
    uint8_t more;
    uint8_t scratch;
    struct ncc_rec_dsc *d;
    uint16_t sig;

    more = 1;
    scratch = 0;
    if (ncc_msg_record_flag_buf[0]) {
        ncc_status_flags_merge(&ncc_msg_record_flag_buf[0]);
        ncc_msg_record_flag_buf[0] = 0;
    }
    if (ncc_session_tx_flag) {
        error_counters_clear(1);
        ncc_session_tx_flag = 0;
    }
    if (dla_handoff_pending_a != 0 && dla_handoff_pending_a <= 0x9b) {
        d = tbl_entry_find_by_key(dla_handoff_pending_a);
        if (d->src != 0 && (d->cls & 0x7f) == 2) {
            msg_record_append((uint8_t *)d, d->src);
            if (d->cls & 0x80) {
                more |= 2;
                if (!ring_rec_write_with_header(&cdr_list_ring.f))
                    ring_rec_write_with_header(&cdr_list_ring.f);
                if (dla_handoff_pending_a == 0x3f)
                    ncc_tx_build_flags |= 2;
                else
                    ncc_tx_build_flags |= 1;
            }
            dla_handoff_pending_a = 0xfc;
            return more;
        }
    }
    switch (dla_handoff_pending_a) {
    case 0xfc:
        if (ncc_next_tx_type) {
            dla_handoff_pending_a = ncc_next_tx_type;
            ncc_next_tx_type = 0;
            if (dla_handoff_pending_a == 0xfd) {
                dla_handoff_pending_a = 0xfe;
                sig = 0x400;
            } else {
                sig = 0x1000;
            }
            task_signal(TASK_NCC_L2, sig);
        }
        more = 0;
        break;
    case 0x2a:
    case 0x2c:
        if (ncc_provision_flags & 1)
            ncc_tx_slot_sel |= 0x80;
        msg_record_append((uint8_t *)d, &ncc_call_reason_code_copy);
        ncc_tx_slot_sel &= 0x7f;
        msg_record_append((uint8_t *)tbl_entry_find_by_key(0x0a), (ncc_input_status_rec.raw + 0));
        msg_record_append((uint8_t *)tbl_entry_find_by_key(0x3c), (ncc_record_b40a_base.raw + 0));
        dla_handoff_pending_a = 0xfc;
        break;
    case 0x0e:
        while (!ncc_queue_slot_alloc((struct ncc_queue_desc *)table_ack_ring.raw)) {
            ncc_queue_slot_ack_pop((struct ncc_queue_desc *)table_ack_ring.raw);
            scratch = 1;
        }
        if (scratch == 0)
            more = 0;
        dla_handoff_pending_a = 0xfc;
        break;
    case 7:
        while (!ncc_queue_slot_alloc((struct ncc_queue_desc *)ncc_alarm_queue.raw))
            ;
        msg_record_append((uint8_t *)tbl_entry_find_by_key(0x0a), (ncc_input_status_rec.raw + 0));
        msg_record_append((uint8_t *)tbl_entry_find_by_key(0x3c), (ncc_record_b40a_base.raw + 0));
        if (!(ncc_provision_flags & 1))
            msg_record_append((uint8_t *)tbl_entry_find_by_key(0x26), &provision_table_checksum.provision_table_data);
        msg_record_append((uint8_t *)tbl_entry_find_by_key(0x0d), &ncc_record_b9c8_base);
        dla_handoff_pending_a = 0xfc;
        break;
    case 6:
        while (!ncc_queue_slot_alloc((struct ncc_queue_desc *)&ncc_maint_queue.f))
            ;
        msg_record_append((uint8_t *)tbl_entry_find_by_key(0x0a), (ncc_input_status_rec.raw + 0));
        msg_record_append((uint8_t *)tbl_entry_find_by_key(0x3c), (ncc_record_b40a_base.raw + 0));
        msg_record_append((uint8_t *)tbl_entry_find_by_key(0x0d), &ncc_record_b9c8_base);
        dla_handoff_pending_a = 0xfc;
        break;
    case 0x35:
        while ((scratch = ring_rec_write_with_header(&cdr_list_ring.f)) == 0)
            ;
        if (scratch == 1)
            break;
        dla_handoff_pending_a = 0x0a;
    case 0x0a:
        if ((uint16_t)ncc_data_frame_buf.ncc_tx_len > 0xf4)
            break;
        if (!(ncc_cdr_pending_bits & 1) && !(ncc_cdr_pending_bits & 2))
            msg_record_append((uint8_t *)tbl_entry_find_by_key(0x0a), (ncc_input_status_rec.raw + 0));
        dla_handoff_pending_a = 0x3c;
    case 0x3c:
        if ((uint16_t)ncc_data_frame_buf.ncc_tx_len > 0xe3)
            break;
        msg_record_append((uint8_t *)tbl_entry_find_by_key(0x3c), (ncc_record_b40a_base.raw + 0));
        dla_handoff_pending_a = 0x26;
    case 0x26:
        if ((uint16_t)ncc_data_frame_buf.ncc_tx_len > 0xc6)
            break;
        if ((ncc_cdr_pending_bits & 1) || (ncc_cdr_pending_bits & 2)) {
            ncc_cdr_pending_bits &= 0xfc;
        } else if (!(ncc_provision_flags & 1)) {
            msg_record_append((uint8_t *)tbl_entry_find_by_key(0x26), &provision_table_checksum.provision_table_data);
            prov_checksum_shadow.l = provision_table_checksum.ram_86b2.l;
        }
        dla_handoff_pending_a = 0x38;
        ncc_tx_record_loop_counter = 0;
    case 0x38:
        while (ncc_tx_record_loop_counter--)
            ring_record_validate_read((struct ring *)ring_rec_pending_class38);
        ncc_tx_record_loop_counter = 0;
        while ((scratch = ring_rec_write_with_header((struct ring *)ring_rec_pending_class38)) == 0)
            ncc_tx_record_loop_counter++;
        if (scratch == 1)
            break;
        if (ncc_data_frame_buf.ncc_tx_len > 0xfe)
            break;
        if (ncc_tx_record_loop_counter != 0)
            break;
        dla_handoff_pending_a = 0x47;
    case 0x47:
        while (ncc_tx_record_loop_counter != 0) {
            ring_record_validate_read((struct ring *)ring_rec_index_image);
            ncc_tx_record_loop_counter--;
        }
        if ((scratch = ring_rec_write_with_header((struct ring *)ring_rec_index_image)) == 1 && ncc_ring_record_index == 0)
            ncc_tx_record_loop_counter++;
        if (scratch == 1)
            break;
        if (ncc_data_frame_buf.ncc_tx_len > 0xfe)
            break;
        if (ncc_tx_record_loop_counter != 0)
            break;
        dla_handoff_pending_a = 0x25;
    case 0x25:
    case 0xfb:
        while (ncc_tx_record_loop_counter--)
            ring_record_validate_read((struct ring *)ring_rec_pending_class25);
        if (dla_handoff_pending_a == 0xfb) {
            dla_handoff_pending_a = 0xfc;
            more = 0;
            break;
        }
        ncc_tx_record_loop_counter = 0;
        while ((scratch = ring_rec_write_with_header((struct ring *)ring_rec_pending_class25)) == 0)
            ncc_tx_record_loop_counter++;
        if (scratch == 1)
            break;
        if (ncc_data_frame_buf.ncc_tx_len > 0xfe)
            break;
        msg_record_append((uint8_t *)tbl_entry_find_by_key(0x0d), &ncc_record_b9c8_base);
        dla_handoff_pending_a = 0xfb;
        break;
    case 0xfe:
    case 0xff:
        more = 0;
        break;
    default:
        dla_handoff_pending_a = 0xff;
        task_signal_grp(TASK_NCC_L2, 0x20);
        more = 0;
        break;
    }
    if (more == 0)
        task_set_flags(TASK_NCC_SESSION, 1, ncc_session_timeout_ticks);
    else
        task_clear_flags(TASK_NCC_SESSION, 1);
    return more;
}

/* provision_table_write: a provision routine between ncc routines -- the ROM places it here (link order kept) */

void provision_table_write(struct ncc_rec_hdr *rec, uint16_t a, uint16_t b, uint16_t c, uint32_t d)
{
    struct ncc_qslot *slot;
    uint16_t m;
    uint8_t n;
    uint8_t ok;

    if (dla_handoff_pending_a == 0xff)
        return;
    if (ncc_provision_rec_len == 0)
        ncc_provision_rec_len = rec->len;
    if (ncc_provision_rec_len != 0)
        far_copy_by_opcode_class(rec, a, b, c);
    switch (rec->type) {
    case 0x47:
    case 0x48:
    case 0x49:
    case 0x4a:
        if (ncc_provision_rec_len != 0)
            break;
        if (opcode_buf_read_dispatch(rec, 0))
            error_report(0xd97);
        if ((slot = (struct ncc_qslot *)ncc_queue_find_free_slot((struct ncc_queue_desc *)table_ack_ring.raw))) {
            slot->d[1] = rec->id;
            ncc_queue_slot_finalize((struct ncc_queue_desc *)table_ack_ring.raw, slot, 0);
            if (dla_handoff_pending_a != 0xff && dla_handoff_pending_a != 0xfe) {
                task_signal(TASK_NCC_L2, 0x1000);
                dla_handoff_pending_a = 0x0e;
            }
        }
        switch (rec->id) {
        case 0x15:
            ok = config_block_rw(craft_tel_number_rec.raw, 0x24, 5);
            ok &= config_block_rw(craft_ncc_num1_head, 4, 6);
            ok &= config_block_rw(craft_ncc_num1_tail, 0x86, 4);
            ok &= config_block_rw(craft_ncc_num2_head, 0xa, 6);
            ok &= config_block_rw(craft_ncc_num2_tail, 0x8a, 4);
            if (ok != 1)
                term_fault_word_b.b.craft_change_flags |= 0x800;
            ncc_busy_flag_970b = 0;
            ncc_call_event_counter = 0;
            ncc_tx_suppress_flag = 0;
            boot_state_tab_master.ev_latched.ncc_call_status_flags_b4db &= 0xf7;
            ncc_call_status_flags_b4c5 &= 0xf7;
            boot_state_tab_copy_b.ev_pend_c.ncc_call_status_flags_b4ba |= 8;
            ncc_call_idle_counter_b = 0;
            if (!(terminal_status & 0x40))
                modreg_init_all(2);
            break;
        case 0x1a:
            ok = config_block_rw(&menu_gate_cfg_block_cmd, 2, 1);
            if (config_sel_aabd_validate() != 0 || config_image.sig2 != 0x1f2e) {
                if (config_sel_aabd_validate()) {
                    config_image.sel_count = config_sel_aabd;
                    config_image.config_sel_lo_byte = config_sel_byte_lo_aabb;
                    config_image.config_sel_hi_byte = config_sel_byte_hi_aabc;
                } else {
                    config_image.sel_count = 1;
                    config_image.config_sel_lo_byte = 1;
                }
                ok &= config_block_rw(&config_image.sel_count, 3, 1);
                ok &= config_block_rw(&config_image.config_sel_lo_byte, 0x7c, 1);
                ok &= config_block_rw(&config_image.config_sel_hi_byte, 0x75, 1);
                if (config_image.sig2 == 0x1f2e)
                    config_sel_table_rebuild();
            }
            if (ok != 1)
                term_fault_word_b.b.craft_change_flags |= 0x800;
            provision_param_9879 = ledger_aaca.b.lo;
            tone_param_9878 = ledger_aaca.v1.ledger_aacb.b.lo;
            /* 2.12: re-sync the aux-device stage and the window-57 peripheral state with the new options */
            if (periph_txq_option_flags & 1) {
                call_end_keep_acct_flag = 0;
                call_aux_stage = 0;
                call_aux_stage_flags = 0;
                call_aux_stage_abort(1);
            } else
                aux_dev_session_stop();
            if (periph_txq_option_flags & 0x20) {
                if (!(dla_handoff_flags & 0x15) && !ram_u8_9804 && !(ui_cardslot_flags.b.lo & 8)
                    && (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20))
                    idle_notice_start();
            } else
                idle_notice_stop();
        case 0x5c:
            periph_rx_frame_handle(1);
            break;
        case 0x37:
            periph_rx_frame_handle(1);
            break;
        case 0x1f:
            ok = config_block_rw(&dial_select_flags, 0x17, 1);
            ok &= config_block_rw(dial_prefix_a_packed, 0x1a, 8);
            ok &= config_block_rw(dial_prefix_c_packed, 0x80, 0xc);
            if (ok != 1)
                term_fault_word_b.b.craft_change_flags |= 0x800;
            break;
        case 0x21:
            ui_cardslot_flags.b.lo |= 0x40;
            if (!config_block_rw(&ncc_speed_flag, 0x10, 1))
                term_fault_word_b.b.craft_change_flags |= 0x800;
            break;
        case 0x87:
            index_image_rebuild_seal();
            break;
        case 0x22:
            route_entry_pool.f.provision_cleared_a82f = 0;
            call_stats_sched_refresh();
            break;
        case 0x20:
            route_entry_pool.f.provision_cleared_a857 = 0;
            config_blk_flush_if_stale();
            break;
        case 0x23:
            route_entry_pool.f.nvram_time_window_a815 = 0;
            startup_alarm_tmr_rearm();
            nvram_time_window_adjust(1);
            break;
        case 0x32:
            if (config_image.sig2 == 0x1f2e)
                coin_enable_table_send_next(1);
            if (ncc_provision_flags & 2) {
                provision_table_checksum.provision_rate_scaled_pct = (uint16_t)((int32_t)provision_table_checksum.provision_rate_base * provision_percent_a577 / 100);
                provision_table_checksum.sum8 = sum8_buf((RA_provision_table_checksum + 1), 0x3b);
                ncc_provision_flags &= 0xfd;
            }
            break;
        case 0x3a:
            timer20_window_arm_wrapper();
            break;
        case 0x48:
            break;
        case 0x5d:
            scard_des_key_cache_clear();
            break;
        case 0x5e:
            ncc_table5e_code_download();
            break;
        }
        opcode_flag_byte_set(rec, 0x80);
        break;
    case 0x10:
        rtc_datetime_to_epoch(ncc_req10_timestamp, (uint32_t *)&timer_now);
        timer_slot_start(TASK_DLA, 0x10, 0x10, RA_timer_now, 0, 0);
        ncc_dla_state_flags.b.lo |= 0x80;
        break;
    case 0x11:
        if (ui_cardslot_flags.b.lo & 8)
            break;
        m = 0x100;
        if ((n = ncc_call_reason_code_copy - 0x28) != 0)
            m <<= n;
        craft_status_bytes.raw[n] &= 0xfe;
        ncc_dla_state_flags.b.lo |= 0x10;
        craft_status_bytes.raw[n] |= 0x80;
        rtc_field_to_epoch_0(ncc_req11_timestamp, (uint32_t *)&timer_now);
        timer_slot_start(TASK_UPTIME, m, 8, RA_timer_now, 0, 0);
        break;
    case 0x0c:
        provision_table_value_b543 = d;
        rtc_time_sync_apply((RA_call_record_snapshot_buf + 17), &provision_table_value_b543);
        cdr_summary_tmr_select();
        break;
    case 6:
        ui_cardslot_flags.b.lo |= 0x10;
        break;
    case 5:
        ncc_tx_next_type_select();
        break;
    case 0x0b:
        task_signal(TASK_NCC_L2, 0x1000);
        dla_handoff_pending_a = 0x35;
        break;
    case 0x12:
        task_signal(TASK_NCC_L2, 0x1000);
        dla_handoff_pending_a = 0x53;
        break;
    case 0x0d:
        ring_record_validate_read(&cdr_list_ring.f);
        if (ncc_status_flags_b4d9 & 0x10)
            event_flag_clear(0x294, 0);
        break;
    case 0x0e:
        ncc_queue_slot_ack_pop((struct ncc_queue_desc *)ncc_alarm_queue.raw);
        break;
    case 0x0f:
        ncc_queue_slot_ack_pop((struct ncc_queue_desc *)&ncc_maint_queue.f);
        break;
    case 0x14:
        if (ncc_provision_rec_len != 0)
            break;
        prov_checksum_shadow.l = provision_table_checksum.ram_86b2.l;
        ncc_provision_flags &= 0xfe;
        if (ncc_queue_slot_flag80_test(0x32)) {
            provision_table_checksum.provision_rate_scaled_pct = (uint16_t)((int32_t)provision_table_checksum.provision_rate_base * provision_percent_a577 / 100);
            ncc_provision_flags &= 0xfd;
        } else {
            ncc_provision_flags |= 2;
        }
        provision_table_checksum.sum8 = sum8_buf((RA_provision_table_checksum + 1), 0x3b);
        break;
    case 1:
        break;
    }
    task_set_flags(TASK_NCC_SESSION, 1, ncc_session_timeout_ticks);
}

void ncc_tx_next_type_select(void)
{
    if (ui_cardslot_flags.b.lo & 0x10) {
        term_fault_word_b.b.lo &= 0xfd;
        ui_cardslot_flags.b.lo &= 0xef;
        ncc_dla_state_flags.b.craft_call_mode_flags |= (uint16_t)0x80;
        if (provision_flags_sync(2)) {
            if (term_fault_word_b.b.lo & 1)
                event_flag_update(0xd, 1, 0);
            else
                event_flag_update(0xd, 0, 0);
        }
    }
    ncc_next_tx_type = ncc_tx_select();
    if (dla_handoff_pending_a == 0x0e) {
        if (ncc_next_tx_type == 0)
            ncc_next_tx_type = 0xfd;
    } else {
        if (ncc_next_tx_type) {
            dla_handoff_pending_a = ncc_next_tx_type;
            ncc_next_tx_type = 0;
        } else {
            ncc_next_tx_type = 0xfd;
            dla_handoff_pending_a = 0xfc;
        }
        task_signal(TASK_NCC_L2, 0x1000);
    }
}

uint8_t ncc_link_event(uint16_t ev, uint8_t code, uint8_t sub)
{
    uint8_t r;

    r = 0;
    ncc_link_event_flags |= ev;
    switch (ev) {
    case 0x40:
        ncc_diag_inc((uint16_t *)&startup_rec_b2db_buf[84]);
        task_signal(TASK_NCC_L2, 0x400);
        break;
    case 0x20:
    case 0x200:
        r = 4;
        break;
    case 2:
        ncc_link_event_code = code;
        ncc_diag_inc((uint16_t *)&startup_rec_b2db_buf[82]);
        r = 4;
        switch (code) {
        case 5:
            ncc_link_event_flags |= 0x800;
            dla_handoff_pending_a = 0xfe;
            break;
        case 8:
            ncc_link_event_flags |= 0x1000;
            dla_handoff_pending_a = 0xfe;
            break;
        case 9:
            ncc_link_event_flags |= 0x2000;
            dla_handoff_pending_a = 0xfe;
            break;
        case 0x0a:
            ncc_link_event_flags |= 0x4000;
            dla_handoff_pending_a = 0xfe;
            break;
        default:
            if (sub != 3)
                r = 0;
            else
                ncc_link_event_flags |= 0x400;
            break;
        }
        if (dla_handoff_pending_a != 0xff)
            break;
    case 1:
    case 0x10:
    case 0x80:
    case 0x100:
    case 0x8000:
        ncc_session_reset();
        line_call_state_update(ncc_link_event_flags, ncc_link_event_code);
        dla_session_end_arm();
        break;
    }
    return r;
}

void ncc_session_reset(void)
{
    dla_handoff_pending_a = 0;
    task_clear_flags_lo4_all(TASK_NCC_SESSION);
    task_evt_clear_locked(TASK_NCC_SESSION);
    ncc_l2_reset();
}

uint8_t ncc_queue_slot_alloc(struct ncc_queue_desc *q)
{
    uint8_t found = 0;
    uint8_t *slot;
    uint16_t need;

    if (q->occupied_cpy == 0 || q->err != 0)
        return 2;
    need = q->stride - 3;
    if ((uint16_t)ncc_data_frame_buf.ncc_tx_len + need > 0xff)
        return 1;
    slot = q->wr;
    if (*slot != 0x80) {
        slot = q->base;
        while (slot < q->end) {
            if (*slot == 0x80) {
                found = 1;
                break;
            }
            slot += q->stride;
        }
        if (!found) {
            q->err = 1;
            return 2;
        }
    }
    if (q == (struct ncc_queue_desc *)table_ack_ring.raw)
        q->rd = slot;
    ((struct ncc_qslot *)slot)->state = 0x81;
    q->occupied_cpy--;
    if (!(ncc_tx_gate_enable_cfg != 0 && ncc_tx_suppress_flag == 0 && (dla_handoff_pending_a == 0x25 || dla_handoff_pending_a == 0xfb))) {
        q->inflight++;
        msg_record_append(q->rec_desc, slot + 3);
    }
    if (*slot == 0x81) {
        slot += q->stride;
        if (slot == q->end)
            slot = q->base;
        q->wr = slot;
    }
    return 0;
}

void ncc_queue_slot_ack_pop(struct ncc_queue_desc *q)
{
    uint8_t found = 0;
    uint8_t *slot;

    if (q->occupied == 0 || q->err != 0)
        return;
    slot = q->rd;
    if (!ncc_queue_slot_matches((struct ncc_qslot *)slot, q->id)) {
        slot = q->base;
        while (slot < q->end) {
            if (ncc_queue_slot_matches((struct ncc_qslot *)slot, q->id)) {
                found = 1;
                break;
            }
            slot += q->stride;
        }
        if (!found) {
            q->err = 1;
            return;
        }
    }
    ((struct ncc_qslot *)slot)->state = 0;
    q->occupied--;
    q->inflight--;
    slot += q->stride;
    if (slot == q->end)
        slot = q->base;
    q->rd = slot;
}

uint8_t ncc_queue_slot_matches(struct ncc_qslot *s, uint8_t mode)
{
    struct ncc_qslot *slot;
    uint8_t r;

    slot = s;
    if (slot->state != 0x81)
        return 0;
    if (mode == 0)
        r = (*(uint16_t *)&slot->d[0x1f] == ncc_queue_slot_match_word2);
    else if (mode == 3)
        r = (slot->d[7] == ncc_queue_slot_match_byte);
    else if (mode == 4)
        r = (*(uint16_t *)&slot->d[1] == ncc_queue_slot_match_word);
    else
        r = 1;
    return r;
}

uint8_t *ncc_queue_find_free_slot(struct ncc_queue_desc *q)
{
    uint8_t *found = 0;
    uint8_t *p;

    if (q->occupied != q->capacity) {
        p = q->cur10;
        if (*p == 0) {
            found = p;
        } else {
            p = q->base;
            while (p < q->end) {
                if (*p == 0) {
                    found = q->cur10 = p;
                    break;
                }
                p += q->stride;
            }
            if (found == 0)
                q->err = 1;
        }
    }
    return found;
}

void ncc_queue_slot_finalize(struct ncc_queue_desc *q, struct ncc_qslot *s, uint16_t *clr)
{
    struct ncc_qslot *slot;

    if ((slot = s) == 0)
        error_report(0x1c28);

    if (q != (struct ncc_queue_desc *)cdr_list_ring.raw)
        slot->d[0] = ((struct ncc_rd *)q->rec_desc)->b;

    if (q != (struct ncc_queue_desc *)table_ack_ring.raw) {
        if (ncc_queue_slot_crc(q, (uint8_t *)slot) != 0)
            error_report(0x0d97);
    }

    q->occupied++;
    q->occupied_cpy++;
    sched_locked_store8_clear_u16((uint8_t *)slot, 0x80, clr);

    q->cur10 += q->stride;
    if (q->cur10 == q->end)
        q->cur10 = q->base;
}

uint8_t ncc_queue_slot_crc(struct ncc_queue_desc *q, uint8_t *slot)
{
    uint8_t *p = slot;
    return crc16_table_calc(q->stride - 3, p + 3, p + 1);
}

void ncc_queue_reset(struct NccQueue *q)
{
    uint8_t *s;
    q->unacked = 0;                              /* The ROM zeroes +0xa..+0xd bytewise */
    q->free_slots = 0;                           /* NB: free count left 0 -- refilled by init */
    q->wr = q->base;
    q->cur10 = q->base;
    q->rd = q->base;
    q->err = 0;
    for (s = q->base; s < q->end; s += q->stride)
        *s = 0;
}

void ncc_queue_rebuild_pointers(struct ncc_queue_desc *q)
{
    uint8_t *p;

    if (q->err != 0 || q->inflight != 0) {
        q->occupied = 0;
        q->wr = 0;
        q->cur10 = 0;
        for (p = q->base; p < q->end; p += q->stride) {
            if (*p & 0x80) {
                q->occupied++;
                *p = 0x80;
                if (q->wr == 0)
                    q->wr = p;
            } else {
                if (q->cur10 == 0 && q->wr != 0)
                    q->cur10 = p;
            }
        }
        if (q->wr == 0)
            q->wr = q->base;
        if (q->cur10 == 0)
            q->cur10 = q->base;
        q->occupied_cpy = q->occupied;
        q->rd = q->wr;
        q->err = 0;
        q->inflight = 0;
    }
}

uint8_t ncc_queue_pending(struct ncc_queue_desc *q, uint8_t flags)
{
    uint8_t r = 0;
    uint16_t mask = 0;

    if (q->err == 0 && q->occupied != 0) {
        if (flags & 1) {
            r = (q->occupied_cpy != 0);
        } else {
            if (q == (struct ncc_queue_desc *)ncc_alarm_queue.raw) {
                if (!(ncc_dla_state_flags.b.lo & 0x20))
                    mask = 0x800;
            } else if (q == (struct ncc_queue_desc *)ncc_maint_queue.raw) {
                if (!(ncc_dla_state_flags.b.lo & 0x40))
                    mask = 0x40;
            } else {
                r = 1;
            }
            if (mask != 0) {
                if (flags & 2)
                    task_signal(TASK_DLA, mask);
                r = 1;
            }
        }
    }
    return r;
}

uint16_t seq_counter_next_nonzero(void)
{
    if (++cdr_seq_counter == 0) cdr_seq_counter = 1;
    return cdr_seq_counter;
}

void read_b2a3_b2a4_pair_delay(uint8_t *p)
{
    p[0] = craft_tel_number_rec.raw[0] >> 4;
    p[1] = craft_tel_number_rec.raw[0] & 0x0f;
    p[2] = craft_tel_number_rec.f.dl_settings_byte_b2a4 >> 4;
}

void ncc_diag_inc(uint16_t *counter)
{
    if (rec_b2d2_hdr.w != 0) { inc_u16_at(counter, rec_b2d2_hdr.w); }
}

void sched_timer_snapshot_setup(uint16_t *p, uint16_t delta)
{
    if (call_stats_record_ptr.w != 0) {
        timer_now.l = 0;
        timer_now.w.lo = (uint16_t)(*p + delta);
        sched_locked_snapshot2(p, call_stats_record_ptr.w);
    }
}

void dl_schedule_timer_arm(void)
{
    int32_t b, a;

    a = dl_schedule_timer_arg.l;
    if (config_hook_count) {
        rtc_field_to_epoch_5(dl_settings_block.rearm_delay, &b);
        b = b + a;
    } else {
        rtc_datetime_to_epoch(dl_settings_block.sched_base_time, &b);
    }
    if (a < b) {
        display_write_line_20_chars(0, (uint8_t *)str_set_timer_for_dl);
        timer_slot_start(TASK_DLA, 2, 0, (uint32_t *)&b, 0, 0);
    } else
        dl_timer_cancel_reset();
}

/* ncc_table5e_code_download: a ncc routine between dl routines -- the ROM places it here (link order kept) */

void ncc_table5e_code_download(void)
{
    dl_timer_cancel_reset();
    dl_request_block_build();
    if (dl_settings_block.sched_flags & 1) {
        hook_count_flags_b9c7 |= 5;
        dl_schedule_timer_arm();
    }
}

void dl_timer_cancel_reset(void)
{
    display_write_line_20_chars(0, (uint8_t *)str_delete_all_dl_timers);
    hook_count_flags_b9c7 = 0;
    timer_cancel(TASK_DLA, 2, 0xc000);
    task_clear_flags(TASK_DLA, 3);
    task_clear_flags4_locked(TASK_DLA, 2);
    config_hook_count = 0;
    dl_block_check = crc16_calc_buf_bank51(dl_status_block, 0x7f);
}
