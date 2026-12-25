/* NVSTORE.C -- NV store: far write, record locate, chain header fill/link fetch, usage stats clear.
 * Window 60, logical 5000-67C5; 20 C function(s), 1 assembly routine(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_nv_cmd_dispatch
	.public	_nv_store_init_recover
	.public	_nv_store_init_far
#endasm

#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void table_far_copy_dma_setup();
extern void dma0_start_to_e();
extern void dma0_start_mem_xfer_alt(uint16_t nv_addr, uint16_t ram_dst, uint16_t len);
extern uint16_t dma0_start_2byte_copy();
extern void dma0_start_2byte_xfer();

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
#include "NVSTORE.H"
#include "GLOBALS.H"


#include "CPUZ180.H"
#include "FARFETCH.H"
#include "KTIME.H"
#include "TBLCOPY.H"













/* ---- functions this module calls ---- */

extern void *_memset();

/* ---- functions defined in this module ---- */
void nv_far_write_ladd_zero(uint16_t a, uint16_t b);
void stats_add_counter(uint8_t type, int16_t n, uint8_t *p);
void nv_usage_stats_clear(void);
void nv_chain_hdr_fill(struct nvh *p, uint8_t type, uint16_t w2, uint16_t w0, uint16_t len);
uint16_t nv_record_locate(uint8_t *buf, uint8_t len, uint16_t *addr, uint16_t n);
uint16_t nv_chain_link_fetch(uint16_t *p1, uint8_t key, uint16_t *p3, uint16_t *p4);
uint16_t nv_chain_verify_all_types(void);
uint16_t nv_chain_repair_by_mask(uint16_t mask, uint8_t sel);
uint16_t nv_chain_find_head_tail(uint16_t *head_out, struct nvh7 *hdr_out, uint16_t *tail_out, uint16_t unused, uint8_t type, uint16_t e);
uint16_t nv_record_append(uint8_t a, int16_t n, const uint8_t *data, uint16_t *out5, uint16_t *out3);
uint16_t nv_record_delete_unlink(uint8_t a, uint16_t addr);
uint16_t nv_record_write(uint8_t a, uint16_t addr, int16_t n, const uint8_t *data);
uint16_t nv_record_read(uint8_t a, uint16_t addr, uint16_t n, uint8_t *out7, uint8_t *out5, uint8_t *out3);
uint16_t nv_store_format_init(uint8_t mode);
uint16_t nv_header_magic_ok(void);
uint16_t nv_store_recover(void);
uint16_t nv_status_map_recover(uint16_t err, uint8_t flag);
void nv_store_init_recover(void);
void nv_store_init_far(void);
uint16_t nv_cmd_dispatch(const uint8_t *msg, uint8_t *reply);

void nv_far_write_ladd_zero(uint16_t a, uint16_t b)
{
    table_far_copy_dma_setup((uint32_t)a + 0x000e0000UL, (uint32_t)b);
}

/* stats_add_counter: a stats routine between nv routines -- the ROM places it here (link order kept) */

void stats_add_counter(uint8_t type, int16_t n, uint8_t *p)
{
    uint8_t idx;

    if (type >= 0x18 && type <= 0x57)
        idx = 0;
    else if (type == 9)
        idx = 2;
    else if (type <= 2)
        idx = type;
    else if (type >= 3 && type <= 2)
        idx = type - 3;
    else
        idx = 1;

    if (type <= 2)
        stats_counter_tbl_a[idx] += n;
    else if (type >= 3 && type <= 2)
        stats_counter_tbl_b[idx] += n;
    else
        nv_rec_cnt_by_class[idx] += n;
    nv_rec_cnt_total = nv_rec_cnt_by_class[0] + nv_rec_cnt_by_class[1] + nv_rec_cnt_by_class[2];
    if (nv_rec_cnt_total > nv_rec_cnt_peak)
        nv_rec_cnt_peak = nv_rec_cnt_total;
    if (type >= 9) {
        stats_weighted_tbl[idx] += p[5] * n;
        stats_weighted_total += p[5] * n;
    }
}

