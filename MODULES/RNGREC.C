/* RNGREC.C -- Ring record write/read/validate/commit/flush.
 * 20 C function(s), 1 assembly routine(s).
 */

#include "TYPES.H"
#include "BUFPOOL.H"
#include "NCCRING.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "NCCFRAME.H"
#include "CDRRECT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CALL.H"
#include "CARD.H"
#include "NVSTORE.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

#include "ERRCTR.H"
#include "KIPC.H"
#include "KTIME.H"
#include "NCCSESS.H"
#include "OPCBUF.H"
#include "PERLINK.H"
#include "PERMSG.H"
#include "PRVTAB.H"
#include "RNGREC.H"

#include <STRING.H>

/* prototypes from HWBOOT.H, PERTXQ.H, TBLCOPY.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void dma_block_copy_farmem(uint32_t dst, uint32_t src, uint32_t len);
extern void table_far_copy_dma_setup(uint32_t dst, uint32_t len);
extern uint8_t *tbl_entry_find_by_key(uint8_t k);

#define REPLY_COPY_B1(req) _asm(_HL = ((req) + 1), "\tex\tde,hl", "\tld\thl,(_card_op_reply_buf)", "\tld\ta,(de)", "\tld\t(hl),a")

#define Q_P1P2(req)  (*(uint16_t *)((req) + 5 + 1 + 1))

/* ---- functions this module calls ---- */
extern uint8_t get_install_mode(void);
extern void periph_txq_put_char(uint16_t ch);
extern uint16_t swap_byte_pair(uint16_t v);   /* declaration-only: forces the ROM far-call stub (ORDER group) */

/* ---- functions defined in this module ---- */
uint16_t ring_poll_pending_flush(struct ring *r);
void ring_commit_slot(struct ring *r, uint16_t slot);
void ring_reset_desc_state(struct ring *r);
uint8_t ring_rec_write_with_header(struct ring *r);
void ring_record_header_write(const void *hdr_, uint16_t rec);
uint8_t ring_record_validate_read(struct ring *r);
uint8_t ring_record_read(uint16_t slot, uint8_t type);
uint8_t ring_audit_slot_range(struct ring *r, uint8_t type, int16_t start, int16_t count);
void ring_rec_addr_calc_copy(struct ring *r);
void ring_index_table_update(uint16_t rec);
void ring_entry_rec_tail_write(uint8_t *p, uint8_t idx, uint8_t wr);
void ring_entry_guard_write(uint8_t *p, uint8_t wr);
void ring_entry_rec_tbl_write(uint8_t *p, uint8_t idx, uint8_t wr);
uint8_t ring_append_record(uint8_t x, void *ring, uint16_t src, uint16_t len);
void ring_post_pend_c38_idx_img(uint8_t x);
void ring_post_pending_class25(uint8_t x);
uint8_t ring_header_init(uint8_t mode);
void index_image_rebuild_seal(void);
void ring_rec_commit_and_notify(uint16_t entry, const uint8_t *rec, uint8_t flag);
void periph_empty_stub_e(void);

uint16_t ring_poll_pending_flush(struct ring *r)
{
    extern void dma_block_copy_farmem(uint32_t, uint32_t, uint32_t);
    uint16_t pos, found = 0;
    uint8_t  m;

    if (r->stored.u != r->capacity.u) {
        pos = r->alloc_pos;
        dma_block_copy_farmem((uint32_t)(uint16_t)&m + phys_ram_base, (uint32_t)pos + phys_ring_base, 1L);
        if (m == SLOT_FREE) {
            found = pos;                            /* the cached position is still free */
        } else {
            for (pos = r->base; pos < r->end; pos = r->stride + pos) {
                dma_block_copy_farmem((uint32_t)(uint16_t)&m + phys_ram_base, (uint32_t)pos + phys_ring_base, 1L);
                if (m == SLOT_FREE) {
                    r->alloc_pos = pos;
                    found = pos;
                    break;
                }
            }
            if (found == 0)
                r->err = 1;                         /* counts say there is room, the slots say there is not */
        }
    }
    return found;
}

