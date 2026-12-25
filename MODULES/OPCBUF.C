/* OPCBUF.C -- Opcode buffer load/read dispatch, chunked far write, far CRC16 region, flag byte set.
 * Window 60, logical 6D60-7BD1; 11 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_crc16_region_dma_chunked
	.public	_region_chunk_scan
	.public	_opcode_flag_byte_set
	.public	_opcode_data_ptr_by_class
	.public	_opcode_buf_load_dispatch
	.public	_opcode_len_by_class
	.public	_opcode_buf_read_dispatch
	.public	_ctl_table_scan_hij_flags
#endasm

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
#include "NVSTORE.H"
#include "GLOBALS.H"
#include "PROMPT.H"


#include "CPUZ180.H"
#include "KUTIL.H"
#include "OPCBUF.H"
#include "PRMEN.H"
#include "PRMFR.H"
/* prototypes from SIONCC1.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern uint8_t crc16_table_calc_accum(int16_t len, uint8_t *buf, uint16_t *crc);   /* hand asm, ASM/SIONCC_8.ASI */




















/* ---- functions this module calls ---- */
extern void *_memset();
extern uint8_t crc16_table_calc(uint16_t len, uint16_t data, uint16_t out);
extern uint8_t dma_block_copy_farmem_alt2(uint32_t dst, uint32_t src, uint32_t len);
extern void dma_block_copy_farmem_alt(long a, long b, long c);

/* ---- functions defined in this module ---- */
void far_write_chunked_100(const uint8_t *p);
void opcode_buf_load_dispatch(struct opc_rec *p);
uint16_t crc16_region_dma_chunked(int16_t len, uint16_t src_off, uint16_t dst_off, uint16_t store_flag, uint16_t sel);
void region_chunk_scan(uint16_t p1, uint16_t p2, uint8_t *p3, uint8_t p4);
uint16_t opcode_buf_read_dispatch(const uint8_t *p, uint16_t q);
void opcode_flag_byte_set(const uint8_t *p, uint8_t val);
uint8_t opcode_data_ptr_by_class(const uint8_t *p);
uint16_t opcode_len_by_class(const uint8_t *p, uint16_t total);
uint8_t ctl_table_scan_hij_flags(void);
void buf_fill_space_chunked(const uint8_t *p);
void table_scan_400_uv_copy(const uint8_t *p);

void far_write_chunked_100(const uint8_t *p)
{
    uint8_t  buf[100];
    int16_t  rem;
    int16_t  chunk;
    uint16_t dst;
    int16_t  w6;

    _memset(buf, 0, 100);
    rem = *(uint16_t *)(p + 2);
    dst = *(uint16_t *)(p + 4);
    chunk = 100;
    w6 = *(uint16_t *)(p + 6);
    while (rem != 0) {
        if (chunk > rem)
            chunk = rem;
        dma_block_copy_farmem_alt2((uint32_t)dst + far_phys_base,
                     (uint32_t)(uintptr_t)buf + phys_ram_base,
                     (uint32_t)(int32_t)chunk);
        rem = rem - chunk;
        dst = chunk + dst;
    }
    dst = *(uint16_t *)(p + 4);
    buf[0] = *p;
    switch (*p) {
    case 0x49: case 0x5c:
    case 0x88: case 0x89: case 0x8a: case 0x8b: case 0x8c: case 0x8d: case 0x8e: case 0x8f:
    case 0x90: case 0x91: case 0x92: case 0x93: case 0x94: case 0x95: case 0x9a: case 0x9b:
        dma_block_copy_farmem_alt2((uint32_t)dst + far_phys_base,
                     (uint32_t)(uintptr_t)buf + phys_ram_base,
                     (uint32_t)1);
        dma_block_copy_farmem_alt2((uint32_t)dst + far_phys_base,
                     (uint32_t)*(uint16_t *)(p + 8),
                     (uint32_t)(int32_t)w6);
        break;
    }
}

void opcode_buf_load_dispatch(struct opc_rec *p)
{
    uint16_t w6;
    uint16_t w8;

    w8 = p->src;
    w6 = p->len;
    if (w6 != 0) {
        switch (p->cls) {
        case 0x49: case 0x5c:
        case 0x88: case 0x89: case 0x8a: case 0x8b: case 0x8c: case 0x8d: case 0x8e: case 0x8f:
        case 0x90: case 0x91: case 0x92: case 0x93: case 0x94: case 0x95: case 0x9a: case 0x9b:
            far_write_chunked_100((const uint8_t *)p);
            break;
        default:
            memcopy(*(uint8_t *)p->dst, *(uint8_t *)w8, w6);
            if (w6 != p->size)
                _memset((void *)(w6 + p->dst), 0, p->size - w6);
            break;
        }
    } else {
        switch (p->cls) {
        case 0x55: case 0x56:
            table_scan_400_uv_copy(p);
            return;
        case 0x1d:
            w6 = ram_2448;
            break;
        case 0x86:
            w6 = ram_1c3a;
            break;
        case 0x5d: case 0x5e:
            _memset((void *)p->dst, 0, p->size);
            *(uint8_t *)p->dst = p->cls;
            return;
        }
        _memset((void *)p->dst, 0, p->size);
        *(uint8_t *)p->dst = p->cls;
        memcopy(*(uint8_t *)(p->dst + 1), *(uint8_t *)w8, w6);
    }
}

