/* BUFCHAIN.C -- Buffer chain: segment copy, extend, seek, advance, far read/write.
 * Window 42, logical 5000-6122; 16 C function(s).
 */
#include "TYPES.H"
#include "TCB.H"
#include "SLOTTAB.H"
#include "REC33.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "PCHANREC.H"
#include "NCCRING.H"
#include "NCCQUEUE.H"
#include "DESCBLK.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "PMSG.H"
#include "PCHANQ.H"
#include "NVHDR.H"
#include "NCCRECS.H"
#include "NCCPROV.H"
#include "NCCFRAME.H"
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "BLKQUEUE.H"
#include "BUFCHAIN.H"
#include "DSCPOOL.H"
#include "KTIME.H"
#include "TBLCOPY.H"








#ifdef BANK42_SRC_ALIASES







#endif









struct ctx_b42 { uint8_t *p1; uint16_t p2; struct t3_b42 x; struct t3_b42 y; };





/* ---- functions this module calls ---- */
void blkq_push_tail(uint8_t *ctl, uint8_t *tbl, uint8_t none, uint8_t id);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void  desc_slot_table_clear();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void dma_block_copy_farmem(uint32_t dst, uint32_t src, uint32_t len);
extern void event_log_post(uint8_t a, uint8_t b, uint8_t c, const void *d);
extern void * memset();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
uint16_t bufchain_segment_copy_bounded(uint8_t cls, struct chain_desc *d, uint16_t off, int16_t len, uint8_t errbase, uint8_t flag);
uint8_t bufchain_extend_to_length(struct chain_desc *d, uint16_t off, uint16_t len);
void bufchain_seek_cursor(struct chain_desc *d, struct chain_cur *cur, uint16_t off, uint16_t len);
uint16_t bufchain_advance_next_blk(struct chain_cur *cur, uint16_t done, uint16_t total);
void bufchain_note_write_end(struct chain_desc *d, uint16_t off, uint16_t n);
uint8_t bufchain_write_from_farmem(uint8_t cls, uint32_t h, uint16_t off, const void *srcv, uint16_t n);
uint8_t bufchain_read_farmem(uint8_t cls, uint32_t h, uint16_t off, void *dstv, uint16_t n);
uint8_t bufchain_read_to_buf(uint8_t cls, uint32_t h, uint16_t off, uint32_t dst, uint16_t n);
uint8_t bufchain_fill_bytes(uint8_t cls, uint32_t h, uint16_t off, uint8_t val, int16_t len);
void bufchain_cursor_step_bytes(struct chain_curp *cur, uint16_t total, uint16_t n);
uint8_t bufchain_write_stream_ext(uint8_t cls, uint32_t src, uint16_t soff, uint16_t len, uint32_t dst, uint16_t doff);
uint8_t bufchain_read_via_callback(uint8_t cls, uint32_t h, uint16_t off, int16_t len, uint16_t ctx, uint8_t (*fn)(uint16_t, uint8_t *, uint16_t));
uint8_t bufchain_write_seq(uint8_t cls, uint32_t h, const void *src, uint16_t n);
uint8_t bufchain_read_seq(uint8_t cls, uint32_t h, void *dst, uint16_t n);
uint8_t bufchain_fill_seq(uint8_t cls, uint32_t h, uint8_t b, uint16_t n);
uint8_t bufchain_copy_seq(uint8_t cls, uint32_t h, uint16_t a, uint32_t h2);

uint16_t bufchain_segment_copy_bounded(uint8_t cls, struct chain_desc *d, uint16_t off, int16_t len, uint8_t errbase, uint8_t flag)
{
    uint16_t n;
    uint8_t err;
    err = 0;
    if (flag == 0 && off >= d->length) {
        event_log_post(4, errbase + 2, 2, &off);
        return 0;
    }
    if (len < 0) {
        if (len == -1 && (flag || off <= d->length)) n = d->length - off;
        else err = errbase;
    } else n = len;
    if (err == 0 && n == 0) err = errbase + 1;
    if (err) {
        event_log_post(4, err, 1, &cls);
        return 0;
    }
    if (flag == 0 && (uint16_t)(off + n) > d->length) {
        event_log_post(4, errbase + 3, 0x14, d);
        return 0;
    }
    return n;
}