void ring_commit_slot(struct ring *r, uint16_t slot)   /* 5168 */
{
    uint16_t s;
    uint8_t v;
    uint8_t marker;
    uint16_t len;
    uint16_t res;
    s = slot;
    if (!s) {
        error_report(0x1c28);
    } else {
        if (r != &cdr_list_ring.f) {
            v = *(uint8_t *)r->hdr;
            dma_block_copy_farmem((uint32_t)(s + 1 + 1 + 1) + phys_ring_base, (uint32_t)(uintptr_t)&v + phys_ram_base, 1L);
        }
        if (r != &table_ack_ring.f) {
            len = r->stride - 3;
            res = crc16_region_dma_chunked(len, s + 1 + 1 + 1, s + 1, 1, 3);
            if (res)
                error_report(0x0d97);
        }
        marker = 0x80;
        dma_block_copy_farmem((uint32_t)s + phys_ring_base, (uint32_t)(uintptr_t)&marker + phys_ram_base, 1L);
        r->stored.u++;
        r->unsent++;
        (*(uint8_t **)&r->alloc_pos) += r->stride;
        if (*(uint8_t **)&r->alloc_pos == (uint8_t *)r->end)
            r->alloc_pos = r->base;
    }
}

void ring_reset_desc_state(struct ring *r)   /* 5330 */
{
    uint16_t pos;
    uint8_t marker;
    if (r->err == 0 && r->unacked == 0)
        return;
    r->stored.u = 0;
    r->send_pos = 0;
    r->alloc_pos = 0;
    pos = r->base;
    while (pos < r->end) {
        dma_block_copy_farmem((uint32_t)(uintptr_t)&marker + phys_ram_base, (uint32_t)pos + phys_ring_base, 1L);
        if (marker & 0x80) {
            r->stored.u++;
            marker = 0x80;
            dma_block_copy_farmem((uint32_t)pos + phys_ring_base, (uint32_t)(uintptr_t)&marker + phys_ram_base, 1L);
            if (r->send_pos == 0)
                r->send_pos = pos;
        } else {
            if (r->alloc_pos == 0 && r->send_pos != 0)
                r->alloc_pos = pos;
        }
        pos = r->stride + pos;
    }
    if (r->send_pos == 0)
        r->send_pos = r->base;
    if (r->alloc_pos == 0)
        r->alloc_pos = r->base;
    r->unsent = r->stored.u;
    r->ack_pos.w = r->send_pos;
    r->err = 0;
    r->unacked = 0;
}

uint8_t ring_rec_write_with_header(struct ring *r)
{
    uint16_t pos;
    uint8_t  found = 0;
    uint16_t size;
    uint8_t  m;

    if (r->unsent == 0 || r->err != 0)
        return 2;

    if (r->type == RING_T_INDEX)
        size = 0xf4;
    else
        size = r->stride - 3;
    if ((uint16_t)ncc_data_frame_buf.ncc_tx_len + size > 0xff)
        return 1;                                   /* does not fit in this frame */

    pos = r->send_pos;
    dma_block_copy_farmem((uint32_t)(uint16_t)&m + phys_ram_base, (uint32_t)pos + phys_ring_base, 1L);
    if (m != SLOT_COMMITTED) {
        for (pos = r->base; pos < r->end; pos = r->stride + pos) {
            dma_block_copy_farmem((uint32_t)(uint16_t)&m + phys_ram_base, (uint32_t)pos + phys_ring_base, 1L);
            if (m == SLOT_COMMITTED) { found = 1; break; }
        }
        if (!found) {
            r->err = 1;
            return 2;
        }
    }

    if (r == &table_ack_ring.f)
        r->ack_pos.w = pos;                           /* [inferred role] */

    if (r->type != RING_T_INDEX) {
        m = SLOT_SENT;
        dma_block_copy_farmem((uint32_t)pos + phys_ring_base, (uint32_t)(uint16_t)&m + phys_ram_base, 1L);
        r->unsent--;
    }

    if (!(ncc_tx_gate_enable_cfg != 0 && ncc_tx_suppress_flag == 0 && (dla_handoff_pending_a == 0x25 || dla_handoff_pending_a == 0xfb))) {
        if (r->type == RING_T_INDEX) {
            ring_index_table_update(pos + 3);
            if (ncc_ring_record_index == 0) {
                m = SLOT_SENT;
        dma_block_copy_farmem((uint32_t)pos + phys_ring_base, (uint32_t)(uint16_t)&m + phys_ram_base, 1L);
                r->unsent--;
                r->unacked++;
            }
        } else {
            r->unacked++;
            ring_record_header_write((const void *)(uintptr_t)r->hdr, pos + 3);
        }
    }

    dma_block_copy_farmem((uint32_t)(uint16_t)&m + phys_ram_base, (uint32_t)pos + phys_ring_base, 1L);
    if (m == SLOT_SENT) {
        pos = r->stride + pos;
        if (r->end == pos)
            pos = r->base;
        r->send_pos = pos;
    }
    if (r->type == RING_T_INDEX)
        return 1;
    return 0;
}

