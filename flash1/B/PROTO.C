/* PROTO.C -- from src/flash1/dl_b/dlb_proto.c */
#pragma SEG(CONST,CODE)
/* Download Appl 0.95 (image B): download agent -- block CRC table, block bitmap, session record,
 * flash block writes.  First part of the protocol module (its literal pool sits at 42ce). */
#include <STDINT.H>
#include <string.h>
#include "DLSESSIO.H"   /* dl_progress_t, the dl_nv_* block, the CRC table cells, routines of the other modules */

/* display module */
extern void display_puts_pad_to(char *s, uint8_t pos, uint8_t last);
extern const char hex_digits[16];
extern const char dl_dla_page[2];

/* other modules of this image */
extern void dl_far_memcpy(uint8_t bank, uint16_t off, uint16_t len, uint8_t *dst);   /* copy from a bank window */
extern void dl_sector_erase(uint32_t phys, uint8_t code);
extern void dl_xm_init(void);
extern void dl_xm_idle(void);
extern void dl_ver_x13_copy(char *tag);
extern void dl_progress_seal(dl_progress_t *p);
extern uint16_t dl_block_copy_in(uint16_t a, uint32_t base, uint32_t len);
extern void dl_image_to_ram(uint16_t off, uint8_t *buf, uint32_t len);
extern void eecfg_read_blk30(char *tag);
extern void eecfg_write_blk30(char *tag);
extern void dl_block_read_4k(uint32_t addr);
extern uint8_t eecfg_read_byte74(uint8_t *p);
extern void eecfg_read_dla_sel(uint8_t *p);
extern uint8_t dl_ram_block_program(uint8_t *buf, uint16_t off, uint8_t bank, uint16_t len, uint8_t hi);
extern uint32_t dl_crc_table_phys;               /* physical address of the block CRC table record (0xBF000) */
extern uint8_t bank_window[];                 /* logical 5000: the 0x3000-byte bank window */

/* literal pool of this module (42ce..; the 16 named strings are in dlb_strings_42cf.asm) */
extern char dl_str_empty[];                  /* "" */
extern char dl_str_call_back[];
extern char dl_str_dla1_active[];
extern char dl_str_dla2_active[];
extern char dl_str_calc[];
extern char dl_str_comp[];
extern char dl_str_ver[];
extern char dl_str_corrupted[];
extern char dl_str_crc_diff[];
extern char dl_str_recover_flash[];
extern char dl_str_restore_block[];
extern char dl_str_write_crc_tbl[];
extern char dl_str_updt_crc_tbl[];
extern char dl_str_write_clean_seg[];
extern char dl_str_check_n_write_segm[];
extern char dl_str_write_block[];
extern char dl_str_write_failed[];

/* dl_nv_* block fields not declared in dl_session.h */
extern uint8_t dl_nv_f28[5];                  /* 8028 */
extern uint8_t dl_nv_f2d[7];                  /* 802d */
extern uint8_t dl_nv_f38[7];                  /* 8038 */
extern uint8_t dl_nv_f44;                     /* 8044 */
extern uint8_t dl_nv_block_bits[0x20];        /* 8046: one bit per 4 KB block, application-side copy */
extern char dl_nv_tag_a_saved[4];             /* 8075: last dl_nv_tag_a */
extern uint8_t dl_settings_tail_image[6];     /* 807e */

/* download-agent RAM not declared in dl_session.h */
extern uint8_t dl_block_buf[0x1000];          /* e0da: one 4 KB block (dl_blocks.c) */
/* this module's block-bit cells (f0db-f11e), listed from the highest address down (see dl_session.h: the compiler emits
 * a module's uninitialised definitions in the reverse of their first declaration); the CRC tables and the saved
 * progress record (f11f-f53e) follow, declared in dl_session.h */