void nv_usage_stats_clear(void)
{
    _memset(stats_counter_tbl_a, 0, 0x1e);
}

void nv_chain_hdr_fill(struct nvh *p, uint8_t type, uint16_t w2, uint16_t w0, uint16_t len)
{
    p->type = type;
    p->w2 = w2;
    p->w0 = w0;
    if (type <= 2)
        *(uint16_t *)&p->b5 = len;
    else
        p->b5 = (uint8_t)len;
}

/* dma_post_check (60:51f4): hand-written routine in ASM\NVSTORE.ASI, given a C definition here so the
 * calls in this module stay local (no far-call stub); the fragment holds its body without the final ret. */
int16_t dma_post_check()
{
#asm
	.include	"ASM\NVSTORE.ASI"
#endasm
}

uint16_t nv_record_locate(uint8_t *buf, uint8_t len, uint16_t *addr, uint16_t n)
{
    uint16_t err = 0;

    if (len < 9 || len >= 0x58)
        err = 0x6b00;
    else if (addr != 0) {
        if (*addr == 0)
            err = dma0_start_2byte_copy(len * 2, addr);
        else if (*addr >= nv_store_size)
            err = 0x6b00;
    }
    if (err == 0) {
        if (buf != 0) {
            if (*addr != 0)
                err = dma_post_check(buf, *addr, len, n);
            else
                err = 0x9331;
        }
    }
    return err;
}

uint16_t nv_chain_link_fetch(uint16_t *p1, uint8_t key, uint16_t *p3, uint16_t *p4)
{
    uint16_t L2, L1;
    wdog_strobe();
    if ((L1 = *p3) == 0) {
        if (dma0_start_2byte_copy(*p3 = key * 2, p1) == 0) goto cont;
        return 0x0101;
    } else {
        if (L1 == p4[1]) { *p1 = *p4; goto cont; }
        if (dma0_start_2byte_copy(L1, p1) == 0) goto cont;
        return 0x0101;
    }
cont:
    if (*p1 != 0) { if ((L2 = dma_post_check((uint8_t *)p4, *p1, key, 0)) == 0x9331) L2 = 0x0103; }
    else { L2 = 0; }
    return L2;
}

uint16_t nv_chain_verify_all_types(void)
{
    uint16_t err;
    uint16_t total;
    uint16_t start;
    uint8_t  i;
    uint16_t w;
    uint16_t cur;
    uint8_t  s[7];
    uint8_t *p;

    total = 0xb0;
    nv_usage_stats_clear();
    p = s;
    for (i = 0; i < 0x58; i++) {
        cur = 0;
        for (;;) {
            if ((err = nv_chain_link_fetch(&w, i, &cur, s)) != 0 || w == 0)
                break;
            start = total;
            if (i <= 2)
                total = 7 + *(uint16_t *)(p + 5) + total;
            else
                total = (uint8_t)(p[5] + 6) + total;
            if (start > total || total > nv_store_size) {
                err = 0x104;
                break;
            }
            stats_add_counter(i, 1, p);
            cur = w;
        }
        if (err != 0)
            break;
    }
    if (err != 0 || total != nv_store_size)
        err = 0x104;
    return err;
}