void ring_record_header_write(const void *hdr_, uint16_t rec)   /* 591d */
{
#define rhw_hdr ((const struct w72_hdr *)hdr_)
    uint8_t len;
    uint8_t type;
    len = rhw_hdr->len;
    if (rhw_hdr->tag != 0x35) {
        type = rhw_hdr->tag;
        dma_block_copy_farmem((uint32_t)rec + phys_ring_base, (uint32_t)(uintptr_t)&type + phys_ram_base, 1L);
    }
    dma_block_copy_farmem((uint32_t)msg_record_buf_ptr.w + phys_ram_base, (uint32_t)rec + phys_ring_base, (uint32_t)len);
    dma_block_copy_farmem((uint32_t)(uintptr_t)&type + phys_ram_base, (uint32_t)rec + phys_ring_base, 1L);
    if (type == 0x0a) {
        memcpy((void *)((uint16_t)ncc_input_status_rec.f.ncc_record_field_1 - (uint16_t)ncc_input_status_rec.raw + msg_record_buf_ptr.w), msg_record_bytes_a0c6, 5);
        memcpy(ncc_msg_record_flag_buf, (void *)msg_record_buf_ptr.w, len);
    }
    if (type == 0x3c)
        *(uint8_t *)((uint16_t)ncc_record_b40a_base.f.ncc_record_end_marker - (uint16_t)ncc_record_b40a_base.raw + msg_record_buf_ptr.w) = get_install_mode();
    if (type == 0x33)
        ncc_dla_state_flags.b.lo &= 0xfb;
    msg_record_buf_ptr.w += len;
    ncc_data_frame_buf.ncc_tx_len += len;
}

uint8_t ring_record_validate_read(struct ring *r)
{
    uint8_t  found = 0;
    uint16_t pos;
    uint8_t  m;

    if (r->stored.u != 0 && r->err == 0) {
        pos = r->ack_pos.w;
        if (ring_record_read(pos, r->type) == 0) {
            for (pos = r->base; pos < r->end; pos = r->stride + pos) {
                if (ring_record_read(pos, r->type) != 0) { found = 1; break; }
            }
            if (found == 0) {
                r->err = 1;
                return;
            }
        }
        m = 0;
        dma_block_copy_farmem((uint32_t)pos + phys_ring_base, (uint32_t)(uint16_t)&m + phys_ram_base, 1L);
        r->stored.u--;
        r->unacked--;
        pos = r->stride + pos;
        if (r->end == pos)
            pos = r->base;
        r->ack_pos.w = pos;
    }
}

uint8_t ring_record_read(uint16_t slot, uint8_t type)   /* 5c20 */
{
    uint16_t s;
    uint8_t ret;
    uint8_t marker;
    uint8_t v5;
    uint8_t v4;
    uint16_t w;
    s = slot;
    dma_block_copy_farmem((uint32_t)(uintptr_t)&marker + phys_ram_base, (uint32_t)s + phys_ring_base, 1L);
    if (marker != 0x81)
        return 0;
    if (type == 0) {
        dma_block_copy_farmem((uint32_t)(uintptr_t)&w + phys_ram_base, (uint32_t)(s + 1 + 1 + 1 + 0x1f) + phys_ring_base, 2L);
        ret = (w == ncc_queue_slot_match_word2);
    } else if (type == 3) {
        dma_block_copy_farmem((uint32_t)(uintptr_t)&v5 + phys_ram_base, (uint32_t)(s + 1 + 1 + 1 + 7) + phys_ring_base, 1L);
        ret = (v5 == ncc_queue_slot_match_byte);
    } else if (type == 4) {
        dma_block_copy_farmem((uint32_t)(uintptr_t)&v4 + phys_ram_base, (uint32_t)(s + 1 + 1 + 1 + 1) + phys_ring_base, 1L);
        ret = (v4 == ncc_queue_slot_match_word);
    } else
        ret = 1;
    return ret;
}