#pragma SEG(BSS,RAM_F0DB)
uint16_t dl_block_bits_copy_check;            /* f11d */
uint8_t  dl_block_bits_copy[0x20];            /* f0fd */
uint16_t dl_block_bits_check;                 /* f0fb */
uint8_t  dl_block_bits[0x20];                 /* f0db: one bit per 4 KB block (set = block still to do) */
#pragma SEG(BSS,BSS)
uint16_t dl_crc_table_copy[0x100];            /* f11f */
uint16_t dl_crc_table_copy_crc;               /* f31f */
uint16_t dl_crc_table[0x100];                 /* f321 */
uint16_t dl_crc_table_crc;                    /* f521 */
uint8_t  dl_crc_table_ok;                     /* f523 */
uint8_t  dl_crc_table_ok2;                    /* f524 */
dl_progress_t dl_progress_saved;              /* f525 */

/* status message body built from the dl_nv_* block */
struct dl_msg {
    uint8_t  type;                            /* +00 */
    uint8_t  phase;                           /* +01 */
    uint8_t  f02[5];                          /* +02 */
    uint8_t  f07[7];                          /* +07 */
    uint8_t  tag_a[4];                        /* +0e */
    uint8_t  f12[7];                          /* +12 */
    uint8_t  tag_b[4];                        /* +19 */
    uint8_t  f1d[6];                          /* +1d */
    uint8_t  f23;                             /* +23 */
    uint8_t  f24;                             /* +24 */
    uint8_t  bits[0x20];                      /* +25 */
};

uint8_t fmt_u32_radix(char *buf, uint32_t val, uint8_t radix);
void display_label_u32(char *label, uint32_t val, uint8_t fmt, uint8_t top);
void phys_to_bank_window(uint32_t phys, uint16_t *off, uint8_t *bank);
void dl_flash_write_block(uint8_t *buf, uint32_t addr, uint16_t len);
uint8_t dl_crc_table_load(uint8_t mode);
void dl_nv_tag_a_refresh(void);
void dl_page_bit_set(uint32_t base, uint32_t addr);
void dl_crc_table_update(uint32_t addr, uint16_t crc);
void dl_block_bit_clear(uint32_t addr);
uint8_t dl_block_bits_all_clear(void);
void dl_msg_fill_status(struct dl_msg *m);
void dl_u32_seg_base_store(uint32_t v, uint32_t *dst);
void dl_blocks_write_clean(uint32_t base);
uint8_t dl_block_is_erased(uint32_t base, uint16_t i);

void display_clear(void)
{
    display_puts_pad_to(dl_str_empty, 0, 0x13);
    display_puts_pad_to(dl_str_empty, 0x14, 0x27);
}

/* Write val in the given radix into buf (NUL-terminated); returns the digit count. */
uint8_t fmt_u32_radix(char *buf, uint32_t val, uint8_t radix)
{
    uint8_t digit;
    uint8_t i;
    uint8_t tmp;
    uint8_t len;
    char *p;

    len = 0;
    p = buf;
    do {
        digit = val % radix;
        *p++ = hex_digits[digit];
        val /= radix;
        len++;
    } while (val != 0);
    *p = 0;
    p = buf;
    for (i = 0; i < len / 2; i++) {
        tmp = p[i];
        p[i] = p[len - (i + 1)];
        p[len - (i + 1)] = tmp;
    }
    return len;
}

/* label followed by val in decimal (fmt bits 1+3), '/' and hex (fmt bit 4), on line 1 (top != 0) or 2. */
void display_label_u32(char *label, uint32_t val, uint8_t fmt, uint8_t top)
{
    uint8_t pos;
    char buf[20];
    uint8_t len;

    len = strlen(label);
    memcpy(buf, label, len);
    if ((fmt & 0x0a) == 0x0a) {
        len += fmt_u32_radix(buf + len, val, 10);
        if ((fmt & 0x10) == 0x10)
            buf[len++] = '/';
    }
    if ((fmt & 0x10) == 0x10)
        len += fmt_u32_radix(buf + len, val, 16);
    if (top)
        pos = 0;
    else
        pos = 0x14;
    display_puts_pad_to(buf, pos, pos + 0x13);
}

