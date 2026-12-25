/* CRDBITS.C -- Card bit-level read/compare/write/scan routines.
 * Window 6c, logical 6FBC-7889; 14 C function(s).
 */
#include "TYPES.H"
#ifdef MODS_SLE4442
#include "SLEHOOK.H"   /* SLE4442 mod: read-region hook */
#endif

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
struct card_slot;
extern uint8_t card_cmd_precheck(struct card_slot *s);
extern uint8_t swipe_sensors_read_wrapper();
extern void card_op_reply_clear_post(uint16_t a);
extern void card_cursor_reset(void);
extern void card_seek(uint16_t bit);
extern void card_seek_alt2();

#include "TCB.H"
#include "REC33.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "PCHANREC.H"
#include "NCCRING.H"
#include "NCCQUEUE.H"
#include "DESCBLK.H"
#include "CARDTYPS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "PCHANQ.H"
#include "CFGTYPE.H"
#include "HW.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "PROMPT.H"
#include "GLOBALS.H"
#include "Z180.H"



#include "CPUZ180.H"
#include "CARDIO.H"
#include "CRDATR.H"
#include "CRDBITS.H"
#include "CRDCMD.H"
#include "CRDT1.H"
#include "KIPC.H"
#include "SLE4406.H"
/* prototypes from CRDREPLY.H, PERMSG.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void card_power_prepare(void);











#include <STRING.H>







#define REPLY_COPY_B1(req) _asm(_HL = ((req) + 1), "\tex\tde,hl", "\tld\thl,(_card_op_reply_buf)", "\tld\ta,(de)", "\tld\t(hl),a")



#define Q_P1P2(req)  (*(uint16_t *)((req) + 5 + 1 + 1))









#pragma pack(push, 1)

struct card_req { uint8_t id, ins, mode; uint16_t len; uint8_t data[5]; };

#pragma pack(pop)




#undef card_t1_send_r_block

/* ---- functions this module calls ---- */

extern void card_set_rate_table_ptr(struct card_slot *s, uint8_t idx);
extern uint16_t  swap_byte_pair();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
void card_read_bytes(uint8_t n, uint8_t *dst);
uint8_t card_compare_bytes(uint8_t n, const uint8_t *buf);
void card_read_bit_to_buf(uint8_t *buf);
uint16_t card_write_bits_run(uint8_t go);
uint16_t card_bit_scan_zeros(uint8_t go);
uint16_t card_write_cont_reply_status(void);
uint16_t card_bit_scan_status_check(void);
uint16_t card_bit_scan_rearm(void);
uint16_t card_write_cont_arm_prog_timer(void);
uint16_t card_read_verify_region(uint16_t addr, uint8_t count, uint16_t *out_count, uint8_t *buf);
uint16_t card_write_region_start_b6c(uint16_t addr, uint8_t n, const uint8_t *data, uint8_t *reply_data);
uint16_t card_counter_op(uint16_t addr, uint8_t n);
uint8_t card_flag8_reset_state(uint16_t a, uint16_t flags);
uint16_t card_cmd_handler(uint8_t *msg, uint8_t *reply);

#asm
	.extern	_card_op_reply_buf
#endasm

void card_read_bytes(uint8_t n, uint8_t *dst)
{
    do {
        *dst++ = ReadSle4406Byte();
        card_bit_pos += 8;
    } while (--n > 0);
}

uint8_t card_compare_bytes(uint8_t n, const uint8_t *buf)
{
    while (n > 0) {
        card_bit_pos += 8;
        if (*buf++ != ReadSle4406Byte())
            break;
        n--;
    }
    return n == 0;
}

void card_read_bit_to_buf(uint8_t *buf)
{
    if (ReadSle4406CardPresentBit())
        *buf |= card_bit_mask_tbl[7 - (card_bit_pos & 7)];
    else
        *buf &= ~card_bit_mask_tbl[7 - (card_bit_pos & 7)];
}

uint16_t card_write_bits_run(uint8_t go)
{
    if (go != 0) {
        SetSle4406ClockLow();
        card_read_bit_to_buf(card_write_bit_index.w);
        di();
        card_clock_bit();
        ei();
        card_bit_pos++;
        if ((card_bit_pos & 7) == 0) {
            card_wr_src_ptr++;
            card_write_bit_index.w++;
        }
    }
    while (card_bit_pos < card_bit_end) {
        if (!(*card_wr_src_ptr & card_bit_mask_tbl[7 - (card_bit_pos & 7)])) {
            card_line_arm();
            card_op_pending = card_op_cont;
            task_set_flags(0x22, 1, card_prog_ticks);
            return SW_PENDING;
        }
        card_read_bit_to_buf(card_write_bit_index.w);
        di();
        card_clock_bit();
        ei();
        card_bit_pos++;
        if ((card_bit_pos & 7) == 0) {
            card_wr_src_ptr++;
            card_write_bit_index.w++;
        }
    }
    return SW_OK;
}