uint8_t ring_audit_slot_range(struct ring *r, uint8_t type, int16_t start, int16_t count)
{
    uint16_t pos;
    uint8_t rc;
    uint8_t ret;
    uint8_t marker;
    uint16_t crc_calc;
    uint16_t crc_stored;
    int16_t n;

    ret = 1;
    if (start >= r->capacity.s)
        return 0;
    if (count < 0)
        count = r->capacity.s;
    pos = r->base + start * r->stride;
    n = 0;
    while (pos < r->end && n++ < count) {
        dma_block_copy_farmem((uint32_t)(uintptr_t)&marker + phys_ram_base, (uint32_t)pos + phys_ring_base, 1L);
        rc = crc16_region_dma_chunked(r->stride - 3, pos + 3, (uint16_t)(uintptr_t)&crc_calc, 0, 3);
        dma_block_copy_farmem((uint32_t)(uintptr_t)&crc_stored + phys_ram_base, (uint32_t)(pos + 1) + phys_ring_base, 2L);
        if (rc) {
            error_report_gated(0x0d97);
            ret = 0;
            break;
        }
        if (crc_calc != crc_stored || tbl_entry_find_by_key(*(uint8_t *)r->hdr) == 0) {
            table_far_copy_dma_setup((uint32_t)pos + phys_ring_base, (uint32_t)r->stride);
            if (ring_flags.b.lo & 0x20) {
                r->err = 1;
                ring_reset_desc_state(r);
                error_report_gated(audit_ring_err_codes[type]);
            }
        }
        pos = r->stride + pos;
    }
    if (pos >= r->end) {
        r->err = 1;
        ring_reset_desc_state(r);
    }
    return ret;
}

void ring_rec_addr_calc_copy(struct ring *r)
{
    table_far_copy_dma_setup((uint32_t)r->base + phys_ring_base, (uint32_t)(uint16_t)(r->stride * r->capacity.u));
}

void ring_index_table_update(uint16_t rec)   /* 6138 */
{
    uint8_t n;
    uint8_t cnt;
    uint8_t idx;
    uint16_t tp;
    uint8_t *ep;
    uint8_t tag;
    cnt = 0;
    tp = msg_record_buf_ptr.w;
    n = 0x0e;
    dma_block_copy_farmem((uint32_t)tp + phys_ram_base, (uint32_t)rec + phys_ring_base, (uint32_t)n);
    ncc_data_frame_buf.ncc_tx_len += n;
    tp += n;
    n = 0x73;
    ep = (uint8_t *)(rec + 0x0e + (uint16_t)ncc_ring_record_index * 0x73);
    idx = ncc_ring_record_index;
    while (idx < 12) {
        dma_block_copy_farmem((uint32_t)(uintptr_t)&tag + phys_ram_base, (uint32_t)(uint16_t)ep + phys_ring_base, 1L);
        if (tag != 0xfe) {
            dma_block_copy_farmem((uint32_t)tp + phys_ram_base, (uint32_t)(uint16_t)ep + phys_ring_base, (uint32_t)n);
            ncc_data_frame_buf.ncc_tx_len += n;
            tp += n;
            ncc_ring_record_index = idx;
            if (++cnt >= 2)
                break;
        }
        idx++;
        ep += 0x73;
    }
    if (++ncc_ring_record_index >= 12 || idx >= 12)
        ncc_ring_record_index = 0;
    ep = (uint8_t *)tp;
    while (cnt < 2) {
        ncc_data_frame_buf.ncc_tx_len += n;
        ((struct w72_hdr *)ep)->tag = 0xfe;
        cnt++;
        ep += 0x73;
    }
    msg_record_buf_ptr.w = (uint16_t)ep;
}

void ring_entry_rec_tail_write(uint8_t *p, uint8_t idx, uint8_t wr)   /* 6318 */
{
    if (wr)
        dma_block_copy_farmem((uint32_t)((uint16_t)idx * 0x73 + (RA_ring_index_image_far + 15) + 0x69) + phys_ring_base, (uint32_t)(uintptr_t)p + phys_ram_base, 4L);
    else
        dma_block_copy_farmem((uint32_t)(uintptr_t)p + phys_ram_base, (uint32_t)((uint16_t)idx * 0x73 + (RA_ring_index_image_far + 15) + 0x69) + phys_ring_base, 4L);
}

