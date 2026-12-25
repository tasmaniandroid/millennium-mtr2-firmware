/* SIODRV1.C -- ASCI1 UART driver: tx next byte, rx ISR byte, configure, open/write, rx ring put, reset state.
 * Window 00, logical 6F07-7AFA; 6 C function(s), 7 assembly routine(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_uart1_reset_state
	.public	_uart1_open
	.public	_reset_clear_pending
	.public	_uart1_write
	.public	_uart1_rx_ring_put
	.public	_UART1_TX_START
	.public	_ASCI1_CONFIGURE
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
#include "DT6.H"
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "Z180.H"









#include "CPUZ180.H"












/* ---- functions this module calls ---- */
extern uint8_t dialstr_end_any(void);
extern uint8_t  dialstr_start();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void event_log_post_alt2(uint16_t a, uint16_t b, uint16_t c, void *d);
extern void event_log_post_alt();
extern uint32_t desc_pool_acquire(uint8_t cls);
extern void desc_pool_release(uint8_t cls, uint32_t *p);
extern uint16_t desc_slot_get_field_0a(uint8_t cls, uint32_t h);
extern uint8_t desc_lookup_set_deadline(uint8_t cls, uint32_t h, uint8_t mode, int16_t delta);
extern uint8_t bufchain_write_seq(uint8_t cls, uint32_t h, const void *src, uint16_t n);
extern uint8_t bufchain_read_seq(uint8_t cls, uint32_t h, void *dst, uint16_t n);
extern uint8_t desc_set_payload(uint8_t cls, uint32_t h, const uint8_t *src, uint8_t len);
extern void pchan_mgr_cmd_state_step(uint8_t cmd);
extern void pchan_mgr_rx_chan_or_drop(uint32_t *h);

extern void asci1_configure_alt2();
extern void asci1_configure_alt(uint16_t a);
uint8_t date_leap_year_offset(uint8_t year);   /* declaration-only: forces the ROM far-call stub (ORDER group) */
extern void task_evt_clear_locked_alt2(uint16_t m);
extern void task_evt_clear_locked_alt();
extern void task_signal(uint16_t task, uint16_t events);

/* ---- functions defined in this module ---- */
void uart1_reset_state(uint8_t mode);
uint8_t uart1_open(uint8_t mode, uint8_t *p6, uint8_t fmt, uint8_t *p4, uint8_t opt, uint16_t lim);
uint8_t reset_clear_pending(uint16_t param_1);
uint8_t uart1_write(uint32_t *pp);
void uart1_rx_ring_put(const uint8_t *src, uint8_t n, uint8_t status);
int uart1_event_handler(int unused);

/* uart1_ring_pointers_init (00:6f07): ROM: 00:6f07 (was b00_gap_6f07) -- hand assembly, ASM\SIODRV1.ASI */
#asm
	.cseg
	.include	"ASM\SIODRV1.ASI"
#endasm

/* asci1_tx_next_byte (00:6f6c) -- hand assembly, ASM\SIODRV_2.ASI */
#asm
	.cseg
	.include	"ASM\SIODRV_2.ASI"
#endasm

/* asci_hook_countdown_call (00:6f9c) -- hand assembly, ASM\SIODRV_3.ASI */
#asm
	.cseg
	.include	"ASM\SIODRV_3.ASI"
#endasm

/* b00_gap_6fb3 (00:6fb3) -- hand assembly, ASM\SIODRV_4.ASI */
#asm
	.cseg
	.include	"ASM\SIODRV_4.ASI"
#endasm

/* asci1_rx_isr_byte (00:6fc5): the original declared this same-bank function extern; SLINK emits a veneer entry for it (ROM veneer  -- hand assembly, ASM\SIODRV_5.ASI */
#asm
	.cseg
	.include	"ASM\SIODRV_5.ASI"
#endasm

/* asci1_configure_alt2 (00:7052) -- hand assembly, ASM\SIODRV_6.ASI */
#asm
	.cseg
	.include	"ASM\SIODRV_6.ASI"
#endasm

/* b00_gap_708f (00:708f) -- hand assembly, ASM\SIODRV_7.ASI */
#asm
	.cseg
	.include	"ASM\SIODRV_7.ASI"
#endasm

#include "HKINIT.H"
#include "RTCCAL.H"
#include "SIODRV1.H"
#include "SIOISR1.H"
void uart1_reset_state(uint8_t mode)
{
    switch (mode) {
    case 0:
    case 1:
    case 2:
        if (stream_guard == 0) {
            asci1_configure_alt2(0);
            dialstr_end_any();
            uart1_install_idle_handlers();
        }
        dla_handoff_block_flag = 0;
        task_evt_clear_locked_alt2(0x34);
        uart1_tx_busy = 0;
        tx_remaining = 0;
        tx_sent = 0;
        tx_ptr = 0;
        tx_chunk_len = 0;
        rx_rd.w = (uint16_t)uart1_buf_base_ptr;
        rx_wr.w = (uint16_t)uart1_buf_base_ptr;
        rx_status = 0;
        rx_full = 0;
        rx_signalled = 0;
        break;
    default:
        event_log_post_alt2(0x0c, 0x0a, 1, &mode);
        break;
    }
}