uint16_t nv_chain_repair_by_mask(uint16_t mask, uint8_t sel)
{
    uint16_t err;
    uint16_t sz;
    struct nvh7 s;
    struct nvh7 prev;
    uint16_t w;
    uint16_t cur;
    uint8_t  i;
    uint8_t  res;
    uint8_t  dirty;

    res = 0;
    if ((mask & 6) == 0)
        return 0;
    for (i = 0; i <= 2; i++) {
        if (sel != 0xff && sel != i)
            continue;
        prev.w2 = 0;
        dirty = 0;
        cur = 0;
        for (;;) {
            if ((err = nv_chain_link_fetch(&w, i, &cur, (uint8_t *)&s)) != 0 || w == 0)
                break;
            if (prev.w2 != 0 && prev.w0 != s.w2) {
                err = 0x102;
                break;
            }
            sz = prev.len + 7;
            if (prev.w2 != 0 && prev.w2 + sz == s.w2) {
                prev.len = sz + s.len;
                prev.w0 = s.w0;
                dirty = 1;
                res = 1;
                stats_add_counter(i, -1, 0);
            } else {
                if (dirty) {
                    dirty = 0;
                    sched_lock();
                    dma0_start_to_e(prev.w2, (uint16_t)(uintptr_t)&prev, 7);
                    sched_unlock();
                }
                memcopy(prev, s, 7);
            }
            cur = w;
        }
        if (err != 0)
            break;
        if (dirty) {
            sched_lock();
            dma0_start_to_e(prev.w2, (uint16_t)(uintptr_t)&prev, 7);
            sched_unlock();
        }
    }
    if (err == 0)
        err = res;
    return err;
}

uint16_t nv_chain_find_head_tail(uint16_t *head_out, struct nvh7 *hdr_out, uint16_t *tail_out, uint16_t unused, uint8_t type, uint16_t e)
{
    uint16_t err;
    struct nvh7 s;
    uint16_t w;
    uint16_t head;
    uint16_t cur;
    uint16_t tail;
    uint16_t limit;

    limit = e + 7 - 1;
    e = e - 1;
    tail = cur = head = 0;
    for (;;) {
        if ((err = nv_chain_link_fetch(&w, type, &cur, (uint8_t *)&s)) != 0 || w == 0)
            break;
        if (s.len == e || s.len > limit) {
            head = w;
            tail = cur;
            memcopy(*hdr_out, s, 7);
            if (s.len == e)
                break;
            limit = s.len;
        }
        cur = w;
    }
    if (err == 0 && head == 0)
        err = 0x9715;
    *tail_out = tail;
    *head_out = head;
    return err;
}

uint16_t nv_record_append(uint8_t a, int16_t n, const uint8_t *data, uint16_t *out5, uint16_t *out3)
{
    uint16_t err;
    uint8_t  type;
    uint8_t  kind;
    uint16_t head;
    uint16_t addr;
    uint16_t tail;
    uint16_t off;
    struct nvh7 nh;
    struct nvh7 hdr;
    uint8_t *ph;
    uint8_t  fresh;

    type = a + 9 - 1;
    ph = (uint8_t *)&hdr;
    fresh = 1;
    if (--n <= 0)
        return 0x6700;
    if ((err = nv_record_locate(0, type, 0, n)) != 0)
        return err;
    off = type * 2;
    if (type >= 0x18 && type <= 0x57)
        kind = 0;
    else if (type == 9)
        kind = 2;
    else
        kind = 1;
    if ((err = nv_chain_find_head_tail(&head, &hdr, &tail, type, kind, n)) != 0 && err == 0x9715) {
        if ((err = nv_chain_repair_by_mask(2, kind)) == 1)
            err = nv_chain_find_head_tail(&head, &hdr, &tail, type, kind, n);
        else if (err == 0)
            err = 0x9715;
    }
    if (err != 0)
        return err;
    if (n - 1 == hdr.len) {
        addr = hdr.w0;
        fresh = 0;
    } else {
        addr = head + n + 6;
        nv_chain_hdr_fill((struct nvh *)&nh, kind, addr, hdr.w0, hdr.len - n - 6);
    }
    *(ph + 4) = type;
    *(ph + 5) = n;
    if ((err = dma0_start_2byte_copy(off, (uint16_t *)ph)) == 0) {
        sched_lock();
        dma0_start_2byte_xfer(tail, &addr);
        dma0_start_2byte_xfer(off, &head);
        dma0_start_to_e(head, (uint16_t)(uintptr_t)ph, 6);
        if (fresh)
            dma0_start_to_e(addr, (uint16_t)(uintptr_t)&nh, 7);
        dma0_start_to_e(head + 6, (uint16_t)(uintptr_t)data, n);
        sched_unlock();
        *out5 = head;
        stats_add_counter(type, 1, ph);
        if (!fresh)
            stats_add_counter(kind, -1, 0);
    }
    if (err == 0)
        *out3 = 2;
    return err;
}