void ring_entry_guard_write(uint8_t *p, uint8_t wr)   /* 63c9 */
{
    if (wr)
        dma_block_copy_farmem((uint32_t)RA_ring_index_image_far + phys_ring_base, (uint32_t)(uintptr_t)p + phys_ram_base, 1L);
    else
        dma_block_copy_farmem((uint32_t)(uintptr_t)p + phys_ram_base, (uint32_t)RA_ring_index_image_far + phys_ring_base, 1L);
}

void ring_entry_rec_tbl_write(uint8_t *p, uint8_t idx, uint8_t wr)
{
    if (wr)
        dma_block_copy_farmem((uint32_t)((uint16_t)idx * 0x73 + (RA_ring_index_image_far + 15)) + phys_ring_base, (uint32_t)(uintptr_t)p + phys_ram_base, 0x73L);
    else
        dma_block_copy_farmem((uint32_t)(uintptr_t)p + phys_ram_base, (uint32_t)((uint16_t)idx * 0x73 + (RA_ring_index_image_far + 15)) + phys_ring_base, 0x73L);
}

uint8_t ring_append_record(uint8_t x, void *ring, uint16_t src, uint16_t len)   /* 64ff */
{
    uint16_t slot;
    uint16_t p;
    uint8_t ret;
    ret = 0;
    p = src;
    if (p) {
        slot = ring_poll_pending_flush((struct ring *)ring);
        if (slot == 0) {
            if (x == 0) {
                task_signal(TASK_DLA, 0x10);
                ret = 1;
            }
            error_report(RA_ring_rec_pending_class38 == (uint16_t)ring ? 0x3038 : 0x3039);
        } else {
            sched_lock();
            if (RA_ring_rec_index_image == (uint16_t)ring) {
                dma_block_copy_farmem((uint32_t)(p + 1 + 7) + phys_ring_base, phys_ram_base + ((unsigned long)RA_rtc_date_time_bytes), 6L);
                dma_block_copy_farmem((uint32_t)(slot + 1 + 1 + 1) + phys_ring_base, (uint32_t)(p + 1) + phys_ring_base, (int32_t)(int16_t)len);
            } else {
                memcpy((void *)(p + 1 + 7), rtc_date_time_bytes.raw, 6);
                dma_block_copy_farmem((uint32_t)(slot + 1 + 1 + 1) + phys_ring_base, (uint32_t)(p + 1) + phys_ram_base, (int32_t)(int16_t)len);
            }
            ring_commit_slot((struct ring *)ring, slot);
            sched_unlock();
        }
    }
    return ret;
}

void ring_post_pend_c38_idx_img(uint8_t x)
{
    uint8_t r;
    r = ring_append_record(x, ring_rec_pending_class38, call_stats_record_ptr.w, 0x51);
    if (r == 0)
        call_stats_record_ptr.w = 0;
    if (index_image_valid) {
        r = ring_append_record(x, ring_rec_index_image, RA_ring_index_image_far, 0x572);
        if (r == 0)
            index_image_valid = 0;
    }
    if (!craft_session_active)
        periph_cmd_arg_dispatch(0x67);
}

void ring_post_pending_class25(uint8_t x)
{
    uint8_t r = ring_append_record(x, ring_rec_pending_class25, rec_b2d2_hdr.w, 0x63);
    if (r == 0)
        rec_b2d2_hdr.w = 0;
}

uint8_t ring_header_init(uint8_t mode)
{
    uint8_t buf[3];                                /* IX-3..IX-1 */

    region_chunk_scan(0x572, (RA_ring_index_image_far + 1), buf, 3);
    dma_block_copy_farmem((uint32_t)(uint16_t)&buf[2] + phys_ram_base, phys_ring_base + ((long)(RA_ring_index_image_far + 1)), 1L);
    dma_block_copy_farmem((uint32_t)(uint16_t)&buf[1] + phys_ram_base, phys_ring_base + ((long)RA_ring_index_image_far), 1L);

    if (mode != 0) {
        if (!(index_image_valid == 1 && buf[2] == 'G' && buf[1] == buf[0]))
            index_image_valid = 0;
    } else if (buf[1] != buf[0]) {
        if ((ring_flags.b.lo & 0x20) != 0) {
            buf[1] = 0;                            /* clear the stamp */
            dma_block_copy_farmem(phys_ring_base + ((long)RA_ring_index_image_far), (uint32_t)(uint16_t)&buf[1] + phys_ram_base, 1L);
            dma_block_copy_farmem((uint32_t)(uint16_t)&buf[1] + phys_ram_base, phys_ring_base + ((long)RA_ring_index_image_far), 1L);  /* verify */
            if (buf[1] != 0)
                error_report_gated(0x0d97);
            else
                error_report_gated((RA_ncc_slots_8124 + 239));
        }
        return 1;
    }
    return 0;
}

