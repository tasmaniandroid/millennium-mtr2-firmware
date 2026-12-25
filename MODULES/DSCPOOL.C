/* DSCPOOL.C -- Descriptor pool: templates, find slot, acquire/lookup/mark used; descriptor pool expire sweep. Boundary: a reasoned choice (name family, calls), allowed by the ROM link, not recovered.
 * Window 3f, logical 5F6F-710F; 19 C function(s).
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
#include "CDR.H"



#include "CPUZ180.H"
#include "BLKQUEUE.H"
#include "DSCPOOL.H"
/* prototypes from EVTLOG.H, KIPC.H, KTIME.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern uint16_t tick_get(void);   /* hand asm, RESIDENT/KTIME.ASM */
extern void wdog_strobe(void);   /* hand asm, RESIDENT/KTIME.ASM */













struct o3f_ce2 { uint8_t pinned; uint8_t id; o3f_s20 img; };









#define desc_backing_addr(id) (phys_base_ram + (uint32_t)(uintptr_t)&((struct desc *)0x8000U)[id])



/* ---- functions this module calls ---- */

extern void desc_stamp_now_alt2(uint8_t *dst);
extern void desc_stamp_now(void *dst_u32);
extern void dma_block_copy_farmem_far(uint32_t dst, uint32_t src, uint32_t len);
extern void event_log_post(uint8_t first, ...);
extern void task_set_flags(uint8_t task, uint8_t mask, ...);

/* ---- functions defined in this module ---- */
struct desc *find_slot_by_id(uint8_t id, uint8_t *out_idx);
uint8_t desc_pool_gate(uint8_t kind, uint8_t cls);
uint8_t *desc_pool_lookup_valid32(uint8_t kind, uint8_t cls, uint32_t h, uint8_t *tmp, uint8_t flags);
void desc_slot_mark_used(uint8_t idx);
void desc_slot_table_clear(void);
void desc_tag_counter_incr(void);
void desc_pool_free_by_owner(uint8_t owner, uint8_t do_free);
void desc_free_slot(uint8_t id, uint8_t cascade);
uint32_t desc_init_stamp_tick(struct desc *d, uint8_t owner, uint8_t id);
void desc_pool_init_all(void);
uint8_t desc_lookup_valid_restamp(uint8_t cls, struct desc_handle *h);
uint32_t desc_pool_acquire(uint8_t cls);
void desc_pool_release(uint8_t cls, uint32_t *p);
uint16_t desc_slot_get_field_0a(uint8_t cls, uint32_t h);
uint8_t desc_lookup_set_deadline(uint8_t cls, uint32_t h, uint8_t mode, int16_t delta);
uint16_t desc_slot_get_field_0c(uint8_t cls, uint32_t h);
uint8_t desc_set_payload(uint8_t cls, uint32_t h, const uint8_t *src, uint8_t len);
uint8_t desc_index_valid_check(uint8_t cls, uint32_t h, uint8_t *dst, uint8_t len);
uint16_t desc_pool_expire_sweep(void);

