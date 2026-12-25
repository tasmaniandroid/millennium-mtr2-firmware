/* CFGSEL.C -- Config selection tables: lookup, pick effective, current code, advance.
 * Window 0f, logical 77D5-7FDD; 26 C function(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_config_sel_needs_advance
	.public	_config_sel_aabd_validate
	.public	_config_sel_table_rebuild
	.public	_config_sel_refresh_state
	.public	_config_sel_load_default
	.public	_config_sel_cycle_next_sel0
	.public	_config_sel_index_lt4
	.public	_config_sel_count_validate
	.public	_config_apply_default_sel
	.public	_config_sel_init_default
#endasm

#include "TYPES.H"
#include "TIMERREQ.H"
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
#include "CRAFT.H"
#include "CARD.H"
#include "APDU.H"
#include "EEPROM.H"
#include "GLOBALS.H"
#include "CFGSEL.H"











struct rs_rec {
    uint8_t flags;
    uint16_t m1;
    uint16_t m3;
    uint16_t m5;
    uint16_t m7;
    uint16_t m9;
    uint8_t (*fn)(void);
};




#include <STRING.H>

/* ---- functions this module calls ---- */
extern void write_pair_21_43_stub(uint8_t out[2]);

/* ---- functions defined in this module ---- */
uint8_t config_sel_table_lookup(uint8_t index, uint16_t sel);
uint8_t config_sel_table_lookup_b(uint8_t index, uint16_t sel);
uint8_t config_sel_bytes_pick(uint8_t mode, uint16_t sel, uint16_t p3, uint16_t p4);
uint8_t config_sel_index_consistent(uint8_t index);
uint8_t config_sel_pick_effective(uint8_t code, uint16_t sel);
uint8_t config_sel_current_code(void);
uint8_t config_sel_needs_advance(void);
void config_sel_refresh_state(void);
uint8_t config_sel_count_allowed(uint8_t arg);
uint8_t config_sel_tbl_self_consist(uint8_t n, uint16_t sel);
uint8_t config_sel_count_validate(void);
uint8_t config_sel_aabd_validate(void);
uint8_t config_sel_index_lt4(uint8_t index);
uint8_t config_sel_index_lt_limit(uint8_t index);
void config_apply_default_sel(void);
void config_sel_cycle_next(uint16_t sel);
void config_sel_init_from_image(uint16_t arg);
uint8_t config_sel_pick_first(uint16_t sel);
void config_sel_mask_set(uint8_t a, uint8_t b);
void config_sel_table_rebuild(void);
void config_sel_load_default(void);
void config_sel_cycle_next_b(void);
void config_sel_cycle_next_sel0(void);
void config_sel_init_b(void);
void config_sel_init_default(void);
uint8_t config_sel_pick_first_b(void);

uint8_t config_sel_table_lookup(uint8_t index, uint16_t sel) { return (sel == 0) ? config_tbl_2f64[index] : cfg_tbl_2f66[index]; }

uint8_t config_sel_table_lookup_b(uint8_t index, uint16_t sel) { return (sel == 0) ? config_tbl_2f7b[index] : cfg_tbl_2f6b[index]; }

uint8_t config_sel_bytes_pick(uint8_t mode, uint16_t sel, uint16_t p3, uint16_t p4)
{
    uint8_t nib, r;
    uint16_t v;
    if (sel == 0)
        v = (config_sel_mask_hi << 8) | config_sel_mask_lo;
    else if (p4 == 0)
        v = (config_image.config_sel_hi_byte << 8) | config_image.config_sel_lo_byte;
    else
        v = (config_sel_byte_hi_aabc << 8) | config_sel_byte_lo_aabb;
    nib = (v >> (mode * 4)) & 0xf;
    if (p3 == 0)
        r = config_sel_table_lookup_b(nib, sel);
    else
        r = nib;
    return r;
}

uint8_t config_sel_index_consistent(uint8_t index)
{
    uint8_t a, b;
    a = config_tbl_2f7b[index];
    b = config_tbl_2f64[a];
    return b == index;
}