/* "Call back:  H:MM:SS" on line 2 from a second count. */
void display_callback_time(uint32_t secs)
{
    uint32_t hours;
    uint8_t mins;
    uint8_t sec;
    uint16_t len;
    char buf[21];
    char *label;

    label = dl_str_call_back;
    sec = secs % 60;
    mins = (secs / 60) % 60;
    hours = secs / 3600;
    len = strlen(label);
    memcpy(buf, label, len);
    buf[len++] = hex_digits[(uint8_t)(hours / 10)];
    buf[len++] = hex_digits[(uint8_t)(hours % 10)];
    buf[len++] = ':';
    buf[len++] = hex_digits[mins / 10];
    buf[len++] = hex_digits[mins % 10];
    buf[len++] = ':';
    buf[len++] = hex_digits[sec / 10];
    buf[len++] = hex_digits[sec % 10];
    buf[len++] = 0;
    display_puts_pad_to(buf, 0x14, 0x27);
}

/* Load the block CRC table (512 B + CRC) from flash into the two RAM copies; mode 0 = unconditional.
 * Returns 1 when a valid table is in RAM. */
uint8_t dl_crc_table_load(uint8_t mode)
{
    uint16_t off;
    uint8_t bank;
    uint16_t c_mirror;
    uint16_t c_tbl;
    uint8_t spare;
    char tag_a[4];

    display_clear();
    dl_ver_x13_copy(tag_a);
    spare = 0;
    if (dl_nv_alt == 0)
        display_puts_pad_to(dl_str_dla1_active, 0, 0x13);
    else
        display_puts_pad_to(dl_str_dla2_active, 0, 0x13);
    display_puts_pad_to(tag_a, 0x14, 0x27);
    if (mode == 0) {
        phys_to_bank_window(dl_crc_table_phys, &off, &bank);
        dl_far_memcpy(bank, off, 0x202, dl_crc_table);
        memcpy(dl_crc_table_copy, dl_crc_table, 0x202);
        dl_crc_table_ok = dl_crc_table_ok2 = 1;
        return 1;
    }
    c_mirror = dl_crc16_far(0, dl_crc_table_copy, 0x200, 0);
    c_tbl = dl_crc16_far(0, dl_crc_table, 0x200, 0);
    if (c_tbl == dl_crc_table_crc) {
        if (dl_crc_table_ok2 == 1) {
            if (c_mirror != c_tbl) {
                memcpy(dl_crc_table_copy, dl_crc_table, 0x202);
                dl_crc_table_ok = 1;
            }
            return 1;
        }
    }
    if (c_mirror == dl_crc_table_copy_crc) {
        if (dl_crc_table_ok == 1) {
            memcpy(dl_crc_table, dl_crc_table_copy, 0x202);
            dl_crc_table_ok2 = 1;
            return 1;
        }
    }
    dl_crc_table_ok = dl_crc_table_ok2 = 0;
    phys_to_bank_window(dl_crc_table_phys, &off, &bank);
    dl_far_memcpy(bank, off, 0x202, dl_crc_table);
    c_tbl = dl_crc16_far(0, dl_crc_table, 0x200, 0);
    c_mirror = dl_crc_table_crc;
    if (c_mirror == c_tbl) {
        memcpy(dl_crc_table_copy, dl_crc_table, 0x202);
        if (mode == 0) {
            dl_crc_table_ok = dl_crc_table_ok2 = 1;
            return 1;
        }
    }
    return 0;
}