uint16_t nv_record_delete_unlink(uint8_t a, uint16_t addr)
{
    uint16_t err;
    uint8_t  type;
    uint8_t  kind;
    uint16_t w;
    uint16_t cur;
    uint16_t v0a;
    uint16_t nxt;
    uint16_t cur2;
    uint16_t v10;
    uint8_t  done;
    struct nvh7 hdr;
    uint8_t *ph;
    struct nvh7 s2;
    uint16_t t;

    type = a + 9 - 1;
    done = 0;
    ph = (uint8_t *)&hdr;
    if (type >= 0x18 && type <= 0x57)
        addr = 0;
    if (type < 9 || type >= 0x58)
        return 0x6b00;
    if (type >= 0x18 && type <= 0x57)
        kind = 0;
    else if (type == 9)
        kind = 2;
    else
        kind = 1;
    if ((cur = addr) == 0)
        err = dma0_start_2byte_copy(type * 2, &cur);
    else if (cur >= nv_store_size)
        err = 0x6b00;
    else
        err = 0;
    nxt = cur + 1;
    v10 = 0;
    v0a = 0;
    while (err == 0 && !done) {
        if (v10 == 0) {
            cur2 = 0;
            for (;;) {
                if ((err = nv_chain_link_fetch(&w, type, &cur2, (uint8_t *)&hdr)) != 0)
                    break;
                if (w == 0)
                    break;
                if (cur == w)
                    break;
                cur2 = w;
            }
            if (err == 0 && w == 0)
                err = 0x9331;
        } else
            err = dma_post_check((uint8_t *)&hdr, cur, type, 0);
        if (err != 0) {
            if (addr == 0 && err == 0x9331)
                err = 0x103;
            break;
        }
        if (nxt > cur || cur > v0a) {
            if (cur > v0a)
                nxt = v0a;
            else
                nxt = 0;
            for (;;) {
                if ((err = nv_chain_link_fetch(&v0a, kind, &nxt, (uint8_t *)&s2)) != 0)
                    break;
                if (v0a == 0)
                    break;
                if (nxt < cur && cur < v0a)
                    break;
                nxt = v0a;
            }
        }
        if (err != 0)
            break;
        stats_add_counter(type, -1, ph);
        t = hdr.len = (uint8_t)(*(ph + 5) - 1);
        hdr.type = kind;
        if ((v10 = *(uint16_t *)ph) == 0)
            done = 1;
        hdr.w0 = v0a;
        if (hdr.w2 + t + 7 == v0a) {
            t = t + 7;
            hdr.len = t + s2.len;
            hdr.w0 = s2.w0;
        } else
            stats_add_counter(kind, 1, 0);
        sched_lock();
        dma0_start_2byte_xfer(nxt, &cur);
        dma0_start_2byte_xfer(cur2, &v10);
        dma0_start_to_e(hdr.w2, (uint16_t)(uintptr_t)&hdr, 7);
        sched_unlock();
        if (type >= 0x18 && type <= 0x57) {
            memcopy(s2, hdr, 7);
            v0a = cur;
            cur = v10;
        } else
            break;
    }
    if (err == 0) {
        if ((err = nv_chain_repair_by_mask(1, kind)) == 1)
            err = 0;
    }
    return err;
}