uint8_t config_sel_pick_effective(uint8_t code, uint16_t sel)
{
    uint8_t c, d, e;
    c = config_sel_bytes_pick(0, sel, 0, 0);
    d = config_sel_bytes_pick(1, sel, 0, 0);
    e = (sel == 0) ? config_sel_index : config_image.sel_count;
    if (code == c && e == 2)
        return d;
    return c;
}

uint8_t config_sel_current_code(void)
{
    uint8_t a, b;
    a = config_tbl_2f64[config_sel_tbl_index];
    b = cfg_tbl_2f6b[a];
    return b;
}

uint8_t config_sel_needs_advance(void)
{
    uint8_t cur = config_sel_current_code();
    uint8_t eff = config_sel_pick_effective(cur, 1);

    if (cur <= eff)
        return 0;
    return 1;
}

void config_sel_refresh_state(void)
{
    config_sel_changed_flag = config_sel_needs_advance();
    config_sel_msg_current = config_sel_current_code();
}

uint8_t config_sel_count_allowed(uint8_t arg)
{
    if (arg >= 1) {
        if (config_image.magic != 0xa5c4 ||
            config_image.sig1 != 0x5a3b ||
            config_image.sig2 != 0x1f2e)
            return (arg <= 4) ? 1 : 0;
        return (arg <= 2) ? 1 : 0;
    }
    return 0;
}

uint8_t config_sel_tbl_self_consist(uint8_t n, uint16_t sel)
{
    uint8_t a;
    uint8_t i;
    uint8_t b;
    uint8_t c;
    for (i = 0; i < n; i++) {
        a = config_sel_bytes_pick(i, 1, 1, sel);
        b = cfg_tbl_2f6b[a];
        c = cfg_tbl_2f66[b];
        if (c != a) return 0;
    }
    return 1;
}

uint8_t config_sel_count_validate(void)
{
    uint8_t r, n;
    n = config_image.sel_count & 7;
    if (config_sel_count_allowed(n)) {
        r = config_sel_tbl_self_consist(n, 0);
        return r;
    }
    return 0;
}

uint8_t config_sel_aabd_validate(void)
{
    uint8_t r, n;
    n = config_sel_aabd & 7;
    if (n >= 1 && n <= 4) {
        r = config_sel_tbl_self_consist(n, 1);
        return r;
    }
    return 0;
}

/* 7b2e */ uint8_t config_sel_index_lt4(uint8_t index) { return (index < 4) ? 1 : 0; }

/* 7b45 */ uint8_t config_sel_index_lt_limit(uint8_t index) { return (index < config_sel_limit_2f6a) ? 1 : 0; }

void config_apply_default_sel(void)
{
    uint8_t def[2];

    config_image.sel_count &= 0xf0;
    if (config_image.magic != CONFIG_SIG0 ||
        config_image.sig1 != CONFIG_SIG1 ||
        config_image.sig2 != CONFIG_SIG2)
        config_image.sel_count |= 4;
    else
        config_image.sel_count |= 1;

    write_pair_21_43_stub(def);   /* stub 43ae(&def): out[0] -> +0x7c, out[1] -> +0x75 */
    ((uint8_t *)&config_image)[0x7c] = def[0];   /* IX-2 -> ram:9788 */
    ((uint8_t *)&config_image)[0x75] = def[1];   /* IX-1 -> ram:9781 */
    config_sel_table_rebuild();
}