/* Keep the two session records consistent; returns 1 when one of them was valid. */
uint8_t dl_progress_sync(void)
{
    uint16_t c_sess;
    uint16_t c_mirror;

    c_sess = dl_crc16_far(0, (uint8_t *)&dl_progress, 0x18, 0);
    c_mirror = dl_crc16_far(0, (uint8_t *)&dl_progress_saved, 0x18, 0);
    if (c_sess == dl_progress.crc) {
        if (c_mirror != dl_progress_saved.crc)
            dl_progress_saved = dl_progress;
        return 1;
    }
    if (c_mirror == dl_progress_saved.crc) {
        dl_progress = dl_progress_saved;
        return 1;
    }
    dl_progress.addr2 = 0;
    dl_progress.active = 0;
    dl_progress.state = 0;
    dl_progress_seal(&dl_progress);
    return 0;
}

/* Keep the two block bitmaps consistent; falls back to the application's copy. */
uint8_t dl_block_bits_sync(void)
{
    uint16_t c_bits;
    uint16_t c_copy;

    c_bits = dl_crc16_far(0, dl_block_bits, 0x20, 0);
    c_copy = dl_crc16_far(0, dl_block_bits_copy, 0x20, 0);
    if (c_bits == dl_block_bits_check) {
        if (c_copy != dl_block_bits_copy_check)
            memcpy(dl_block_bits_copy, dl_block_bits, 0x20);
        return 1;
    }
    if (c_copy == dl_block_bits_copy_check) {
        memcpy(dl_block_bits, dl_block_bits_copy, 0x20);
        return 1;
    }
    memcpy(dl_block_bits, dl_nv_block_bits, 0x20);
    dl_block_bits_check = dl_crc16_far(0, dl_block_bits, 0x20, 0);
    memcpy(dl_block_bits_copy, dl_block_bits, 0x20);
    dl_block_bits_copy_check = dl_block_bits_check;
    return 0;
}

void dl_block_bits_clear(void)
{
    int i;

    for (i = 0; i < 0x20; i++)
        dl_block_bits[i] = 0;
    dl_block_bits_check = dl_crc16_far(0, dl_block_bits, 0x20, 0);
    memcpy(dl_block_bits_copy, dl_block_bits, 0x20);
    dl_block_bits_copy_check = dl_block_bits_check;
}

/* Rebuild the 4-character id; when it changed, save it and re-seal the status block. */
void dl_nv_tag_a_refresh(void)
{
    eecfg_read_blk30(dl_nv_tag_a_saved);
    dl_ver_x13_copy(dl_nv_tag_a);
    if (strncmp(dl_nv_tag_a_saved, dl_nv_tag_a, 4))
        eecfg_write_blk30(dl_nv_tag_a);
    memcpy(dl_nv_tag_a_saved, dl_nv_tag_a, 4);
    dl_nv_crc = dl_crc16_far(0, dl_nv_body, 0x7f, 0);
}

/* Drop the active agent sector and the boot sector from the application's block bitmap; when blocks
 * remain, bring the session and bitmaps up from the status block and return 1, else stage 3. */
uint8_t dl_resume_from_nv(void)
{
    uint8_t idx;
    uint8_t acc;
    uint8_t i;
    uint8_t *p;

    idx = (dl_dla_page[dl_nv_alt] >> 3) & 0x1f;
    dl_nv_block_bits[idx] = 0;
    dl_nv_block_bits[idx + 1] = 0;
    dl_nv_block_bits[0x18] = 0;
    dl_nv_block_bits[0x19] = 0;
    dl_nv_crc = dl_crc16_far(0, dl_nv_body, 0x7f, 0);
    i = 0;
    acc = 0;
    p = dl_nv_block_bits;
    while (i < 0x20) {
        acc |= *p++;
        i++;
    }
    if (acc) {
        eecfg_read_dla_sel(&dl_nv_alt);
        eecfg_read_byte74(&dl_target_region);
        dl_crc_table_load(0);
        dl_progress.addr2 = 0;
        dl_progress.active = 0;
        dl_progress.state = 0;
        dl_progress_seal(&dl_progress);
        memcpy(dl_block_bits, dl_nv_block_bits, 0x20);
        dl_block_bits_check = dl_crc16_far(0, dl_block_bits, 0x20, 0);
        memcpy(dl_block_bits_copy, dl_block_bits, 0x20);
        dl_block_bits_copy_check = dl_block_bits_check;
        dl_nv_tag_a_refresh();
        return 1;
    }
    dl_nv_result = 3;
    dl_nv_crc = dl_crc16_far(0, dl_nv_body, 0x7f, 0);
    return 0;
}