uint16_t nv_record_write(uint8_t a, uint16_t addr, int16_t n, const uint8_t *data)
{
    uint16_t err;
    uint8_t  len;
    struct { uint16_t w; uint8_t b[4]; } buf;

    len = (uint8_t)(a + 9) - 1;
    if ((n -= 3) <= 0)
        return 0x6700;
    if ((err = nv_record_locate((uint8_t *)&buf, len, &addr, n)) == 0) {
        sched_lock();
        dma0_start_to_e(addr + 6, (uint16_t)data, n);
        sched_unlock();
    }
    return err;
}

uint16_t nv_record_read(uint8_t a, uint16_t addr, uint16_t n, uint8_t *out7, uint8_t *out5, uint8_t *out3)
{
    uint16_t err;
    uint8_t  len;
    struct { uint16_t w; uint8_t b[4]; } buf;

    len = (uint8_t)(a + 9) - 1;
    if ((err = nv_record_locate((uint8_t *)&buf, len, &addr, 0))) {
        buf.w = 0;
    } else {
        dma0_start_mem_xfer_alt(addr + 6, (uint16_t)out7, buf.b[3]);
        *(uint16_t *)out3 = buf.b[3] + 2;
    }
    *(uint16_t *)out5 = buf.w;
    return err;
}

uint16_t nv_store_format_init(uint8_t mode)
{
    uint16_t err;
    uint16_t addr[3];
    uint16_t off[3];
    struct nvh7 hdr[3];
    uint16_t v;

    err = 0;
    v = 0xb0;
    if (mode == 0) {
        nv_usage_stats_clear();
        stats_add_counter(0, 1, 0);
        stats_add_counter(1, 1, 0);
        stats_add_counter(2, 1, 0);
        nv_chain_hdr_fill((struct nvh *)&hdr[0], 0, 0xb0, 0, 0xe749);
        addr[0] = 0xb0;
        off[0] = 0;
        nv_chain_hdr_fill((struct nvh *)&hdr[1], 1, 0xe800, 0, 0x7f9);
        addr[1] = 0xe800;
        off[1] = 2;
        nv_chain_hdr_fill((struct nvh *)&hdr[2], 2, 0xf000, 0, 0xff8);
        addr[2] = 0xf000;
        off[2] = 4;
        sched_lock();
        nv_far_write_ladd_zero(0, v);
        dma0_start_to_e(addr[0], (uint16_t)(uintptr_t)&hdr[0], 7);
        dma0_start_2byte_xfer(off[0], &addr[0]);
        dma0_start_to_e(addr[1], (uint16_t)(uintptr_t)&hdr[1], 7);
        dma0_start_2byte_xfer(off[1], &addr[1]);
        dma0_start_to_e(addr[2], (uint16_t)(uintptr_t)&hdr[2], 7);
        dma0_start_2byte_xfer(off[2], &addr[2]);
    } else
        sched_lock();
    nv_hdr.magic0 = 0x55;
    nv_hdr.len = nv_store_size;
    nv_hdr.flash_base = 0x000e0000UL;
    nv_hdr.magic1 = 0xc3;
    nv_hdr.magic2 = 0xaa;
    sched_unlock();
    if (nv_chain_verify_all_types())
        err = 0x9704;
    if (err)
        _memset(&nv_hdr, 0, 0x0b);
    return err;
}

uint16_t nv_header_magic_ok(void)
{
    uint16_t ok = 0;

    if (nv_hdr.magic0 == 0x55 &&
        nv_hdr.magic2 == 0xaa &&
        nv_hdr.magic1 == 0xc3 &&
        nv_hdr.len == nv_store_size &&
        nv_hdr.flash_base == 0x000e0000UL)
        ok = 1;
    return ok;
}

uint16_t nv_store_recover(void)
{
    return nv_store_format_init(0);
}