/* desc_template @ 3f:5f6f-5f83: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const o3f_s20 desc_template = { { 0x0f, 0x00, 0x00, 0x00,  0x00, 0x00, 0x00, 0x00,  0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00,  0x00, 0x14, 0xfa, 0x00 } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* class_rec2_tmpl @ 3f:5f83-5f85: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const o3f_s2 class_rec2_tmpl = { { 0x0f, 0x00 } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

/* class_rec4_tmpl @ 3f:5f85-5f89: typed data at its ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const o3f_s4 class_rec4_tmpl = { { 0x0f, 0x00, 0x64, 0x64 } };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

struct desc *find_slot_by_id(uint8_t id, uint8_t *out_idx)
{
    uint8_t i;                                      /* ix-1: reused as the victim index (ROM has no separate v) */
    uint8_t empty = 2, any = 2, rr = 2;             /* ix-2/-3/-4 */
    struct desc_cache_entry *e;                     /* ix-5/-6: loop cursor, reused in the use-path */

    for (i = 0; i <= DESC_CACHE_ENTRIES - 1; i++) {
        e = &DESC_CACHE[i];
        if (e->id == id) { *out_idx = i; return &e->d; }
        if (e->id == DESC_ID_NONE) empty = i;
        if (e->pinned == 0) {
            if (any == 2) any = i;
            if (rr == 2 && i >= desc_cache_victim_rr) rr = i;
        }
    }

    if (empty == 2 && ((i = rr) != 2 || (i = any) != 2)) {
        /* evicting a live entry: bump the round-robin hint, flush it to the backing store */
        if (++desc_cache_victim_rr > 1) desc_cache_victim_rr = 0;
        dma_block_copy_farmem_far(desc_backing_addr(DESC_CACHE[i].id),
                    ((uint32_t)(uintptr_t)&DESC_CACHE[i].d + phys_ram_base), sizeof(struct desc));
        empty = i;
    }
    if ((i = empty) != 2) {                         /* a usable slot (empty or evicted): load it */
        e = &DESC_CACHE[i];
        dma_block_copy_farmem_far(((uint32_t)(uintptr_t)&e->d + phys_ram_base), desc_backing_addr(id), sizeof(struct desc));
        e->id = id;
        *out_idx = i;
        return &e->d;
    }
    event_log_post(3, 0x0e, 1, &id);                /* both entries pinned: log the requested id */
    *out_idx = 2;
    return 0;
}

uint8_t desc_pool_gate(uint8_t kind, uint8_t cls)
{
    uint8_t code;
    if (desc_pool_lock != 0) {
        code = 2;
    } else if (cls > DESC_CLASS_MAX) {
        code = 4;
    } else {
        return 1;
    }
    event_log_post(kind, code, 1, &cls);
    return 0;
}

uint8_t *desc_pool_lookup_valid32(uint8_t kind, uint8_t cls, uint32_t h, uint8_t *tmp, uint8_t flags)
{
    union { uint32_t l; struct { uint8_t id; uint8_t tag; uint16_t gen; } s; } hc;
    struct o3f_desc3 *d;
    uint8_t err;
    err = 0;
    hc.l = h;
    if (!desc_pool_gate(kind, cls)) return 0;
    if (hc.s.id > 0x63) {
        err = 3;
    } else {
        if (!(d = (struct o3f_desc3 *)find_slot_by_id(hc.s.id, tmp))) return 0;
        if (hc.l == 0 || hc.s.tag != d->tag || hc.s.gen != d->gen)
            err = 3;
    }
    if (err) {
        event_log_post(kind, 3, 4, &hc);
    } else {
        if ((flags & 1) && cls != d->owner) err = 8;
        else if ((flags & 2) && d->pending) err = 10;
        else if ((flags & 4) && d->link != 0x14) err = 9;
        else {
            if (flags & 0x40) desc_stamp_now_alt2(d->stamp);
            return (uint8_t *)d;
        }
        event_log_post(kind, err, 1, &cls);
    }
    return 0;
}

void desc_slot_mark_used(uint8_t idx) { DESC_CACHE[idx].pinned = 1; }

void desc_slot_table_clear(void)
{
    struct o3f_ce *p;
    for (p = (struct o3f_ce *)desc_pool_table.desc_cache; p <= (struct o3f_ce *)desc_pool_table.desc_cache + 1; p++)
        p->pinned = 0;
}

void desc_tag_counter_incr(void)
{
    if ((desc_tag_counter = desc_tag_counter + 1) == 0)
        desc_tag_counter++;
}

void desc_pool_free_by_owner(uint8_t owner, uint8_t do_free)
{
    uint8_t i;
    uint8_t idx;
    struct desc *d;
    for (i = 0; i <= 99; i++) {
        if ((d = find_slot_by_id(i, &idx)) == 0) return;
        if (d->link == owner) {
            if (do_free == 0) return;
            desc_free_slot(i, 0);
        }
        wdog_strobe();
    }
    class_rec2.blk[owner] = class_rec2_tmpl;   /* 2-byte ldir, dst-first */
}

