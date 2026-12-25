/* CARDIO.C -- Card byte/bit read-compare, seek callbacks, region read/write steps.
 * 17 C function(s).
 */
#include "TYPES.H"
#ifdef MODS_SLE4442
#include "SLEHOOK.H"   /* SLE4442 mod: read-region hook */
#endif

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CPUZ180.H"

#define REPLY_COPY_B1(req) _asm(_HL = ((req) + 1), "\tex\tde,hl", "\tld\thl,(_card_op_reply_buf)", "\tld\ta,(de)", "\tld\t(hl),a")

#define REPLY_BEGIN(req, reply) { \
        card_op_reply_buf = (reply); \
        REPLY_COPY_B1(req); \
        ((struct rrbuf *)card_op_reply_buf)->b1 = ((struct rrmsg *)(req))->b0; \
        ((struct rrbuf *)card_op_reply_buf)->b2 = 1; \
        ((struct rrbuf *)card_op_reply_buf)->len = 0; \
    }

#define Q_LEN(req)   (*(uint16_t *)((req) + 1 + 1 + 1))

#define Q_P1P2(req)  (*(uint16_t *)((req) + 5 + 1 + 1))

#define Q_ADDR(req)  swap_byte_pair(Q_P1P2(req))

#define Q_P3(req)    (*((req) + 9))

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CRDCMD.H"
#include "CRDREPLY.H"
#include "CARDIO.H"
#include "CRDATR.H"
#include "KIPC.H"
#include "SLE4406.H"

struct card_slot;    /* incomplete here on purpose: full layout in card/card_types.h; state bit3 is tested inside card_flags_bit3_test */

/* ---- functions this module calls ---- */

extern void card_set_rate_table_ptr(struct card_slot *s, uint8_t idx);
extern uint16_t  swap_byte_pair();   /* K&R: this module's ROM code passes default-promoted arguments */

/* ---- functions defined in this module ---- */
void card_read_bytes_into_buf(uint8_t n, uint8_t *dst);
uint8_t card_compare_bytes_to_buf(uint8_t n, uint8_t *buf);
void card_read_bit_to_buf_b6f(uint8_t *buf);
uint16_t card_cb_seek_done(void);
uint16_t card_wcont_arm_prog_timer_b6f(void);
uint16_t card_read_region_step(uint8_t first);
uint16_t card_write_bits_run_b6f(uint8_t first);
uint16_t card_cb_read_region(void);
uint16_t card_wcont_reply_status_b6f(void);
uint16_t card_cmd_set_param_div(uint8_t div);
uint16_t card_cmd_seek_bit_start_op(uint16_t addr);
uint16_t card_read_verify_b6f(uint16_t addr, uint8_t n, uint16_t *out_n, uint8_t *buf);
uint16_t card_write_region_start_b6f(uint16_t addr, uint8_t n, const uint8_t *data, uint8_t *reply_data);
uint16_t card_cmd_set_read_range(uint16_t addr, uint8_t n);
uint16_t card_cmd_write_bytes(uint16_t addr, uint8_t n, const uint8_t *data);
uint8_t card_op_done_cb_b6f(struct card_slot *s, uint16_t ev);
uint16_t dev1_card_cmd(uint8_t *req, uint8_t *reply);

void card_read_bytes_into_buf(uint8_t n, uint8_t *dst)
{
    do {
        *dst++ = card_read_byte_adv();
    } while (--n > 0);
}

uint8_t card_compare_bytes_to_buf(uint8_t n, uint8_t *buf)
{
    while (n > 0) {
        if (*buf++ != card_read_byte_adv())
            break;
        n--;
    }
    return n == 0;
}

void card_read_bit_to_buf_b6f(uint8_t *buf)
{
    if (ReadSle4406CardPresentBit())
        *buf |= card_bit_mask_tbl[7 - (card_bit_pos & 7)];
    else
        *buf &= ~card_bit_mask_tbl[7 - (card_bit_pos & 7)];
}

uint16_t card_cb_seek_done(void)
{
    if (event_grp0.b.ctl_events & 1) {
        card_pin_prep_clk_low();
        if (swipe_sensors_read_wrapper())
            return SW_OK;
        return SW_NOT_OWNED;
    }
    return SW_PENDING;
}

uint16_t card_wcont_arm_prog_timer_b6f(void)
{
    if (event_grp0.b.ctl_events & 1) {
        card_pin_prep_clk_low();
        card_op_pending = 0x50c5;
        card_pin_prep_rst_high();
        task_set_flags(TASK_PERIPH_CMD_RESULT, 1, card_prog_ticks);
    }
    return SW_PENDING;
}