uint8_t bufchain_extend_to_length(struct chain_desc *d, uint16_t off, uint16_t len)
{
    uint8_t *p;
    uint8_t b;
    uint16_t end;
    end = off + len;
    if (end > d->capacity) {
        if ((uint16_t)(end - d->capacity) > desc_pool_table.blk_acct.v2.desc_node_acc) {
            event_log_post(4, 0x1f, 0x14, d);
            return 0;
        }
        p = &d->head;
        while ((uint16_t)*p != 0xfa) p = &desc_pool_table.desc_node_next[*p];
        while (d->capacity < end) {
            b = blkq_pop_head(desc_pool_table.desc_node_ctl, desc_pool_table.desc_node_next, 0xfa);
            desc_pool_table.blk_acct.v2.desc_node_acc -= 100;
            *p = b;
            p = &desc_pool_table.desc_node_next[b];
            d->capacity += 100;
        }
        if (desc_pool_table.blk_acct.v2.desc_node_acc < desc_pool_table.blk_acct.blk_free_low) desc_pool_table.blk_acct.blk_free_low = desc_pool_table.blk_acct.v2.desc_node_acc;
    }
    return 1;
}

void bufchain_seek_cursor(struct chain_desc *d, struct chain_cur *cur, uint16_t off, uint16_t len)
{
    uint16_t skip = off / 100;
    uint16_t inblk = off % 100;
    cur->node = d->head;
    while (skip--) cur->node = desc_pool_table.desc_node_next[cur->node];
    cur->addr = (uint16_t)(0x87d0 + (uint16_t)cur->node * (uint16_t)100 + inblk);
    cur->left = 100 - inblk;
    cur->chunk = (len > cur->left) ? cur->left : len;
}

uint16_t bufchain_advance_next_blk(struct chain_cur *cur, uint16_t done, uint16_t total)
{
    uint16_t rest;
    done += cur->chunk;
    if (done < total) {
        rest = total - done;
        cur->node = desc_pool_table.desc_node_next[cur->node];
        cur->addr = (uint16_t)(0x87d0 + (uint16_t)cur->node * (uint16_t)100);
        cur->chunk = (rest > 100) ? (int8_t)100 : rest;
    }
    return done;
}

void bufchain_note_write_end(struct chain_desc *d, uint16_t off, uint16_t n)
{
    d->cursor = off + n;
    if (d->length < d->cursor) d->length = d->cursor;       /* grow valid length */
    desc_stamp_now(&d->stamp);                              /* entry 0998: touch activity tick */
}

uint8_t bufchain_write_from_farmem(uint8_t cls, uint32_t h, uint16_t off, const void *srcv, uint16_t n)
{
    uint8_t tmp;
    struct chain_desc *d;
    struct chain_cur cur;
    uint16_t i;
    uint8_t low;
    if (!(d = desc_pool_lookup_valid32(4, cls, h, &tmp, 3))) return 0;
    if (b42_busy) off = d->cursor;
    if (!((const uint8_t *)srcv) || !n) { event_log_post(4, 0x1e, 1, &cls); return 0; }
    if ((uint16_t)((const uint8_t *)srcv) < phys_rom_split) low = 1; else low = 0;
    if (!bufchain_extend_to_length(d, off, n)) return 0;
    bufchain_seek_cursor(d, &cur, off, n);
    for (i = 0; i < n; i = bufchain_advance_next_blk(&cur, i, n)) {
        dma_block_copy_farmem((uint32_t)cur.addr + phys_base_ram,
                         low ? (uint32_t)(uint16_t)(i + (uint16_t)((const uint8_t *)srcv)) : (uint32_t)(uint16_t)(i + (uint16_t)((const uint8_t *)srcv)) + phys_ram_base,
                         cur.chunk);
    }
    bufchain_note_write_end(d, off, n);
    return 1;
}

