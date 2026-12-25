/* BMPBUS.C -- Bitmap cc4c set/clear/test, bus lock acquire/handshake, find first byte mask.
 * Window 75, logical 6DF3-70EB; 8 C function(s).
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
#include "CALL.H"




#include "CPUZ180.H"
#include "BMPBUS.H"
#include "LRCSTATE.H"









/* ---- functions this module calls ---- */
extern void event_log_post(uint8_t subsys, uint8_t code, uint8_t a, void *b);
void lrec_state_reset(uint8_t unused);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void * memset();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
void bitmap_cc4c_clear_checked(uint8_t mode);
int bitmap_cc4c_set_bits(uint8_t a, uint8_t b);
int bitmap_cc4c_clear_bits(uint8_t a, uint8_t b);
uint8_t cmd_bus_lock_acquire(uint8_t a);
int bitmap_cc4c_set_or_clear_bit(uint8_t idx, uint8_t mask, uint8_t set);
uint8_t cmd_bus_handshake_wait(uint8_t v);
int bitmap_find_first_byte_mask(uint8_t mask, uint8_t *buf, uint8_t n);
uint8_t bitmap_b4c1_test_bit(uint16_t x);

void bitmap_cc4c_clear_checked(uint8_t mode)
{
    switch (mode) {
    default: event_log_post(0x18, 1, 0, 0);
    case 0: case 1: case 2:
        memset(cmd_bus_lock_bitmap, 0, 6);
        break;
    }
}

int bitmap_cc4c_set_bits(uint8_t a, uint8_t b) { return bitmap_cc4c_set_or_clear_bit(a, b, 1); }

int bitmap_cc4c_clear_bits(uint8_t a, uint8_t b) { return bitmap_cc4c_set_or_clear_bit(a, b, 0); }

/* cmd_bus_lock_acquire: a cmd routine between bitmap routines -- the ROM places it here (link order kept) */

uint8_t cmd_bus_lock_acquire(uint8_t a)
{
    uint8_t r = 0;
    int t;
    if (a != 0)
        if (cmd_bus_handshake_wait(a) == 0) {
            t = bitmap_find_first_byte_mask(a, cmd_bus_lock_bitmap, 6);
            if (t >= 0)
                r = (uint8_t)t;
        }
    return r;
}

/* bitmap_cc4c_set_or_clear_bit: a bitmap routine between cmd routines -- the ROM places it here (link order kept) */

int bitmap_cc4c_set_or_clear_bit(uint8_t idx, uint8_t mask, uint8_t set)
{
    int found;
    int i;
    uint8_t bit;
    int ret = DR_FAILED;
    if (mask != 0) {
        for (i = 0; i < 8; i++) {
            bit = 1 << i;
            found = bitmap_find_first_byte_mask(mask & bit, cmd_bus_lock_bitmap, 6);
            if (found >= 0 && idx != found)
                break;
        }
        if (i >= 8) {
            if (set == 1)
                cmd_bus_lock_bitmap[idx] |= mask;
            else
                cmd_bus_lock_bitmap[idx] &= ~mask;
            ret = DR_DONE;
        }
    }
    return ret;
}

/* cmd_bus_handshake_wait: a cmd routine between bitmap routines -- the ROM places it here (link order kept) */

uint8_t cmd_bus_handshake_wait(uint8_t v)
{
    uint8_t r = 0;
    uint8_t prev = v & 1;
    uint8_t bit;
    int i;
    for (i = 1; i < 8; i++) {
        bit = (v >> i) & 1;
        if (prev != 0 && (prev ^ bit) == 0) { r = 1; break; }
        prev = prev ^ bit;
    }
    return r;
}

int bitmap_find_first_byte_mask(uint8_t mask, uint8_t *buf, uint8_t n)
{
    int i, r;
    r = -1;
    for (i = 0; i < n; i++) {
        if (buf[i] & mask) {
            r = i;
            break;
        }
    }
    return r;
}

uint8_t bitmap_b4c1_test_bit(uint16_t x)
{
    uint8_t b = x & 0x7f;
    uint8_t mask;
    uint8_t idx;
    uint8_t *p;
    uint8_t r;
    idx = (b & 0x7f) >> 3;
    mask = 1 << (b & 7);
    p = (uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base + idx;
    if (*p & mask) r = 1; else r = 0;
    return r;
}