uint8_t uart1_open(uint8_t mode, uint8_t *p6, uint8_t fmt, uint8_t *p4, uint8_t opt, uint16_t lim)
{
    uint8_t cfg;
    if (stream_guard == 0)
        dla_handoff_block_flag = 1;
    else
        return 1;
    if (mode == 0)
        cfg = 1;
    else if (mode == 1)
        cfg = 3;
    else if (mode == 2)
        cfg = 4;
    else {
        event_log_post_alt2(0x0c, 5, 1, &mode);
        return 1;
    }
    if (!p6) {
        event_log_post_alt2(0x0c, 7, 0, 0);
        return 1;
    }
    if (fmt != 2) {
        event_log_post_alt2(0x0c, 0x0b, 1, &fmt);
        return 1;
    }
    if (!p4) {
        event_log_post_alt2(0x0c, 6, 0, 0);
        return 1;
    }
    if (lim > 300) {
        event_log_post_alt2(0x0c, 8, 2, &lim);
        return 1;
    }
    uart1_open_cfg_c1f8 = 0x34;
    uart1_open_cfg_c1f9 = 4;
    uart1_open_cfg_c1fb = 0x34;
    uart1_open_cfg_c1fc = 8;
    uart1_open_cfg_param = cfg;
    uart1_open_flag_c1ff = 1;
    uart1_open_options = opt | 1;
    uart1_open_param_word0 = *(uint16_t *)p6;
    uart1_open_param_word1 = *(uint16_t *)(p6 + 2);
    n0_c205 = *(struct b3 *)(p6 + 4);
    n0_c208 = *(struct b3 *)(p6 + 7);
    if (mode == 2)
        uart1_open_options |= 2;
    uart1_install_active_handlers();
    asci_hook_table_init(uart1_asci_hook_arg_a, uart1_asci_hook_arg_b);
    dialstr_start(&uart1_open_cfg_c1f8, p4);
    return 2;
}

/* reset_clear_pending: a reset routine between uart1 routines -- the ROM places it here (link order kept) */

uint8_t reset_clear_pending(uint16_t param_1)
{
    (void)param_1;
    if (stream_guard == 0) {
        asci1_configure_alt(0);
        dialstr_end_any();
        uart1_install_idle_handlers();
    }
    dla_handoff_block_flag = 0;
    if (tx_ptr != 0)
        desc_pool_release(9, 0xc1ef);
    task_evt_clear_locked_alt2(0x34);
    uart1_tx_busy = 0;
    tx_remaining = 0;
    tx_sent = 0;
    tx_ptr = 0;
    tx_chunk_len = 0;
    rx_rd.w = 0xc0a2;
    rx_wr.w = 0xc0a2;
    rx_status = 0;
    rx_full = 0;
    rx_signalled = 0;
    return 0;
}

uint8_t uart1_write(uint32_t *pp)
{
    if (uart1_tx_busy)
        return 0;
    if (!desc_lookup_set_deadline(9, *pp, 0, 0)) {
        event_log_post_alt2(0x0c, 3, 0, 0);
        desc_pool_release(9, pp);
        *pp = 0;
        return 0;
    }
    tx_remaining = desc_slot_get_field_0a(9, *pp);
    if (!tx_remaining) {
        event_log_post_alt2(0x0c, 9, 0, 0);
        desc_pool_release(9, pp);
        *pp = 0;
        return 0;
    }
    if (tx_remaining > 0x20)
        tx_chunk_len = 0x20;
    else
        tx_chunk_len = (uint8_t)tx_remaining;
    if (!bufchain_read_seq(9, *pp, uart1_tx_buf_ptr, tx_chunk_len)) {
        event_log_post_alt2(0x0c, 3, 0, 0);
        desc_pool_release(9, pp);
        *pp = 0;
        tx_chunk_len = 0;
        return 0;
    }
    uart1_tx_start(uart1_tx_buf_ptr, (uint8_t)tx_chunk_len);
    uart1_tx_busy = 1;
    tx_sent = 0;
    tx_ptr = *pp;
    *pp = 0;
    return 1;
}