void config_sel_cycle_next(uint16_t sel)
{
    uint8_t cur;
    uint8_t i;
    uint8_t next;
    uint8_t found;
    uint8_t n;
    if (sel == 0) {
        cur = config_sel_tbl_index;
        n = config_sel_index;
    } else {
        cur = config_sel_msg_current;
        n = config_image.sel_count & 7;
    }
    if (sel == 1) {
        if (cur >= config_sel_pick_effective(cur, 1))
            config_sel_changed_flag = 0;
        else
            config_sel_changed_flag = 1;
    }
    found = 0;
    i = 0;
    do {
        if (config_sel_bytes_pick(i, sel, 0, 0) == cur)
            found = 1;
        else
            i++;
    } while (!found && i < n);
    if (!found) {
        next = config_sel_bytes_pick(0, sel, 0, 0);
    } else {
        if (++i == n)
            i = 0;
        next = config_sel_bytes_pick(i, sel, 0, 0);
    }
    if (sel == 0)
        config_sel_tbl_index = next;
    else
        config_sel_msg_current = next;
}

void config_sel_init_from_image(uint16_t arg)
{
    uint8_t b;
    uint8_t old;
    old = config_image.sel_count;
    if (arg == 0) {
        config_sel_tbl_index = config_sel_bytes_pick(0, 0, 0, 0);
    } else {
        config_sel_msg_current = config_sel_bytes_pick(0, 1, 0, 0);
        b = config_sel_bytes_pick(1, 1, 0, 0);
        if (old == 1 || config_sel_msg_current <= b)
            config_sel_changed_flag = 0;
        else
            config_sel_changed_flag = 1;
    }
}

uint8_t config_sel_pick_first(uint16_t sel)
{
    uint8_t r = config_sel_bytes_pick(0, sel, 0, 0);
    return r;
}

void config_sel_mask_set(uint8_t a, uint8_t b)
{
    switch (a) {
    case 0: config_sel_mask_lo |= b; break;
    case 1: config_sel_mask_lo = config_sel_mask_lo | (b << 4); break;
    case 2: config_sel_mask_hi |= b; break;
    case 3: config_sel_mask_hi = config_sel_mask_hi | (b << 4); break;
    }
}

void config_sel_table_rebuild(void)
{
    uint8_t n;
    uint8_t a;
    uint8_t b;
    uint8_t i;
    uint8_t flag;
    config_sel_index = 0;
    config_sel_mask_lo = 0;
    config_sel_mask_hi = 0;
    i = 0;
    flag = 0;
    n = config_image.sel_count & 7;
    if (!(config_image.magic == 0xa5c4 && config_image.sig1 == 0x5a3b && config_image.sig2 == 0x1f2e)) {
        for (config_sel_index = 0; config_sel_index < config_sel_limit_2f6a; config_sel_index++)
            config_sel_mask_set(config_sel_index, config_tbl_2f64[config_sel_index]);
        return;
    }
    do {
        a = config_sel_bytes_pick(i, 1, 1, 0);
        b = config_sel_bytes_pick(i, 1, 0, 0);
        if (config_sel_index_consistent(a)) {
            if (!flag || b) {
                config_sel_mask_set(config_sel_index, a);
                config_sel_index++;
                if (!b)
                    flag = 1;
            }
        } else {
            if (!flag) {
                config_sel_mask_set(config_sel_index, config_sel_table_lookup(0, 0));
                config_sel_index++;
                flag = 1;
            }
        }
        i++;
    } while (--n);
}

void config_sel_load_default(void)
{
    uint8_t i;
    i = config_sel_table_lookup(config_sel_msg_current, 1);
    if (config_sel_index_consistent(i)) {
        config_sel_tbl_index = config_tbl_2f7b[i];
    } else {
        i = config_sel_table_lookup(0, 1);
        if (config_sel_index_consistent(i))
            config_sel_tbl_index = config_tbl_2f7b[i];
        else
            config_sel_tbl_index = 0;
    }
}

void config_sel_cycle_next_b(void)
{
    config_sel_cycle_next(1);
}

void config_sel_cycle_next_sel0(void) { config_sel_cycle_next(0); }

void config_sel_init_b(void)
{
    config_sel_init_from_image(1);
}

void config_sel_init_default(void) { config_sel_init_from_image(0); }

uint8_t config_sel_pick_first_b(void)
{
    uint8_t r = config_sel_pick_first(1);
    return r;
}