/* index_image_rebuild_seal: a index routine between ring routines -- the ROM places it here (link order kept) */

void index_image_rebuild_seal(void)   /* 68a2 */
{
    uint8_t i;
    uint8_t v;
    uint8_t b;
    if (!(ring_flags_a829 & 2))
        return;
    table_far_copy_dma_setup(phys_ring_base + ((unsigned long)RA_ring_index_image_far), 0x573L);
    dma_block_copy_farmem(phys_ring_base + ((unsigned long)(RA_ring_index_image_far + 2)), phys_ram_base + ((unsigned long)RA_rtc_date_time_bytes), 6L);
    v = 0x47;
    dma_block_copy_farmem(phys_ring_base + ((unsigned long)(RA_ring_index_image_far + 1)), (uint32_t)(uintptr_t)&v + phys_ram_base, 1L);
    v = 2;
    dma_block_copy_farmem(phys_ring_base + ((unsigned long)(RA_ring_index_image_far + 14)), (uint32_t)(uintptr_t)&v + phys_ram_base, 1L);
    for (i = 1; i < 12; i++) {
        if (ring_flags_a829 & 0x20) {
            v = 0xfe;
            dma_block_copy_farmem((uint32_t)((uint16_t)i * 0x73 + (RA_ring_index_image_far + 15)) + phys_ring_base, (uint32_t)(uintptr_t)&v + phys_ram_base, 1L);
        } else if (rec33_table.raw[(uint16_t)i * 0x21] != 0) {
            v = rec33_table.raw[(uint16_t)i * 0x21];
            dma_block_copy_farmem((uint32_t)((uint16_t)i * 0x73 + (RA_ring_index_image_far + 15)) + phys_ring_base, (uint32_t)(uintptr_t)&v + phys_ram_base, 1L);
        } else {
            v = 0xfe;
            dma_block_copy_farmem((uint32_t)((uint16_t)i * 0x73 + (RA_ring_index_image_far + 15)) + phys_ring_base, (uint32_t)(uintptr_t)&v + phys_ram_base, 1L);
        }
    }
    if (ring_flags_a829 & 0x20) {
        v = 0xfd;
        dma_block_copy_farmem(phys_ring_base + ((unsigned long)(RA_ring_index_image_far + 15)), (uint32_t)(uintptr_t)&v + phys_ram_base, 1L);
    } else {
        v = 0xff;
        dma_block_copy_farmem(phys_ring_base + (RA_ring_index_image_far + 1280UL), (uint32_t)(uintptr_t)&v + phys_ram_base, 1L);
    }
    region_chunk_scan(0x572, (RA_ring_index_image_far + 1), &b, 3);
    ring_entry_guard_write(&b, 1);
    index_image_valid = 1;
}

void ring_rec_commit_and_notify(uint16_t entry, const uint8_t *rec, uint8_t flag)
{
    /* inline dma_block_copy_farmem (not dma_block_copy_farmem, whose env decl has a 16-bit len): len must push 32-bit */
    dma_block_copy_farmem((uint32_t)(uint16_t)(entry + 3) + phys_ring_base,
                 (uint32_t)(uintptr_t)rec + phys_ram_base, 0x36L);
    ring_commit_slot(&cdr_list_ring.f, entry);

    if (flag == 0 && (ncc_dla_state_flags.b.lo & 2) != 0) {
        ncc_dla_state_flags.b.lo &= (uint8_t)~2;
        sched_timer_snapshot_setup(call_stats_record_buf.f.sched_snapshot_record_buf, pm_902f.w);   /* 440e: sched_snapshot_setup symbol mis-binds to 0x699e */
        periph_txq_put_char(0x35);
    }
    if (cdr_list_ring.f.stored.u == cdr_list_ring.f.capacity.u)
        error_report(0x294);                        /* ring full: assert-style, does not return (2.11 event 0x94) */
}

/* dla_warm_jump (72:7a14) -- hand assembly, ASM\RNGREC.ASI */
#asm
	.cseg
	.include	"ASM\RNGREC.ASI"
#endasm

void periph_empty_stub_e(void) { }