/* Walk the 4 KB blocks below the CRC table record and those of the inactive agent sector:
 * flags 1 = compute CRCs, 2 = compare with the mirror ("CRC diff:"), 4 = compare the flash table
 * with the RAM table ("Corrupted:"); differing blocks are flagged in dl_block_bits.
 * Returns 1 when any block is flagged. */
uint8_t dl_crc_table_scan(uint8_t flags)
{
    uint32_t addr;
    uint16_t off;
    uint16_t crc;
    uint8_t bank;
    uint16_t idx;
    uint32_t end;
    uint16_t *pm;
    uint16_t *pt;
    char buf[20];
    uint8_t len;

    addr = 0;
    end = dl_crc_table_phys;
    idx = (addr >> 12) & 0xff;
    len = 0;
    if (flags & 1) {
        memcpy(buf + len, dl_str_calc, 5);
        len += 5;
    }
    if (flags & 2) {
        memcpy(buf + len, dl_str_comp, 5);
        len += 5;
    }
    if (flags & 4) {
        memcpy(buf + len, dl_str_ver, 4);
        len += 4;
    }
    if (flags & 4) {
        phys_to_bank_window(dl_crc_table_phys, &off, &bank);
        dl_far_memcpy(bank, off, 0x202, dl_crc_table_copy);
    }
    pm = &dl_crc_table_copy[idx];
    pt = &dl_crc_table[idx];
    while (addr < end) {
        dl_wdog_strobe();
        if (flags & 1) {
            phys_to_bank_window(addr, &off, &bank);
            crc = dl_crc16_far(bank, off, 0x1000, (uint8_t)(addr >> 16));
        } else {
            crc = *pt;
        }
        fmt_u32_radix(buf + len, idx, 10);
        display_puts_pad_to(buf, 0, 0x13);
        if (flags & 6) {
            if (crc != *pm) {
                if (flags & 4)
                    display_puts_pad_to(dl_str_corrupted, 0x14, 0x1f);
                else
                    display_puts_pad_to(dl_str_crc_diff, 0x14, 0x1f);
                display_puts_pad_to(buf + len, 0x20, 0x27);
                dl_block_bits[(uint8_t)((idx >> 3) & 0x1f)] |= 1 << (idx & 7);
            }
        } else {
            *pm = crc;
        }
        idx++;
        addr += 0x1000;
        pm++;
        pt++;
    }
    if (dl_nv_alt) {
        addr = dl_dla_page[0];
        idx = dl_dla_page[0];
    } else {
        addr = dl_dla_page[1];
        idx = dl_dla_page[1];
    }
    pm = &dl_crc_table_copy[idx];
    pt = &dl_crc_table[idx];
    addr = addr << 12;
    end = addr + 0x10000L;
    while (addr < end) {
        dl_wdog_strobe();
        if (flags & 1) {
            if ((addr >> 16) == 0x0d) {
                phys_to_bank_window(addr - 0xd0000L, &off, &bank);
                crc = dl_crc16_far(bank, off, 0x1000, 0x0d);
            } else {
                phys_to_bank_window(addr, &off, &bank);
                crc = dl_crc16_far(bank, off, 0x1000, (uint8_t)(addr >> 16));
            }
        } else {
            crc = *pt;
        }
        fmt_u32_radix(buf + len, idx, 10);
        display_puts_pad_to(buf, 0, 0x13);
        if (flags & 6) {
            if (crc != dl_crc_table_copy[idx]) {
                if (flags & 4)
                    display_puts_pad_to(dl_str_corrupted, 0x14, 0x1f);
                else
                    display_puts_pad_to(dl_str_crc_diff, 0x14, 0x1f);
                display_puts_pad_to(buf + len, 0x20, 0x27);
                dl_block_bits[(uint8_t)((idx >> 3) & 0x1f)] |= 1 << (idx & 7);
            }
        } else {
            *pm = crc;
        }
        addr += 0x1000;
        idx++;
        pm++;
        pt++;
    }
    if (flags & 2) {
        idx = (dl_dla_page[dl_nv_alt] >> 3) & 0x1f;
        dl_nv_block_bits[idx] = 0;
        dl_nv_block_bits[idx + 1] = 0;
        dl_nv_block_bits[0x18] = 0;
        dl_nv_block_bits[0x19] = 0;
        dl_block_bits_check = dl_crc16_far(0, dl_block_bits, 0x20, 0);
        memcpy(dl_block_bits_copy, dl_block_bits, 0x20);
        dl_block_bits_copy_check = dl_block_bits_check;
    }
    return !dl_block_bits_all_clear();
}