uint8_t bufchain_read_farmem(uint8_t cls, uint32_t h, uint16_t off, void *dstv, uint16_t n)
{
    uint32_t p;
    if (!((uint8_t *)dstv)) { event_log_post(4, 0x1c, 1, &cls); return 0; }
    p = (uint32_t)(uint16_t)((uint8_t *)dstv) + phys_ram_base;
    return bufchain_read_to_buf(cls, h, off, p, n);
}

uint8_t bufchain_read_to_buf(uint8_t cls, uint32_t h, uint16_t off, uint32_t dst, uint16_t n)
{
    uint8_t tmp;
    struct chain_desc *d;
    struct chain_cur cur;
    uint16_t done;
    if (!(d = desc_pool_lookup_valid32(4, cls, h, &tmp, 1))) return 0;
    if (b42_busy) off = d->cursor;
    if (n == 0) {
        event_log_post(4, 0x1b, 1, &cls);
        return 0;
    }
    if ((uint16_t)(off + n) > d->length) {
        event_log_post(4, 0x20, 0x14, d);
        return 0;
    }
    bufchain_seek_cursor(d, &cur, off, n);
    for (done = 0; done < n; done = bufchain_advance_next_blk(&cur, done, n))
        dma_block_copy_farmem((uint32_t)done + dst, (uint32_t)cur.addr + phys_base_ram, (uint32_t)cur.chunk);
    bufchain_note_write_end(d, off, n);
    return 1;
}

uint8_t bufchain_fill_bytes(uint8_t cls, uint32_t h, uint16_t off, uint8_t val, int16_t len)
{
    uint8_t tmp;
    struct chain_desc *d;
    struct chain_cur cur;
    uint16_t n;
    uint16_t done;
    if (!(d = desc_pool_lookup_valid32(4, cls, h, &tmp, 3))) return 0;
    if (b42_busy) off = d->cursor;
    if (!(n = bufchain_segment_copy_bounded(cls, d, off, len, 0x19, 1))) return 0;
    if (!bufchain_extend_to_length(d, off, n)) return 0;
    bufchain_seek_cursor(d, &cur, off, n);
    memset(bufchain_scratch_buf, val, (n > 100) ? (int8_t)100 : n);
    for (done = 0; done < n; done = bufchain_advance_next_blk(&cur, done, n))
        dma_block_copy_farmem((uint32_t)cur.addr + phys_base_ram, phys_ram_base + (uint32_t)0xc890, (uint32_t)cur.chunk);
    bufchain_note_write_end(d, off, n);
    return 1;
}

void bufchain_cursor_step_bytes(struct chain_curp *cur, uint16_t total, uint16_t n)
{
    if ((uint16_t)(cur->addr + n) < (uint16_t)(0x87d0 + (uint16_t)cur->node * (uint16_t)100 + 100)) {
        cur->addr += n;
    } else {
        cur->node = desc_pool_table.desc_node_next[cur->node];
        cur->addr = (uint8_t *)(desc_pool_nodes + (uint16_t)cur->node * (uint16_t)100);
    }
    cur->left = (uint16_t)(0x87d0 + (uint16_t)cur->node * (uint16_t)100 + 100) - (uint16_t)cur->addr;
    cur->chunk = (total > cur->left) ? cur->left : total;
}