uint16_t card_read_region_step(uint8_t first)
{
    if (first) {
        card_pin_prep_clk_low();
        card_read_byte_adv();
    }
    if (card_bit_pos < card_bit_end) {
        card_op_pending = 0x5224;
        card_pin_prep_rst_high();
        task_set_flags(TASK_PERIPH_CMD_RESULT, 1, card_prog_ticks);
        return SW_PENDING;
    }
    return SW_OK;
}

uint16_t card_write_bits_run_b6f(uint8_t first)
{
    if (first) {
        card_pin_prep_clk_low();
        card_read_bit_to_buf_b6f(card_write_bit_index.card_op_data_8965);
        di();
        card_clock_bit();
        ei();
        card_bit_pos++;
        if ((card_bit_pos & 7) == 0) {
            card_wr_src_ptr++;
            card_write_bit_index.card_op_data_8965++;
        }
    }
    while (card_bit_pos < card_bit_end) {
        if (!(*card_wr_src_ptr & card_bit_mask_tbl[7 - (card_bit_pos & 7)])) {
            card_pin_prep_rst_low();
            card_op_pending = 0x5250;
            task_set_flags(TASK_PERIPH_CMD_RESULT, 1, card_prog_ticks);
            return SW_PENDING;
        }
        card_read_bit_to_buf_b6f(card_write_bit_index.card_op_data_8965);
        di();
        card_clock_bit();
        ei();
        card_bit_pos++;
        if ((card_bit_pos & 7) == 0) {
            card_wr_src_ptr++;
            card_write_bit_index.card_op_data_8965++;
        }
    }
    return SW_OK;
}

uint16_t card_cb_read_region(void)
{
    if (event_grp0.b.ctl_events & 1) {
        if (card_read_region_step(1) == SW_OK) {
            if (swipe_sensors_read_wrapper())
                return SW_OK;
            return SW_NOT_OWNED;
        }
    }
    return SW_PENDING;
}

uint16_t card_wcont_reply_status_b6f(void)
{
    if (event_grp0.b.ctl_events & 1) {
        if (card_write_bits_run_b6f(1) == SW_OK) {
            if (swipe_sensors_read_wrapper())
                card_reply_status(SW_OK);
            else
                card_op_reply_clear_post(SW_NOT_OWNED);
            return 0xff00;
        }
    }
    return SW_PENDING;
}

uint16_t card_cmd_set_param_div(uint8_t div)
{
    if (div > 0) {
        card_prog_ticks = (uint8_t)(div + 9) / 10;
        return SW_OK;
    }
    return SW_BAD_CHECK;
}

uint16_t card_cmd_seek_bit_start_op(uint16_t addr)
{
    card_rst_high();
    card_seek(addr);
    card_pin_prep_rst_low();
    task_set_flags(TASK_PERIPH_CMD_RESULT, 1, card_prog_ticks);
    card_op_pending = 0x50e4;
    return SW_PENDING;
}

uint16_t card_read_verify_b6f(uint16_t addr, uint8_t n, uint16_t *out_n, uint8_t *buf)
{
    uint8_t tries = 2;

#ifdef MODS_SLE4442
    if (sle_card_read_region(addr, n, buf)) {     /* an SLE4442 answered: served by the mod */
        *out_n = n;
        return SW_OK;
    }
#endif
    card_reset();
    do {
        card_seek(addr * 8);
        if (n > 0)
            card_read_bytes_into_buf(n, buf);
        else
            return SW_OK;
        card_seek(addr * 8);
        if (card_compare_bytes_to_buf(n, buf)) {
            *out_n = n;
            return SW_OK;
        }
    } while (--tries > 0);
    return 0x9525u;
}

uint16_t card_write_region_start_b6f(uint16_t addr, uint8_t n, const uint8_t *data, uint8_t *reply_data)
{
    card_rst_high();
    card_seek(addr * 8);
    card_bit_end = (n + addr) * 8;
    card_wr_src_ptr = (uint8_t *)data;
    card_write_bit_index.card_op_data_8965 = reply_data;
    return card_write_bits_run_b6f(0);
}

uint16_t card_cmd_set_read_range(uint16_t addr, uint8_t n)
{
    card_rst_high();
    card_seek(addr * 8);
    card_bit_end = (n + addr) * 8;
    return card_read_region_step(0);
}

uint16_t card_cmd_write_bytes(uint16_t addr, uint8_t n, const uint8_t *data)
{
    uint8_t i;

    card_rst_high();
    if (addr > 0) {
        card_seek(addr * 8 - 1);
        di();
        for (i = 0; i < n; i++)
            card_write_byte(*data++);
        di();
        card_clock_bit();
        ei();
        card_bit_pos++;
        card_bit_pos += n * 8;
    } else
        return SW_BAD_CHECK;
    return SW_OK;
}