void dl_progress_reset(void)
{
    dl_progress.addr2 = 0;
    dl_progress.active = 0;
    dl_progress.state = 0;
    dl_progress_seal(&dl_progress);
}

void dl_progress_enter_state9(void)
{
    dl_sector_erase(dl_progress.addr2, 8);
    dl_progress.state = 9;
    dl_progress_seal(&dl_progress);
}

/* Write the received block when its CRC matches the announced one; state 0x0c. */
void dl_block_commit(void)
{
    uint16_t crc;

    crc = dl_crc16_far(0, dl_progress.rx_ptr, 0x1000, 0);
    if (crc == dl_progress.blk_crc) {
        display_puts_pad_to(dl_str_recover_flash, 0, 0x13);
        dl_flash_write_block(dl_progress.rx_ptr, dl_progress.addr, 0x1000);
        dl_page_bit_set(dl_progress.addr2, dl_progress.addr);
        dl_crc_table_update(dl_progress.addr, dl_progress.blk_crc);
        dl_block_bit_clear(dl_progress.addr);
    }
    dl_progress.state = 0x0c;
    dl_progress_seal(&dl_progress);
}

/* Re-write every block of the current segment not received this session whose copy still matches
 * the CRC table; then clear the session. */
void dl_blocks_restore(void)
{
    uint32_t addr;
    uint16_t m;
    uint16_t crc;
    uint32_t phys;

    addr = 0;
    m = 1;
    while (addr < 0x10000L) {
        if ((dl_progress.page_bitmap & m) == 0) {
            dl_wdog_strobe();
            phys = dl_progress.addr2 + addr;
            dl_image_to_ram((uint16_t)addr, dl_block_buf, 0x1000L);
            crc = dl_crc16_far(0, dl_block_buf, 0x1000, 0);
            if (dl_crc_table[(uint8_t)((phys >> 12) & 0xff)] == crc) {
                display_label_u32(dl_str_restore_block, phys >> 12, 0x1a, 1);
                dl_flash_write_block(dl_block_buf, phys, 0x1000);
            }
        }
        addr += 0x1000;
        m <<= 1;
    }
    dl_progress.page_bitmap = 0;
    dl_progress.addr2 = 0;
    dl_progress.active = 0;
    dl_progress.state = 0;
    dl_progress_seal(&dl_progress);
}

void dl_progress_enter_state14(uint8_t arg)
{
    dl_u32_seg_base_store(dl_crc_table_phys, &dl_progress.addr2);
    dl_progress.state = 0x0e;
    dl_progress_seal(&dl_progress);
    dl_block_copy_in(0, dl_progress.addr2, 0x10000L);
}