uint16_t card_bit_scan_zeros(uint8_t go)
{
    uint8_t n = 0;
    if (go != 0) {
        SetSle4406ClockLow();
        if ((uint16_t)(card_bit_pos + 8) < card_bit_end) {
            card_seek((card_bit_pos + 8) & 7);
        } else {
            di();
            card_clock_bit();
            ei();
            card_bit_pos++;
            return SW_OK;
        }
    }
    while (card_bit_pos < card_bit_end) {
        if (ReadSle4406CardPresentBit() != 0) {
            card_op_pending = 0x7281;
            card_line_arm();
            task_set_flags(0x22, 1, card_prog_ticks);
            return SW_PENDING;
        }
        if (++n >= 8)
            return SW_BUSY;
        di();
        card_clock_bit();
        ei();
        card_bit_pos++;
    }
    return SW_OK;
}

uint16_t card_write_cont_reply_status(void)
{
    if ((event_grp0.v.ctl_events & 1) == 0)
        goto not_done;                    /* shared 0xff06 exit (frameless; merges the returns) */
    if (card_write_bits_run(1) != 0x9000)
        goto not_done;
    if (swipe_sensors_read_wrapper() != 0)
        card_reply_status(0x9000);
    else
        card_op_reply_clear_post(0xfff3);
    return 0xff00;
not_done:
    return 0xff06;
}

uint16_t card_bit_scan_status_check(void)
{
    uint16_t r;
    if (event_grp0.v.ctl_events & 1) {
        if ((r = card_bit_scan_zeros(1)) == SW_OK && swipe_sensors_read_wrapper() == 0)
            return SW_NO_LOCK;
        return r;
    }
    return SW_PENDING;
}

uint16_t card_bit_scan_rearm(void)
{
    if (event_grp0.v.ctl_events & 1) {
        card_op_pending = 0x7242;
        card_line_arm();
        task_set_flags(0x22, 1, card_prog_ticks);
    }
    return SW_PENDING;
}

uint16_t card_write_cont_arm_prog_timer(void)
{
    if (event_grp0.v.ctl_events & 1) {
        SetSle4406ClockLow();
        card_op_pending = (uint16_t)(uintptr_t)card_write_cont_reply_status;
        card_line_arm();
        task_set_flags(0x22, 1, card_prog_ticks);
    }
    return 0xff06;
}

uint16_t card_read_verify_region(uint16_t addr, uint8_t count, uint16_t *out_count, uint8_t *buf)
{
    uint8_t tries = 2;
#ifdef MODS_SLE4442
    if (sle_card_read_region(addr, count, buf)) { /* an SLE4442 answered: served by the mod   */
        *out_count = count;
        return SW_OK;
    }
#endif
    card_reset();                                 /* 0x0cfd: reset/init the card to bit 0    */
    do {
        card_seek_alt2(addr * 8);                      /* far_b6f_6948: advance the bit cursor         */
        if (count > 0)
            card_read_bytes(count, buf);          /* read `count` bytes                           */
        else
            return SW_OK;
        card_seek_alt2(addr * 8);
        if (card_compare_bytes(count, buf) != 0)  /* match -> done                                */
        {
            *out_count = count;
            return SW_OK;
        }
    } while (--tries > 0);
    return SW_MISMATCH;                           /* exhausted the retries                        */
}

uint16_t card_write_region_start_b6c(uint16_t addr, uint8_t n, const uint8_t *data, uint8_t *reply_data)
{
    card_reset();
    card_seek(addr * 8);
    card_bit_end = (n + addr) * 8;
    card_wr_src_ptr = (uint8_t *)(uintptr_t)data;
    card_write_bit_index.w = (uint16_t)(uintptr_t)reply_data;
    return card_write_bits_run(0);
}

uint16_t card_counter_op(uint16_t addr, uint8_t n)
{
    card_reset();
    if (addr == 0)
        return SW_BAD_PARAM;
    card_seek((addr - 1) * 8);
    card_bit_end = (addr + n - 1) * 8;
    return card_bit_scan_zeros(0);
}

uint8_t card_flag8_reset_state(uint16_t a, uint16_t flags)
{
    (void)a;
    if (flags & 8) {
        card_op_reply_clear_post(SW_NO_LOCK);
        card_set_rate_table_ptr((struct card_slot *)card_op_status_slot.raw, 4);
        *(uint16_t *)(uintptr_t)0x8f45 = 0;
    }
    return 0;
}