void desc_free_slot(uint8_t id, uint8_t cascade)
{
    uint8_t chain;
    uint8_t next;
    uint8_t link;
    uint8_t idx;
    struct desc *d;
    if ((d = find_slot_by_id(id, &idx)) == 0) return;

    link  = d->link;
    chain = d->chain;
    *d = *(const struct desc *)&desc_template;
    blkq_push_tail((uint8_t *)&desc_pool_table, desc_pool_table.desc_free_ids, DESC_POOL_SLOTS, id);
    desc_free_count++;

    while ((uint16_t)chain != 0xfa) {
        next = desc_pool_table.desc_node_next[chain];
        desc_pool_table.desc_node_next[chain] = DESC_CHAIN_NONE;
        blkq_push_tail(desc_pool_table.desc_node_ctl, desc_pool_table.desc_node_next, DESC_CHAIN_NONE, chain);
        desc_pool_table.blk_acct.v2.desc_node_acc += 100;
        chain = next;
    }
    if (cascade == 1 && link != DESC_LINK_NONE)
        desc_pool_free_by_owner(link, 0);
}

uint32_t desc_init_stamp_tick(struct desc *d, uint8_t owner, uint8_t id)
{
    union { uint32_t l; struct desc_handle s; } h;
    d->owner = owner;
    desc_tag_counter_incr();
    if (d->tag == desc_tag_counter)
        desc_tag_counter_incr();
    d->tag = desc_tag_counter;
    d->gen = tick_get();
    h.s.id  = id;
    h.s.tag = d->tag;
    h.s.gen = d->gen;
    desc_stamp_now(&d->stamp);
    return h.l;
}

void desc_pool_init_all(void)
{
    uint8_t i;
    struct desc tmpl;                  /* on-stack RAM copy of the ROM template (inline ldir) */
    struct desc *tp;

    desc_tag_counter = 0;
    desc_tag_counter_incr();

    for (i = 0; i <= sizeof(desc_pool_table.desc_node_next) - 1; i++) desc_pool_table.desc_node_next[i] = DESC_CHAIN_NONE;
    desc_pool_table.desc_node_ctl[0] = DESC_CHAIN_NONE;
    desc_pool_table.desc_node_ctl[1] = DESC_CHAIN_NONE;
    desc_pool_table.blk_acct.v2.desc_node_acc = 0;
    for (i = 0; i <= sizeof(desc_pool_table.desc_node_next) - 1; i++) {
        blkq_push_tail(desc_pool_table.desc_node_ctl, desc_pool_table.desc_node_next, DESC_CHAIN_NONE, i);
        desc_pool_table.blk_acct.v2.desc_node_acc += 100;
    }
    desc_pool_table.blk_acct.blk_free_low = desc_pool_table.blk_acct.v2.desc_node_acc;

    tmpl = *(const struct desc *)&desc_template;
    tp = &tmpl;
    for (i = 0; i <= 99; i++) {
        dma_block_copy_farmem_far(desc_backing_addr(i), (uint32_t)(uintptr_t)tp + phys_ram_base, sizeof(struct desc));
        desc_pool_table.desc_free_ids[i] = 100;
    }
    {
        struct desc_cache_entry *ce;
        for (ce = &DESC_CACHE[0]; ce <= &DESC_CACHE[DESC_CACHE_ENTRIES - 1]; ce++) {
            ce->pinned = 0;
            ce->id = DESC_ID_NONE;
            ce->d = *(const struct desc *)&desc_template;
        }
    }
    desc_cache_victim_rr = 0;

    ((uint8_t *)&desc_pool_table)[0] = 100;
    ((uint8_t *)&desc_pool_table)[1] = 100;
    desc_free_count = 0;
    for (i = 0; i <= 99; i++) {
        blkq_push_tail((uint8_t *)&desc_pool_table, desc_pool_table.desc_free_ids, DESC_POOL_SLOTS, i);
        desc_free_count++;
    }
    desc_free_low_water = desc_free_count;

    {
        rec2_blk_t *p2;
        for (p2 = &class_rec2.blk[0]; p2 <= &class_rec2.blk[19]; p2++)
            *p2 = class_rec2_tmpl;
    }
    {
        rec4_blk_t *p4;
        for (p4 = &class_rec4.blk[0]; p4 <= &class_rec4.blk[19]; p4++)
            *p4 = class_rec4_tmpl;
    }

    desc_pool_lock = 0;
    b42_busy = 0;
    desc_sweep_cursor = 0;
    task_clear_flags(0x32, 1);
    task_set_flags(0x32, 1, desc_sweep_period);
}

