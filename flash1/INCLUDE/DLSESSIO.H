/* dl_session.h -- declarations shared by the download session and DMA modules: RAM cells (addresses bound at link
 * time, see the RAM cells section), the progress record, and the routines of the other modules. Names of the form dl_b_fn_XXXX are
 * positional (image-B logical address) until the routine is read. */
#ifndef DL_SESSION_H
#define DL_SESSION_H

typedef struct dl_progress {        /* 26-byte download progress record (sealed by dl_progress_seal) */
    uint16_t state;                 /* +00 */
    uint8_t  b2;                    /* +02 */
    uint8_t  active;                /* +03 */
    uint16_t w4;                    /* +04 */
    uint32_t addr;                  /* +06 current flash address */
    uint8_t  blk;                   /* +0a */
    uint32_t addr2;                 /* +0b */
    uint8_t *rx_ptr;                /* +0f */
    uint16_t blk_crc;               /* +11 */
    uint8_t  pad13[3];              /* +13 */
    uint16_t page_bitmap;           /* +16 bit n = 4 KB page n of the current region (dl_page_bit_set) */
    uint16_t crc;                   /* +18 CRC over the first 0x18 bytes */
} dl_progress_t;

/* ----- RAM cells -----
 * Defined in assembly modules (their labels carry the addresses): the shared parameter block (dlb_crt0.asm, IOSHADOW
 * segment), the serial state machine's status cells (dlb_xmodem.asm) and the entry flag (dlb_crt0.asm). */
extern uint16_t dl_nv_crc;              /* 8003  CRC of dl_nv_body */
extern uint8_t  dl_nv_body[0x7f];       /* 8005  sealed parameter block */
extern uint8_t  dl_nv_phase;            /* 8027 */
extern char     dl_nv_tag_a[4];         /* 8034 */
extern char     dl_nv_tag_b[4];         /* 803f */
extern uint8_t  dl_nv_retries;          /* 8045 */
extern uint8_t  dl_nv_delay_min;        /* 8070 */
extern uint8_t  dl_nv_delay_sec;        /* 8071 */
extern uint16_t dl_nv_retry_max;        /* 8072 */
extern uint8_t  dl_nv_mode_8074;        /* 8074 */
extern uint8_t  dl_nv_alt;              /* 8079  bit 0 */
extern uint8_t  dl_target_region;       /* 807a  1 = below 0xd0000, 2 = above, 4 = ... */
extern uint8_t  dl_nv_result;           /* 807c */
extern uint16_t dl_dial_pos;            /* e098 */
extern uint16_t dl_rx_remaining;        /* e0a4 */
extern uint8_t  dl_link_status;         /* e0bd */
extern uint8_t  dl_rx_status;           /* e0c1 */
extern uint8_t  dl_evt_data_pending;    /* e0c5 */
extern uint8_t  dl_evt_link_pending;    /* e0c6 */
extern uint8_t  dl_rx_flag_f55a;        /* f55a */
/* Defined in dl_agent.c (declared there with their RAM segment; this header is not included by that module): */
extern uint32_t dl_timeout_ticks;       /* e087  tick-down timer */
extern uint16_t dl_timer16b;            /* e083 */
extern uint16_t dl_timer16a;            /* e085 */
/* Defined in the C modules that include this header.  The pragma names the RAM segment the link places a cell in
 * (MODULES gives each segment its start address); the compiler assigns the segment at a cell's FIRST declaration
 * and emits a module's uninitialised definitions in the REVERSE of that declaration order, so each segment's cells
 * are listed here from the highest address down and every owning module's cells come out in address order. */
#pragma SEG(BSS,RAM_E000)               /* e000-f0da, the agent RAM: dl_session.c owns e0d2-e0d9 */
extern void   (*dl_state_fn)(void);     /* e0d8 */
extern void   (*dl_state_next)(void);   /* e0d6 */
extern void   (*dl_state_fn2)(void);    /* e0d4  set together with dl_state_fn */
extern uint8_t  dl_evt_link;            /* e0d3 */
extern uint8_t  dl_evt_data;            /* e0d2 */
#pragma SEG(BSS,RAM_F0DB)               /* f0db-f558, block bits / CRC tables / progress records: dlb_proto.c f0db-f53e, dl_session.c f53f */
extern dl_progress_t dl_progress;       /* f53f */
extern dl_progress_t dl_progress_saved; /* f525 */
extern uint8_t  dl_crc_table_ok2;       /* f524 */
extern uint8_t  dl_crc_table_ok;        /* f523 */
extern uint16_t dl_crc_table_crc;       /* f521 */
extern uint16_t dl_crc_table[0x100];    /* f321  CRC-16 per 4 KB block, indexed by (addr >> 12) & 0xff */
extern uint16_t dl_crc_table_copy_crc;  /* f31f  CRC of the copy (table and CRC move together as 0x202 bytes) */
extern uint16_t dl_crc_table_copy[0x100];  /* f11f  second copy of dl_crc_table, compared/refreshed against it per 4 KB block */
#pragma SEG(BSS,RAM_FFFE)               /* fffe, the two bytes above the initial stack pointer */
extern uint8_t  dl_flag_fffe;           /* fffe */
#pragma SEG(BSS,BSS)

extern const char dl_dla_page[2];  /* 1bd7  ROM table (range 1b00) */