void uart1_rx_ring_put(const uint8_t *src, uint8_t n, uint8_t status)
{
    uint16_t i;
    uint16_t gap;

    if (n == 0)
        return;
    if (rx_full) {                                  /* ring already full -> flag overflow        */
        rx_status |= 0x10;
        return;
    }
    status &= 0x0f;
    rx_status |= status;

    if (rx_wr.p < rx_rd.p) {
        /* write region is [rx_wr, rx_rd): clamp to the gap */
        gap = (uint16_t)(rx_rd.p - rx_wr.p);
        if (n > gap) { rx_status |= 0x10; n = (uint8_t)gap; }
        for (i = 0; i < n; i++) *rx_wr.p++ = *src++;
    } else {
        /* write to end-of-ring, then wrap */
        gap = (uint16_t)(uart1_tx_buf_ptr - rx_wr.p);
        if (n > gap) {
            for (i = 0; i < gap; i++) *rx_wr.p++ = *src++;
            rx_wr.p = uart1_buf_base_ptr;                                  /* wrap */
            n = (uint8_t)(n - gap);
            /* clamp the wrapped remainder to the read cursor */
            gap = (uint16_t)(rx_rd.p - rx_wr.p);
            if (n > gap) { rx_status |= 0x10; n = (uint8_t)gap; }
            for (i = 0; i < n; i++) *rx_wr.p++ = *src++;
        } else {
            for (i = 0; i < n; i++) *rx_wr.p++ = *src++;
            if (rx_wr.p >= uart1_tx_buf_ptr) rx_wr.p = uart1_buf_base_ptr;  /* wrap */
        }
    }

    if (rx_wr.p == rx_rd.p) rx_full = 1;
    if (!rx_signalled) { task_signal(0x34, 0x10); rx_signalled = 1; }
}

int uart1_event_handler(int unused)
{
    uint16_t p;
    uint8_t c3, c4;
    uint16_t w;
    uint8_t flag;
    int32_t h;

    if (event_grp23.w & 2) {
        tx_sent += tx_chunk_len;
        if (tx_sent >= tx_remaining) {
            desc_pool_release(9, &tx_ptr);
            uart1_tx_busy = 0;
            tx_remaining = 0;
            tx_sent = 0;
            tx_ptr = 0;
            tx_chunk_len = 0;
            pchan_mgr_cmd_state_step(5);
        } else {
            if ((uint16_t)(tx_remaining - tx_sent) > 0x20)
                tx_chunk_len = 0x20;
            else
                tx_chunk_len = (uint8_t)(tx_remaining - tx_sent);
            if (bufchain_read_seq(9, tx_ptr, uart1_tx_buf_ptr, tx_chunk_len)) {
                uart1_tx_start(uart1_tx_buf_ptr, tx_chunk_len);
            } else {
                event_log_post_alt(0x0c, 4, 0x20, uart1_tx_buf_ptr);
                desc_pool_release(9, &tx_ptr);
                uart1_tx_busy = 0;
                tx_remaining = 0;
                tx_sent = 0;
                tx_ptr = 0;
                tx_chunk_len = 0;
                pchan_mgr_cmd_state_step(5);
            }
        }
    }
    if (event_grp23.w & 4)
        pchan_mgr_cmd_state_step(0);
    if (event_grp23.w & 8) {
        dla_handoff_block_flag = 0;
        if (tx_ptr != 0)
            desc_pool_release(9, &tx_ptr);
        task_evt_clear_locked_alt(0x34);
        uart1_tx_busy = 0;
        tx_remaining = 0;
        tx_sent = 0;
        tx_ptr = 0;
        tx_chunk_len = 0;
        rx_rd.w = 0xc0a2;
        rx_wr.w = 0xc0a2;
        rx_status = 0;
        rx_full = 0;
        rx_signalled = 0;
        pchan_mgr_cmd_state_step(2);
    }
    if (event_grp23.w & 0x10) {
        di();
        rx_signalled = 0;
        p = rx_wr.w;
        c3 = rx_status;
        rx_status = 0;
        c4 = rx_full;
        ei();
        if (p != rx_rd.w || c4) {
            h = desc_pool_acquire(9);
            if (rx_rd.w < p) {
                w = p - rx_rd.w;
                flag = 0;
                if (!bufchain_write_seq(9, h, rx_rd.w, w))
                    flag = 1;
                if (!desc_set_payload(9, h, &c3, 1))
                    flag = 1;
                if (!flag) {
                    pchan_mgr_rx_chan_or_drop(&h);
                } else {
                    event_log_post_alt(0x0c, 1, w, rx_rd.w);
                    desc_pool_release(9, &h);
                }
            } else {
                w = (uint16_t)uart1_tx_buf_ptr - rx_rd.w;
                flag = 0;
                if (!bufchain_write_seq(9, h, rx_rd.w, w))
                    flag = 1;
                w = (uint16_t)((uint8_t *)p - uart1_buf_base_ptr);
                if (w != 0) {
                    if (!bufchain_write_seq(9, h, uart1_buf_base_ptr, w))
                        flag = 1;
                }
                if (!desc_set_payload(9, h, &c3, 1))
                    flag = 1;
                if (!flag) {
                    pchan_mgr_rx_chan_or_drop(&h);
                } else {
                    event_log_post_alt(0x0c, 2, w, 0xc0a2);
                    desc_pool_release(9, &h);
                }
            }
            di();
            rx_rd.w = p;
            rx_full = 0;
            ei();
        }
    }
    return 0;
}