uint8_t bufchain_write_stream_ext(uint8_t cls, uint32_t src, uint16_t soff, uint16_t len, uint32_t dst, uint16_t doff)
{
    uint8_t tmp;
    struct chain_desc *d1;
    struct chain_cur cur1;
    uint8_t tmp2;
    struct chain_desc *d2;
    struct chain_cur cur2;
    uint16_t e1;
    uint16_t e2;
    uint16_t n;
    uint16_t done;
    uint16_t rem;
    uint16_t m;
    if (!(d1 = desc_pool_lookup_valid32(4, cls, src, &tmp, 1))) return 0;
    desc_slot_mark_used(tmp);
    if (!(d2 = desc_pool_lookup_valid32(4, cls, dst, &tmp2, 3))) {
        desc_slot_table_clear();
        return 0;
    }
    desc_slot_table_clear();
    if (b42_busy) {
        soff = d1->cursor;
        doff = d2->cursor;
    }
    if (!(n = bufchain_segment_copy_bounded(cls, d1, soff, len, 0x11, 0))) return 0;
    if (src == dst) {
        e1 = soff + n - 1;
        e2 = doff + n - 1;
        if ((e1 >= doff && e1 <= e2) || (e2 >= soff && e2 <= e1)) {
            event_log_post(4, 0x0f, 1, &cls);
            return 0;
        }
    }
    if (!bufchain_extend_to_length(d2, doff, n)) return 0;
    bufchain_seek_cursor(d2, &cur2, doff, n);
    bufchain_seek_cursor(d1, &cur1, soff, n);
    m = (cur1.chunk > cur2.chunk) ? cur2.chunk : cur1.chunk;
    for (done = 0; done < n; ) {
        dma_block_copy_farmem((uint32_t)cur2.addr + phys_base_ram, (uint32_t)cur1.addr + phys_base_ram, (uint32_t)m);
        done += m;
        if (done < n) {
            rem = n - done;
            bufchain_cursor_step_bytes((struct chain_curp *)&cur2, rem, m);
            bufchain_cursor_step_bytes((struct chain_curp *)&cur1, rem, m);
            m = (cur1.chunk > cur2.chunk) ? cur2.chunk : cur1.chunk;
        }
    }
    bufchain_note_write_end(d2, doff, n);
    bufchain_note_write_end(d1, soff, n);
    return 1;
}

uint8_t bufchain_read_via_callback(uint8_t cls, uint32_t h, uint16_t off, int16_t len, uint16_t ctx, uint8_t (*fn)(uint16_t, uint8_t *, uint16_t))
{
    uint8_t tmp;
    struct chain_desc *d;
    struct chain_cur cur;
    uint16_t n;
    uint16_t done;
    uint8_t r;
    if (!(d = desc_pool_lookup_valid32(4, cls, h, &tmp, 1))) return 1;
    if (fn == 0) {
        event_log_post(4, 0x1d, 1, &cls);
        return 1;
    }
    if (!(n = bufchain_segment_copy_bounded(cls, d, off, len, 0x15, 0))) return 1;
    bufchain_seek_cursor(d, &cur, off, n);
    done = 0;
    desc_pool_lock = 1;
    while (done < n) {
        dma_block_copy_farmem(phys_ram_base + (uint32_t)0xc890, (uint32_t)cur.addr + phys_base_ram, (uint32_t)cur.chunk);
        r = fn(ctx, bufchain_scratch_buf, cur.chunk);
        if (r) break;
        done = bufchain_advance_next_blk(&cur, done, n);
    }
    desc_pool_lock = 0;
    desc_stamp_now(&d->stamp);
    return r;
}

uint8_t bufchain_write_seq(uint8_t cls, uint32_t h, const void *src, uint16_t n)
{
    uint8_t r;
    b42_busy = 1;
    r = bufchain_write_from_farmem(cls, h, 0, src, n);
    b42_busy = 0;
    return r;
}

uint8_t bufchain_read_seq(uint8_t cls, uint32_t h, void *dst, uint16_t n)
{
    uint8_t r;
    b42_busy = 1;
    r = bufchain_read_farmem(cls, h, 0, dst, n);
    b42_busy = 0;
    return r;
}

uint8_t bufchain_fill_seq(uint8_t cls, uint32_t h, uint8_t b, uint16_t n)
{
    uint8_t r;
    b42_busy = 1;
    r = bufchain_fill_bytes(cls, h, 0, b, n);
    b42_busy = 0;
    return r;
}

uint8_t bufchain_copy_seq(uint8_t cls, uint32_t h, uint16_t a, uint32_t h2)
{
    uint8_t r;
    b42_busy = 1;
    r = bufchain_write_stream_ext(cls, h, 0, a, h2, 0);
    b42_busy = 0;
    return r;
}