uint16_t nv_status_map_recover(uint16_t err, uint8_t flag)
{
    uint16_t res = err;

    switch (err) {
    case 0:
        return 0x9000;
    case 0x101:
        res = 0x6f00;
        break;
    case 0x102:
        res = 0x6f00;
        break;
    case 0x103:
        res = 0x6f00;
        break;
    case 0x104:
        res = 0x6f00;
        break;
    default:
        return res;
    case 0x9704:
        break;
    }
    if (flag)
        return res;
    if ((err = nv_chain_verify_all_types()) != 0) {
        if (err == 0x104)
            err = nv_store_recover();
        if (err == 0x9704) {
            res = 0x9704;
            _memset(&nv_hdr, 0, 0x0b);
        }
    }
    return res;
}

void nv_store_init_recover(void)
{
    uint16_t a = 0x9000;
    uint16_t r;

    if (nv_chain_verify_all_types()) {
        if (nv_header_magic_ok())
            r = nv_store_recover();
        else
            r = nv_store_format_init(0);
        if (r != 0)
            return;
    }
    if (!nv_header_magic_ok())
        nv_store_format_init(1);
    if (a == 0x9000)
        nv_chain_repair_by_mask(4, 0xff);
}

void nv_store_init_far(void) { nv_store_init_recover(); }

uint16_t nv_cmd_dispatch(const uint8_t *msg, uint8_t *reply)
{
    uint16_t err;
    uint16_t exp_len;
    uint8_t  flag = 1;

    switch (*(msg + 5 + 1)) {
    case 0xc0:
        err = *(uint16_t *)(msg + 5 + 1 + 1);
        exp_len = (uint8_t)(msg[9] + 6);
        break;
    case 0xc2:
        err = *(uint16_t *)(msg + 5 + 1 + 1);
        exp_len = (uint8_t)(msg[9] + 5);
        break;
    case 0xc4:
        err = *(uint16_t *)(msg + 5 + 1 + 1);
        exp_len = (uint8_t)(msg[9] + 6);
        break;
    case 0xc6:
        err = *(uint16_t *)(msg + 5 + 1 + 1);
        exp_len = (uint8_t)(msg[9] + 5);
        break;
    default:
        return 0x6d00;
    }

    if (err != 0)
        return 0x6b00;
    if (*(uint16_t *)(msg + 1 + 1 + 1) != exp_len)
        return 0x6700;

    if (*(msg + 5 + 1) == 0xc0) {   /* append on an unformatted store: verify, maybe recover */
        if (nv_header_magic_ok() == 0) {
            if ((err = nv_chain_verify_all_types()) == 0x0104)
                err = nv_store_recover();
        }
    }
    if (err == 0) {
        flag = 0;
        switch (*(msg + 5 + 1)) {
        case 0xc0: err = nv_record_append(msg[10], msg[9], (uint8_t *)msg + 0xb, reply + 5, reply + 3); break;
        case 0xc2: err = nv_record_write(msg[10], *(uint16_t *)(msg + 0xb), msg[9], msg + 0xd);          break;
        case 0xc4: err = nv_record_read(msg[10], *(uint16_t *)(msg + 0xb), msg[9], reply + 7, reply + 5, reply + 3); break;
        case 0xc6: err = nv_record_delete_unlink(msg[10], *(uint16_t *)(msg + 0xb));                      break;
        }
    }
    return nv_status_map_recover(err, flag);
}

/* ---- CONST-pool tables owned by this module (CONSTPL plan B, step4_link.md): segment CONST, pool order =
 * link order of the owners' CONST contributions */
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)
#ifndef W16
#define W16(v) ((v) & 0xff), (((v) >> 8) & 0xff)
#endif
#ifndef W32
#define W32(v) ((v) & 0xff), (((v) >> 8) & 0xff), (((v) >> 16) & 0xff), (((v) >> 24) & 0xff)
#endif
/* 323a-323b (2 B) 0xffff */
const char nv_store_size_323a[2] = {
    W16(0xffff)   /* 323a */
};