uint8_t card_op_done_cb_b6f(struct card_slot *s, uint16_t ev)
{
    if (ev & 8) {
        card_op_reply_clear_post(SW_NOT_OWNED);
        card_set_rate_table_ptr(&card_op_status_slot.f, 4);   /* stub 34ae -> bank_5d:6cd4 */
        card_op_status_slot.f.op_cb.fn = 0;
    }
    return 0;
}

uint16_t dev1_card_cmd(uint8_t *req, uint8_t *reply)
{
    uint16_t rv;

    if (card_op_pending == 0) {
        switch (*(req + 5 + 1)) {
        case 0xd3:                                               /* reset the card cursor */
            if (Q_LEN(req) != 5)
                return SW_BAD_LEN;
            if (Q_P1P2(req) == 0) {
                if (card_cmd_precheck(&card_op_status_slot.f)) {
                    card_power_prepare();
                    card_cursor_reset();                         /* 6924 */
                    return SW_OK;
                } else
                    return SW_NOT_OWNED_D3;
            } else
                return SW_BAD_P1P2;
        case 0xd8:                                               /* set parameter / divisor */
            if (Q_P1P2(req) != 0)
                return SW_BAD_P1P2;
            if (Q_LEN(req) != 6 || Q_P3(req) != 1)
                return SW_BAD_LEN;
            return card_cmd_set_param_div(*(req + 10));
        case 0x46:                                               /* seek / start (no data) */
            if (Q_LEN(req) != 5 || Q_P3(req) != 0)
                return SW_BAD_LEN;
            if (!card_cmd_precheck(&card_op_status_slot.f))
                return SW_NOT_OWNED;
            REPLY_BEGIN(req, reply);
            card_power_prepare();
            return card_cmd_seek_bit_start_op(Q_ADDR(req));
        case 0xd4:                                               /* read + verify n bytes (reply data at +5) */
            if (Q_LEN(req) != 5)
                return SW_BAD_LEN;
            if (!card_cmd_precheck(&card_op_status_slot.f))
                return SW_NOT_OWNED;
            card_power_prepare();
            return card_read_verify_b6f(Q_ADDR(req), Q_P3(req), reply + 1 + 1 + 1, reply + 5);
        case 0xd5:                                               /* write region; data, then a trailer = P3 */
            if (Q_LEN(req) != (uint8_t)(Q_P3(req) + 4 + 2))
                return SW_BAD_LEN;
            if (!card_cmd_precheck(&card_op_status_slot.f))
                return SW_NOT_OWNED;
            if (Q_P3(req) != *(req + 10 + Q_P3(req)))
                return SW_BAD_CHECK;
            REPLY_BEGIN(req, reply);
            card_power_prepare();
            if ((rv = card_write_region_start_b6f(Q_ADDR(req), Q_P3(req), req + 10, reply + 5)) == SW_PENDING) {
                card_set_rate_table_ptr(&card_op_status_slot.f, 3);    /* stub 34ae */
                card_op_status_slot.f.op_cb.fn = card_op_done_cb_b6f;                        /* 0x5480 */
            }
            /* reply->len = req[9]: ROM keeps the source ADDRESS in DE across the dest computation (see REPLY_COPY_B1) */
            _asm(_HL = (req + 9), "\tex\tde,hl", "\tld\tl,(ix+6)", "\tld\th,(ix+7)", "\tinc\thl", "\tinc\thl", "\tinc\thl",
                 "\tld\ta,(de)", "\tld\te,a", "\tld\td,0", "\tld\t(hl),e", "\tinc\thl", "\tld\t(hl),d");
            return rv;
        case 0xd7:                                               /* set read range */
            if (Q_LEN(req) != 6 || Q_P3(req) != 1)
                return SW_BAD_LEN;
            if (!card_cmd_precheck(&card_op_status_slot.f))
                return SW_NOT_OWNED;
            if (!Q_P1P2(req))
                return SW_BAD_CHECK;
            REPLY_BEGIN(req, reply);
            card_power_prepare();
            if ((rv = card_cmd_set_read_range(Q_ADDR(req), *(req + 10))) == SW_PENDING) {
                card_set_rate_table_ptr(&card_op_status_slot.f, 3);
                card_op_status_slot.f.op_cb.fn = card_op_done_cb_b6f;
            }
            return rv;
        case 0x20:                                               /* write n bytes at addr */
            if (Q_LEN(req) != (uint8_t)(Q_P3(req) + 4 + 1))
                return SW_BAD_LEN;
            if (!card_cmd_precheck(&card_op_status_slot.f))
                return SW_NOT_OWNED;
            card_power_prepare();                                /* 692e */
            return card_cmd_write_bytes(Q_ADDR(req), Q_P3(req), req + 10);
        default:
            return SW_BAD_INS;
        }
    } else
        return SW_BUSY;
}