void dl_progress_step15(uint8_t arg)
{
    dl_u32_seg_base_store(dl_crc_table_phys, &dl_progress.addr2);
    dl_sector_erase(dl_progress.addr2, 0x0f);
}

void dl_progress_noop(uint8_t arg)
{
}

/* State 0x11: the CRC table record becomes the destination; arg 1 writes it to flash. */
void dl_crc_table_write(uint8_t arg)
{
    dl_progress.addr = dl_crc_table_phys;
    dl_page_bit_set(dl_progress.addr2, dl_progress.addr);
    dl_progress.state = 0x11;
    dl_progress_seal(&dl_progress);
    if (arg == 1) {
        display_puts_pad_to(dl_str_write_crc_tbl, 0, 0x13);
        dl_flash_write_block(dl_crc_table, dl_crc_table_phys, 0x202);
    }
}

void dl_progress_enter_state18(uint8_t arg)
{
    dl_progress.state = 0x12;
    dl_progress_seal(&dl_progress);
    dl_blocks_write_clean(dl_progress.addr2);
}

/* Store the CRC of the block at addr in the table, re-seal and mirror it. */
void dl_crc_table_update(uint32_t addr, uint16_t crc)
{
    uint16_t idx;

    idx = (addr >> 12) & 0xff;
    dl_crc_table[idx] = crc;
    dl_crc_table_crc = dl_crc16_far(0, dl_crc_table, 0x200, 0);
    memcpy(dl_crc_table_copy, dl_crc_table, 0x202);
    display_label_u32(dl_str_updt_crc_tbl, idx, 0x1a, 0);
}

/* Clear the bitmap bit of the block at addr, re-seal and mirror the bitmap. */
void dl_block_bit_clear(uint32_t addr)
{
    uint8_t m;
    uint8_t i;

    m = 1 << (uint8_t)((addr >> 12) & 7);
    i = (addr >> 15) & 0x1f;
    dl_block_bits[i] &= ~m;
    dl_block_bits_check = dl_crc16_far(0, dl_block_bits, 0x20, 0);
    memcpy(dl_block_bits_copy, dl_block_bits, 0x20);
    dl_block_bits_copy_check = dl_block_bits_check;
}

uint8_t dl_block_bits_all_clear(void)
{
    uint8_t i;

    for (i = 0; i < 0x20; i++) {
        if (dl_block_bits[i])
            return 0;
    }
    return 1;
}

/* Status-block fields into a message body. */
void dl_msg_fill_status(struct dl_msg *m)
{
    m->type = 0;
    m->phase = dl_nv_phase;
    memcpy(m->f02, dl_nv_f28, 5);
    memcpy(m->f07, dl_nv_f2d, 7);
    memcpy(m->tag_a, dl_nv_tag_a, 4);
    memcpy(m->f12, dl_nv_f38, 7);
    memcpy(m->tag_b, dl_nv_tag_b, 4);
    memcpy(m->f1d, dl_settings_tail_image, 6);
}

/* Status message with the block bitmap; returns its length. */
uint8_t dl_msg_build_status_bits(struct dl_msg *m)
{
    dl_msg_fill_status(m);
    m->f23 = dl_nv_f44;
    m->f24 = dl_nv_retries;
    memcpy(m->bits, dl_block_bits, 0x20);
    return 0x45;
}

/* Status message of type 4; returns its length. */
uint8_t dl_msg_build_type4(struct dl_msg *m)
{
    dl_msg_fill_status(m);
    m->phase = 4;
    return 0x23;
}

uint16_t dl_dial_put_8(void)
{
    uint16_t r;
    uint8_t *p;

    p = (uint8_t *)dl_dial_pos;
    *p = 8;
    r = 1;
    return r;
}

/* *dst = the 64 KB segment base of v. */
void dl_u32_seg_base_store(uint32_t v, uint32_t *dst)
{
    *dst = v & 0xff0000L;
}