uint16_t crc16_region_dma_chunked(int16_t len, uint16_t src_off, uint16_t dst_off, uint16_t store_flag, uint16_t sel)
{
    uint8_t  buf[100];
    int16_t  chunk;
    uint16_t crc;
    uint32_t ram;
    uint32_t dst;
    uint32_t src;

    chunk = 100;
    ram = (uint32_t)(uintptr_t)buf + phys_ram_base;
    dst = phys_ram_base_arr[sel] + (uint32_t)dst_off;
    src = phys_ram_base_arr[sel] + (uint32_t)src_off;
    crc = 0;
    while (len != 0) {
        if (chunk > len)
            chunk = len;
        dma_block_copy_farmem_alt2(ram, src, (uint32_t)(int32_t)chunk);
        if (crc16_table_calc_accum(chunk, buf, &crc))
            return 1;
        src_off = chunk + src_off;
        len = len - chunk;
    }
    if (store_flag != 0)
        dma_block_copy_farmem_alt2(dst, (uint32_t)(uintptr_t)&crc + phys_ram_base, (uint32_t)2);
    else
        *(uint16_t *)dst_off = crc;
    return 0;
}

void region_chunk_scan(uint16_t p1, uint16_t p2, uint8_t *p3, uint8_t p4)
{
    uint8_t buf[0x64]; uint16_t counter; uint8_t flag; long accum;
    counter = 0x64;
    accum = *(volatile long *)&phys_ram_base + (long)(unsigned)buf;
    flag = 0;
    while (p1 != 0) {
        if ((int16_t)counter > (int16_t)p1)
            counter = p1;
        dma_block_copy_farmem_alt(accum, ((volatile long *)&phys_ram_base)[p4] + (long)p2, (long)(int16_t)counter);
        delay_then_store_byte(buf, &flag, counter);
        p2 = counter + p2;
        p1 -= counter;
    }
    *p3 = flag;
}

uint16_t opcode_buf_read_dispatch(const uint8_t *p, uint16_t q)
{
    uint16_t res;
    uint16_t flag;
    uint16_t a;

    if (q != 0) {
        a = q;
        flag = 0;
    } else {
        a = *(uint16_t *)(p + 4) - 2;
        flag = 1;
    }
    switch (*p) {
    case 0x49: case 0x55: case 0x56: case 0x5c:
    case 0x88: case 0x89: case 0x8a: case 0x8b: case 0x8c: case 0x8d: case 0x8e: case 0x8f:
    case 0x90: case 0x91: case 0x92: case 0x93: case 0x94: case 0x95: case 0x9a: case 0x9b:
        res = crc16_region_dma_chunked(*(uint16_t *)(p + 2), *(uint16_t *)(p + 4), a, flag, 1);
        break;
    default:
        res = crc16_table_calc(*(uint16_t *)(p + 2), *(uint16_t *)(p + 4), a);
        break;
    }
    return res;
}

void opcode_flag_byte_set(const uint8_t *p, uint8_t val)
{
    struct flagbyte *q;
    uint8_t  v;

    switch (*p) {
    case 0x49: case 0x55: case 0x56: case 0x5c:
    case 0x88: case 0x89: case 0x8a: case 0x8b: case 0x8c: case 0x8d: case 0x8e: case 0x8f:
    case 0x90: case 0x91: case 0x92: case 0x93: case 0x94: case 0x95: case 0x9a: case 0x9b:
        dma_block_copy_farmem_alt2((uint32_t)(uintptr_t)&v + phys_ram_base,
                     (uint32_t)(uint16_t)(*(uint16_t *)(p + 4) - 3) + far_phys_base,
                     (uint32_t)1);
        if (val)
            v |= val;
        else
            v = 0;
        dma_block_copy_farmem_alt2((uint32_t)(uint16_t)(*(uint16_t *)(p + 4) - 3) + far_phys_base,
                     (uint32_t)(uintptr_t)&v + phys_ram_base,
                     (uint32_t)1);
        break;
    default:
        q = (struct flagbyte *)(*(uint16_t *)(p + 4) - 3);
        if (val)
            q->b |= val;
        else
            q->b = 0;
        break;
    }
}