/* ----- display strings (dlb_strings.asm, chip order 6300-634b) ----- */
extern char dl_str_rx_crc_table[];      /* "Received CRC table" */
extern char dl_str_rx_block[];          /* "Received Block:" */
extern char dl_str_rx_eod[];            /* "Received EOD:" */
extern char dl_str_rx_corrupt[];        /* "Rx corrupted block" */
extern char dl_str_redial[];            /* "Redial " */

/* ----- routines outside this module (positional names = image-B logical address) ----- */
extern uint16_t dl_crc16_far(uint8_t, void *, uint16_t, uint8_t);
extern void     dl_crit_exit(void);
extern void     dl_irq_disable(void);
extern void     dl_p40_sel_bits_set2(void);
extern void     dl_status_block_check(void);
extern uint8_t dl_crc_table_load(uint8_t mode);
extern uint8_t dl_block_bits_sync(void);
extern uint8_t dl_progress_sync(void);
extern void dl_block_bits_clear(void);
extern uint8_t dl_crc_table_scan(uint8_t flags);
extern void     dl_xm_tx_start(void);
extern void dl_main_loop(void);
extern void dl_appl_start(void);
extern void dl_progress_act(uint8_t arg);
extern uint8_t eecfg_read_byte74(uint8_t *dst);
extern void     dl_wdog_strobe(void);
extern void     dl_modem_r3_00(void);
extern void     dl_line_release(void);
extern void     dl_callback_after(uint32_t);
extern void     dl_busy_wait(uint16_t);
extern void display_puts_pad_to(char *s, uint8_t pos, uint8_t last);
extern uint8_t fmt_u32_radix(char *buf, uint32_t val, uint8_t radix);
extern void display_label_u32(char *label, uint32_t val, uint8_t fmt, uint8_t top);
extern void dl_progress_enter_state14(uint8_t arg);
extern void dl_progress_step15(uint8_t arg);
extern void dl_crc_table_write(uint8_t arg);
extern void dl_progress_enter_state18(uint8_t arg);
extern void dl_crc_table_update(uint32_t addr, uint16_t crc);
extern void dl_block_bit_clear(uint32_t addr);
extern uint8_t dl_block_bits_all_clear(void);
extern uint8_t dl_msg_build_status_bits(struct dl_msg *m);
extern uint8_t dl_msg_build_type4(struct dl_msg *m);
extern uint16_t dl_dial_put_8(void);
extern void dl_u32_seg_base_store(uint32_t v, uint32_t *dst);
extern void dl_page_bit_set(uint32_t base, uint32_t addr);
extern void dl_blocks_write_clean(uint32_t base);
extern void phys_to_bank_window(uint32_t phys, uint16_t *off, uint8_t *bank);
extern void dl_flash_write_block(uint8_t *buf, uint32_t addr, uint16_t len);
extern void dl_sector_erase(uint32_t phys, uint8_t code);
extern void     dl_xm_init(void);
extern void     dl_xm_rx_start(void);
extern void     dl_xm_send_ack(void);
extern void     dl_xm_tx_block(uint16_t);
extern void     dl_xm_tx_abort(void);
extern void     dl_xm_send_eot(void);
extern uint8_t *dl_xm_buf_rd_advance(uint16_t);
extern void     dl_xm_idle(void);
extern void     dl_asci1_config(uint16_t);
extern uint8_t  dl_xm_is_idle(void);
extern uint8_t eecfg_read_blk42(uint8_t *dst);
extern uint8_t eecfg_write_dla_sel(uint8_t v);
extern uint8_t eecfg_write_byte74(uint8_t v);
extern uint8_t eecfg_write_byte23(uint8_t v);
extern uint8_t eecfg_write_sig18(uint16_t v);
extern void     dl_ram_restart_app(uint16_t);  /* RAM copy f84e (dlb_flashprog.asm) */

/* ----- this module ----- */
void dl_session_begin(void);
void dl_dispatch_event(void);
void dl_state_idle(void);
void dl_sched_next_state(void);
void dl_st_wait_a(void);
void dl_st_dial_a(void);
void dl_st_wait_b(void);
void dl_st_dial_wait_a(void);
void dl_st_connect_wait_a(void);
void dl_st_rx_table(void);
void dl_rx_crc_table(void);
void dl_st_rx_ready(void);
void dl_st_dial_b(void);
void dl_state_idle_b(void);
void dl_st_dial_wait_b(void);
void dl_st_connect_wait_b(void);
void dl_rx_block_handler(void);
void dl_st_rx_blocks(void);
void dl_rx_block_write(uint16_t len);
void dl_rx_eod(void);
void dl_st_rx_data(void);
void dl_st_wait_c(void);
void dl_st_dial_c(void);
void dl_st_dial_wait_c(void);
void dl_st_connect_wait_c(void);
void dl_redial_schedule(uint32_t ticks);
void dl_redial_decide(void);
void dl_session_abort(uint8_t code);
void dl_session_end(uint8_t code);
void dl_dma0_stop(void);
void dl_dma0_start(void);
void dl_dma0_copy(uint32_t dst, uint32_t src, uint32_t len, uint16_t mode);
void dl_dma0_copy_mem(uint32_t dst, uint32_t src, uint32_t len);
#endif