uint8_t desc_lookup_valid_restamp(uint8_t cls, struct desc_handle *h)
{
    uint32_t hv = *(uint32_t *)h;     /* ix-1..-4: keep the id; reused as the new handle */
    uint8_t scratch;                  /* ix-5 */
    struct desc *d;                   /* ix-6..-7 */
    if ((d = desc_pool_lookup_valid32(3, cls, *(uint32_t *)h, &scratch,
                                          DESC_CHK_NOT_PENDING | DESC_CHK_NO_LINK)) == 0)
        return 0;
    if (cls != d->owner) {
        hv = desc_init_stamp_tick(d, cls, (uint8_t)hv);   /* new handle restamped for cls */
        *(uint32_t *)h = hv;
        d->cursor = *(const uint16_t *)0x5f7b;   /* desc_template_cursor (env annotation doesn't bind) */
    }
    return 1;
}

uint32_t desc_pool_acquire(uint8_t cls)
{
    uint32_t h;                  /* ix-1..-4: packed handle, returned in de:bc */
    uint8_t id;                  /* ix-5 */
    struct desc *d;              /* ix-6/-7 */
    uint8_t idx;                 /* ix-8: find_slot's out_idx (sp+0) */
    /* (block extern desc_init_stamp_tick dropped: defined in this module) */  /* 650d stamps + returns the handle */

    if (!desc_pool_gate(3, cls)) return 0;
    if (desc_free_count == 0) {
        event_log_post(3, 5, 0, 0);
        return 0;
    }
    id = blkq_pop_head((uint8_t *)&desc_pool_table, desc_pool_table.desc_free_ids, DESC_POOL_SLOTS);
    if ((d = find_slot_by_id(id, &idx)) == 0) {
        blkq_push_tail((uint8_t *)&desc_pool_table, desc_pool_table.desc_free_ids, DESC_POOL_SLOTS, id);
        return 0;
    }
    desc_free_count--;
    if (desc_free_count < desc_free_low_water) desc_free_low_water = desc_free_count;
    h = desc_init_stamp_tick(d, cls, id);
    return h;
}

void desc_pool_release(uint8_t cls, uint32_t *p)
{
    uint32_t h;
    uint8_t tmp;
    h = *p;
    *p = 0;
    if (desc_pool_lookup_valid32(3, cls, h, &tmp, 3) != 0)
        desc_free_slot((uint8_t)h, 0);
}

uint16_t desc_slot_get_field_0a(uint8_t cls, uint32_t h)
{
    uint8_t tmp;
    struct z42_desc *d;
    if ((d = desc_pool_lookup_valid32(3, cls, h, &tmp, 0x41)) == 0)
        return 0;
    return d->length;
}