uint8_t opcode_data_ptr_by_class(const uint8_t *p)
{
    uint8_t v;

    switch (*p) {
    case 0x49: case 0x55: case 0x56: case 0x5c:
    case 0x88: case 0x89: case 0x8a: case 0x8b: case 0x8c: case 0x8d: case 0x8e: case 0x8f:
    case 0x90: case 0x91: case 0x92: case 0x93: case 0x94: case 0x95: case 0x9a: case 0x9b:
        dma_block_copy_farmem_alt2((uint32_t)(uintptr_t)&v + phys_ram_base,
                     (uint32_t)*(uint16_t *)(p + 4) + far_phys_base,
                     (uint32_t)1);
        break;
    default:
        v = *(uint8_t *)*(uint16_t *)(p + 4);
        break;
    }
    return v;
}

uint16_t opcode_len_by_class(const uint8_t *p, uint16_t total)
{
    uint16_t v;

    switch (*p) {
    case 0x49: case 0x55: case 0x56: case 0x5c:
    case 0x88: case 0x89: case 0x8a: case 0x8b: case 0x8c: case 0x8d: case 0x8e: case 0x8f:
    case 0x90: case 0x91: case 0x92: case 0x93: case 0x94: case 0x95: case 0x9a: case 0x9b:
        dma_block_copy_farmem_alt2((uint32_t)(uintptr_t)&v + phys_ram_base,
                     (uint32_t)(uint16_t)(*(uint16_t *)(p + 4) - 3 + 1) + far_phys_base,
                     (uint32_t)2);
        break;
    default:
        v = *(uint16_t *)(*(uint16_t *)(p + 4) - 3 + 1);
        break;
    }
    return total - v;
}

uint8_t ctl_table_scan_hij_flags(void)
{
    struct ctl_ent *p;
    uint16_t a;
    uint16_t i;
    uint8_t  v;
    uint8_t  flags;

    flags = 0;
    for (p = ncc_rec_tab_a_ctl_ent; (uint16_t)p < ncc_rec_tab_a_end_w; p++) {
        a = p->ref - 3;
        v = *(uint8_t *)a;
        if (p->type == 0x48 && v == 0)
            flags |= 1;
        else if (p->type == 0x49 && v == 0)
            flags |= 2;
        else if (p->type == 0x4a && v == 0)
            flags |= 4;
    }
    for (i = 0, p = ncc_rec_tab_b_ctl_ent; i < ncc_rec_tab_b_count; p++, i++) {
        a = p->ref - 3;
        dma_block_copy_farmem_alt2((uint32_t)(uintptr_t)&v + phys_ram_base,
                     (uint32_t)a + far_phys_base,
                     (uint32_t)1);
        if (p->type == 0x48 && v == 0)
            flags |= 1;
        else if (p->type == 0x49 && v == 0)
            flags |= 2;
        else if (p->type == 0x4a && v == 0)
            flags |= 4;
    }
    return flags;
}

void buf_fill_space_chunked(const uint8_t *p)
{
    uint8_t  buf[100];
    uint16_t dst;
    uint16_t rem;
    int16_t  chunk;

    _memset(buf, 0x20, 100);
    rem = *(uint16_t *)(p + 2);
    dst = *(uint16_t *)(p + 4);
    chunk = 100;
    while (rem != 0) {
        if (chunk > (int16_t)rem)
            chunk = rem;
        dma_block_copy_farmem_alt2((uint32_t)dst + far_phys_base,
                     (uint32_t)(uintptr_t)buf + phys_ram_base,
                     (uint32_t)(int32_t)chunk);
        rem -= chunk;
        dst = chunk + dst;
    }
}

void table_scan_400_uv_copy(const uint8_t *p)
{
    uint16_t i;
    uint16_t k;
    uint8_t  cls;

    buf_fill_space_chunked(p);
    cls = *p;
    dma_block_copy_farmem_alt2((uint32_t)*(uint16_t *)(p + 4) + far_phys_base,
                 (uint32_t)(uintptr_t)&cls + phys_ram_base,
                 (uint32_t)1);
    for (i = 0; i < 400; i++) {
        switch (*p) {
        case 0x55:
            k = 0;
            prompt_en_record_copy(table_entry_scratch_20, i);
            break;
        case 0x56:
            k = 1;
            table_entry_copy_20x20(table_entry_scratch_20, i);
            break;
        }
        dma_block_copy_farmem_alt2((uint32_t)(uint16_t)(k * 8004 + 0x9d83 + 1 + 1 + 1 + 1 + i * 20) + far_phys_base,
                     phys_ram_base + (uint32_t)0x985d,
                     (uint32_t)20);
    }
}