uint16_t card_cmd_handler(uint8_t *msg, uint8_t *reply)
{
    uint16_t sw;
    if (card_op_pending == 0) {
        switch ((msg + 5)[1]) {
        case 0xd3:
            if (*(uint16_t *)(msg + 3) != 5) return SW_WRONG_LEN;
            if (*(uint16_t *)&(msg + 5)[2] == 0) {
                if (card_cmd_precheck(card_op_status_slot.raw)) {
                    card_power_prepare();
                    card_cursor_reset();
                    return SW_OK;
                }
                return SW_NO_LOCK_D3;
            }
            return SW_BAD_P1P2;
        case 0xd4:
            if (*(uint16_t *)(msg + 3) != 5) return SW_WRONG_LEN;
            if (!card_cmd_precheck(card_op_status_slot.raw)) return SW_NO_LOCK;
            card_power_prepare();
            return card_read_verify_region(swap_byte_pair(*(uint16_t *)&(msg + 5)[2]), msg[9], reply + 3, reply + 5);
        case 0xd5:
            if (*(uint16_t *)(msg + 3) != (uint8_t)(msg[9] + 4 + 2)) return SW_WRONG_LEN;
            if (!card_cmd_precheck(card_op_status_slot.raw)) return SW_NO_LOCK;
            if (msg[9] != *(msg + 10 + msg[9])) return SW_BAD_PARAM;
            card_op_reply_buf = reply;
            _asm(_HL = (msg + 1), "\tex\tde,hl", "\tld\thl,(_card_op_reply_buf)", "\tld\ta,(de)", "\tld\t(hl),a");
            ((struct z_rep *)card_op_reply_buf)->b1 = ((struct z_msg *)msg)->b0;
            ((struct z_rep *)card_op_reply_buf)->b2 = 1;
            *(uint16_t *)(card_op_reply_buf + 3) = 0;
            card_power_prepare();
            card_op_cont = (uint16_t)(uintptr_t)card_write_cont_reply_status;
            if ((sw = card_write_region_start_b6c(swap_byte_pair(*(uint16_t *)&(msg + 5)[2]), msg[9], msg + 10, reply + 5)) == SW_PENDING) {
                card_set_rate_table_ptr(card_op_status_slot.raw, 2);
                card_op_status_slot.f.op_cb.fn = (uint16_t (*)(struct card_slot *, uint8_t))card_flag8_reset_state;
            }
            _asm(_HL = (msg + 9), "\tex\tde,hl", "\tld\tl,(ix+6)", "\tld\th,(ix+7)", "\tinc\thl", "\tinc\thl", "\tinc\thl", "\tld\ta,(de)", "\tld\te,a", "\tld\td,0", "\tld\t(hl),e", "\tinc\thl", "\tld\t(hl),d");
            return sw;
        case 0xd6:
            if (*(uint16_t *)(msg + 3) != (uint8_t)(msg[9] + 4 + 2)) return SW_WRONG_LEN;
            if (!card_cmd_precheck(card_op_status_slot.raw)) return SW_NO_LOCK;
            if (msg[9] != *(msg + 10 + msg[9])) return SW_BAD_PARAM;
            card_op_reply_buf = reply;
            _asm(_HL = (msg + 1), "\tex\tde,hl", "\tld\thl,(_card_op_reply_buf)", "\tld\ta,(de)", "\tld\t(hl),a");
            ((struct z_rep *)card_op_reply_buf)->b1 = ((struct z_msg *)msg)->b0;
            ((struct z_rep *)card_op_reply_buf)->b2 = 1;
            *(uint16_t *)(card_op_reply_buf + 3) = 0;
            card_power_prepare();
            card_op_cont = (uint16_t)(uintptr_t)card_write_cont_arm_prog_timer;
            if ((sw = card_write_region_start_b6c(swap_byte_pair(*(uint16_t *)&(msg + 5)[2]), msg[9], msg + 10, reply + 5)) == SW_PENDING) {
                card_set_rate_table_ptr(card_op_status_slot.raw, 4);
                card_op_status_slot.f.op_cb.fn = (uint16_t (*)(struct card_slot *, uint8_t))card_flag8_reset_state;
            }
            _asm(_HL = (msg + 9), "\tex\tde,hl", "\tld\tl,(ix+6)", "\tld\th,(ix+7)", "\tinc\thl", "\tinc\thl", "\tinc\thl", "\tld\ta,(de)", "\tld\te,a", "\tld\td,0", "\tld\t(hl),e", "\tinc\thl", "\tld\t(hl),d");
            return sw;
        case 0xd7:
            if (*(uint16_t *)(msg + 3) != 6 || msg[9] != 1) return SW_WRONG_LEN;
            if (!card_cmd_precheck(card_op_status_slot.raw)) return SW_NO_LOCK;
            if (*(uint16_t *)&(msg + 5)[2] == 0) return SW_BAD_PARAM;
            card_op_reply_buf = reply;
            _asm(_HL = (msg + 1), "\tex\tde,hl", "\tld\thl,(_card_op_reply_buf)", "\tld\ta,(de)", "\tld\t(hl),a");
            ((struct z_rep *)card_op_reply_buf)->b1 = ((struct z_msg *)msg)->b0;
            ((struct z_rep *)card_op_reply_buf)->b2 = 1;
            *(uint16_t *)(card_op_reply_buf + 3) = 0;
            card_power_prepare();
            if ((sw = card_counter_op(swap_byte_pair(*(uint16_t *)&(msg + 5)[2]), msg[10])) == SW_PENDING) {
                card_set_rate_table_ptr(card_op_status_slot.raw, 2);
                card_op_status_slot.f.op_cb.fn = (uint16_t (*)(struct card_slot *, uint8_t))card_flag8_reset_state;
            }
            return sw;
        default:
            return SW_BAD_INS;
        }
    }
    return SW_BUSY;
}