/* Set the page bit of the block at addr (relative to the segment base) in the progress record. */
void dl_page_bit_set(uint32_t base, uint32_t addr)
{
    uint8_t bit;

    bit = (addr - base) >> 12;
    dl_progress.page_bitmap |= 1 << bit;
}

/* Write every block of the segment at base that was not received from the block buffer source. */
void dl_blocks_write_clean(uint32_t base)
{
    uint8_t i;
    uint16_t off;
    uint16_t m;

    i = 0;
    m = 1;
    while (i < 0x10) {
        if ((dl_progress.page_bitmap & m) == 0) {
            off = i << 12;
            display_label_u32(dl_str_write_clean_seg, (off + base) >> 12, 0x0a, 1);
            dl_image_to_ram(off, dl_block_buf, 0x1000L);
            dl_flash_write_block(dl_block_buf, off + base, 0x1000);
        }
        i++;
        m <<= 1;
    }
    dl_progress.page_bitmap = 0;
}

/* 1 when block i of the segment at base reads as all 0xff. */
uint8_t dl_block_is_erased(uint32_t base, uint16_t i)
{
    uint16_t k;
    uint8_t *p;

    dl_block_read_4k((i << 12) + base);
    p = dl_block_buf;
    k = 0;
    while (k < 0x1000) {
        if (*p++ != 0xff)
            return 0;
        k++;
    }
    return 1;
}

/* Write the blocks of the current segment not received, starting at the first erased one. */
void dl_blocks_check_write(void)
{
    uint8_t i;
    uint16_t off;
    uint16_t m;
    uint8_t first;

    first = 1;
    display_puts_pad_to(dl_str_check_n_write_segm, 0, 0x13);
    for (i = 0, m = 1; i < 0x10; i++, m <<= 1) {
        if ((dl_progress.page_bitmap & m) == 0) {
            if (first) {
                if (dl_block_is_erased(dl_progress.addr2, i) == 0)
                    continue;
            }
            first = 0;
            off = i << 12;
            dl_image_to_ram(off, dl_block_buf, 0x1000L);
            dl_flash_write_block(dl_block_buf, off + dl_progress.addr2, 0x1000);
        }
    }
    dl_progress.page_bitmap = 0;
}

/* Physical address -> (window offset, bank): the banked region 0x5000.. in 0x3000 windows, bank = window * 3. */
void phys_to_bank_window(uint32_t phys, uint16_t *off, uint8_t *bank)
{
    uint32_t t;

    if (phys >= (uint32_t)&bank_window[0]) {
        t = (phys - (uint32_t)&bank_window[0]) / 0x3000;
        t = t * 0x3000;
        *off = phys - t;
        *bank = (t >> 12) & 0xff;
    } else {
        *off = phys;
        *bank = 0;
    }
}

/* Program len bytes at physical addr through the RAM-resident flash routine (3 tries); never the
 * boot sector (0xCxxxx); the agent's own sector D is reached through the reset window. */
void dl_flash_write_block(uint8_t *buf, uint32_t addr, uint16_t len)
{
    uint8_t tries;
    uint16_t off;
    uint8_t bank;

    tries = 0;
    if ((addr & 0xf0000L) != 0xc0000L) {
        if ((addr & 0xf0000L) == 0xd0000L)
            phys_to_bank_window(addr - 0xd0000L, &off, &bank);
        else
            phys_to_bank_window(addr, &off, &bank);
        dl_wdog_strobe();
        display_label_u32(dl_str_write_block, addr >> 12, 0x1a, 0);
        do {
            if (dl_ram_block_program(buf, off, bank, len, (uint8_t)(addr >> 16)))
                return;
            display_label_u32(dl_str_write_failed, addr >> 12, 0x1a, 0);
            tries++;
        } while (tries < 3);
        dl_line_release();
        dl_xm_init();
        dl_xm_idle();
        for (;;)
            ;
    }
}