uint8_t desc_lookup_set_deadline(uint8_t cls, uint32_t h, uint8_t mode, int16_t delta)
{
    uint8_t scratch;
    struct desc *d;
    int32_t base;
    if ((d = desc_pool_lookup_valid32(3, cls, h, &scratch, 1)) == 0)  /* ROM bank_3f:6a5d: flags=1 (owner check), not 0 */
        return 0;

    base = (int32_t)delta;
    switch (mode) {
    case 0: break;
    case 1: base += d->length; break;
    case 2: base += d->cursor; break;
    default: event_log_post(3, 0x0c, 1, &mode); return 0;
    }

    if (base < 0 || (uint16_t)base > d->length) {
        event_log_post(3, 0x0b, 4, &base);
        return 0;
    }
    d->cursor = (uint16_t)base;
    desc_stamp_now(&d->stamp);
    return 1;
}

uint16_t desc_slot_get_field_0c(uint8_t cls, uint32_t h)
{
    uint8_t tmp;
    struct z42_desc *d;
    if ((d = desc_pool_lookup_valid32(3, cls, h, &tmp, 0x41)) == 0)
        return 0;
    return d->cursor;
}

uint8_t desc_set_payload(uint8_t cls, uint32_t h, const uint8_t *src, uint8_t len)
{
    uint8_t scratch;
    struct desc *d;
    uint8_t i;
    const uint8_t *p;
    if (src == 0 || len == 0 || len > 2) {
        event_log_post(3, 6, 1, &len);   /* 4-arg (a,b,c,&rec); ROM &rec = &len */
        return 0;
    }
    if ((d = desc_pool_lookup_valid32(3, cls, h, &scratch, DESC_CHK_OWNER | DESC_CHK_TOUCH)) == 0)
        return 0;                                 /* keep result in de for the ==0 test (no reload) */
    i = 0;
    p = src;
    while (i < len) {                             /* ROM: store, i++, p++ (not a for-increment) */
        d->payload[i] = *p;
        i++;
        p++;
    }
    d->paylen = len;
    return 1;
}

uint8_t desc_index_valid_check(uint8_t cls, uint32_t h, uint8_t *dst, uint8_t len)
{
    uint8_t scratch;
    uint8_t *d;
    uint8_t i;
    uint8_t *p;
    if (!(d = (uint8_t *)desc_pool_lookup_valid32(3, cls, h, &scratch, 1))) return 0;
    if (!dst || !len || len != *(d + 0x0e)) {
        event_log_post(3, 7, 1, &len);
        return 0;
    }
    for (i = 0, p = dst; i < len; i++, p++)
        *p = *(d + 0x0f + i);
    desc_stamp_now_alt2(d + 4);
    return 1;
}

uint16_t desc_pool_expire_sweep(void)
{
    uint32_t lim;
    uint16_t last;
    uint8_t idx;
    struct desc *d;
    uint32_t now;
    /* (block extern desc_free_slot dropped: defined in this module) */   /* desc_free_slot, VOID here (ROM pop hl cleanup) */
    if ((desc_sweep_enable & 0x80) == 0) return 0;

    if ((event_grp0.b.ctl_events & 1) == 0) {
        struct { uint16_t a; uint8_t b; uint8_t c; } w;
        w.a = event_grp23.w;
        w.b = event_grp0.b.ctl_events;
        w.c = event_grp0.b.line_call_status_flags;
        event_log_post(3, 0x0d, 4, &w);
        return 0;
    }

    desc_stamp_now(&now);                                  /* 0x0998 into a local */
    last = (uint16_t)(desc_sweep_batch + desc_sweep_cursor - 1);
    if (last > 99) last = 99;

    for (; desc_sweep_cursor <= last; desc_sweep_cursor++) {
        if ((d = find_slot_by_id((uint8_t)desc_sweep_cursor, &idx)) != 0 && d->owner != 0x0f && d->pending == 0) {
            if (now - d->stamp >= desc_expire_ticks) {     /* (inferred) */
                event_log_post(3, 1, 0x14, d);
                desc_free_slot((uint8_t)desc_sweep_cursor, 1);
            }
        }
    }
    if (desc_sweep_cursor > 99) desc_sweep_cursor = 0;
    task_set_flags(0x32, 1, desc_sweep_period);
    return 0;
}
