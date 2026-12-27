/* AGENT.C -- from src/flash1/dl_b/dl_agent.c */
#pragma SEG(CONST,CODE)
/* dl_agent.c -- "Download Appl 0.95" image B, logical 1060-1a3c: byte-exact C (SC180 1.60d).
 * The download agent's line handling: modem status-bit debounce slots, the INT2 timers, the dl status block
 * check against the application's copy in shared RAM, the callback digit string, and the state machine that
 * dials the callback number and drives the modem registers (one handler per state, dl_line_state_fn).
 * Modem status bits arrive through dl_debounce_tick (dlb_kern.asm): slot N watches one r2 bit mask with the
 * period / on / off thresholds of dl_nv_body.deb[N]; slot.state is the debounced bit.
 */
#include "DLB.H"

/* --- the CRC-sealed parameter block shared with the application (dl_nv_body 8005h, 33 B used here; defaults dl_status_default) --- */
typedef struct {
    unsigned char  start_ticks;      /* 8005 */
    unsigned char  f1;               /* 8006 */
    unsigned char  retry_max;        /* 8007 */
    unsigned int   wait_8008;        /* 8008 */
    unsigned int   wait_800a;        /* 800a */
    unsigned char  wait_800c;        /* 800c */
    unsigned char  wait_800d;        /* 800d */
    unsigned char  dial_tone_ticks;  /* 800e */
    unsigned char  dial_gap_ticks;   /* 800f */
    unsigned char  flag_8010;        /* 8010 */
    unsigned char  deb[7][3];        /* 8011: debounce period, on threshold, off threshold per slot */
} dl_nv_body_t;
extern dl_nv_body_t dl_nv_body;              /* 8005 */
extern unsigned int dl_nv_crc;              /* 8003: CRC-16 of the status block */
extern unsigned char dl_settings_block_image[];  /* 8026 */
extern unsigned char dl_nv_phase;        /* 8027 */
extern unsigned char dl_nv_callback_bcd[];       /* 8066: callback number, 10 BCD bytes */
extern unsigned char dl_nv_mode_8074;            /* 8074: 1 selects the mode-1 modem register sequences */
extern unsigned char dl_nv_alt;                  /* 8079 */
extern unsigned char dl_target_region;           /* 807a */
extern unsigned char dl_nv_result;               /* 807c */
extern unsigned char dl_settings_tail_image[];   /* 807e */
extern unsigned char dl_rx_flag_f55a;               /* f55a */

/* --- debounce slots (dlb_kern.asm dl_debounce_tick) --- */
typedef struct {
    unsigned char countdown;
    unsigned char state;
    unsigned char bitmask;
    unsigned char count;
    unsigned char f4;
    unsigned char reload;
    unsigned char on_thresh;
    unsigned char off_thresh;
} dl_debounce_slot_t;
extern unsigned char dl_dial_tone_ticks;         /* e01e  (dlb_kern.asm) */
extern unsigned char dl_dial_gap_ticks;          /* e01f */
extern unsigned char dl_dial_done;               /* e020 */
extern unsigned char dl_cell_e022;               /* e022 */
extern unsigned char dl_callback_digits[21];     /* e023 */
/* this module's RAM (e03c-e08a; the link places it after the dial sequencer cells of dlb_kern.asm), listed from the
 * highest address down: the compiler emits a module's uninitialised definitions in the reverse of their declaration */
#pragma SEG(BSS,RAM_E000)
unsigned long dl_timeout_ticks;                  /* e087  32-bit tick-down timer */
unsigned int dl_timer16a;                        /* e085 */
unsigned int dl_timer16b;                        /* e083 */
void (*dl_line_state_fn)(void);                  /* e081 */
unsigned int dl_word_e07f;                       /* e07f */
unsigned char dl_retry_count;                    /* e07e */
dl_debounce_slot_t dl_debounce_slots[8];         /* e03e-e07d */
unsigned char dl_debounce_active;                /* e03d */
unsigned char dl_debounce_mask;                  /* e03c */
#pragma SEG(BSS,BSS)

/* --- other ranges of the image; far_<name> = the far-call veneer (4462-44f7, dlb_mmu180.asm) of the banked function <name> --- */
void display_callback_time(unsigned long hundredths);
void dl_nv_tag_a_refresh(void);
void dl_asci1_config(unsigned int arg);
unsigned char dl_xm_is_idle(void);
unsigned char dl_xm_tx_is_idle(void);
void eecfg_read_blk22(unsigned char *p);
void eecfg_read_blk62(unsigned char *p);
void eecfg_read_dla_sel(unsigned char *p);
void eecfg_read_byte74(unsigned char *p);
void eecfg_read_byte23(unsigned char *p);
void eecfg_read_blk76(unsigned char *p);
void dl_sched_next_state(void);
void dl_session_abort(unsigned int code);

/* state handlers */
void dl_st_idle(void);
void dl_st_arm_slot0(void);
void dl_st_wait_slot0(void);
void dl_st_dial(void);
void dl_st_after_dial(void);
void dl_st_wait_slot1(void);
void dl_st_slot2_timeout(void);
void dl_st_wait_8008(void);
void dl_st_slots_settle(void);
void dl_st_line_seq_a(void);
void dl_st_line_seq_b(void);
void dl_st_wait_slot3_off(void);
void dl_st_slot3_check(void);
void dl_st_retry_wait(void);
void dl_st_retry_count(void);
void dl_st_wait_slot5(void);
void dl_st_slot5_off(void);
void dl_st_r4_0d(void);
void dl_st_r0_5b(void);
void dl_st_line_seq_c(void);
void dl_st_wait_callback(void);
unsigned char dl_chk_slots3_6_restart(void);
unsigned char dl_chk_slot2_restart(void);
void dl_callback_build(void);

/* arm debounce slot `slot` on r2 bit mask `bitmask` with the thresholds of dl_nv_body.deb[tabidx] */
void dl_debounce_arm(unsigned char slot, unsigned char bitmask, unsigned char tabidx)
{
    dl_debounce_slots[slot].countdown = dl_nv_body.deb[tabidx][0];
    dl_debounce_slots[slot].reload = dl_nv_body.deb[tabidx][0];
    dl_debounce_slots[slot].state = 0;
    dl_debounce_slots[slot].bitmask = bitmask;
    dl_debounce_slots[slot].count = 0;
    dl_debounce_slots[slot].on_thresh = dl_nv_body.deb[tabidx][1];
    dl_debounce_slots[slot].f4 = 0;
    dl_debounce_slots[slot].off_thresh = dl_nv_body.deb[tabidx][2];
    dl_debounce_mask |= dl_debounce_bit_tab[slot];
    dl_debounce_active = 1;
}

/* disarm one slot (0xff: all) */
void dl_debounce_disarm(unsigned char slot)
{
    if (slot == 0xff) {
        dl_debounce_mask = 0;
        dl_debounce_active = 0;
    } else {
        dl_debounce_slots[slot].state = 0;
        if ((dl_debounce_mask &= ~dl_debounce_bit_tab[slot]) == 0)
            dl_debounce_active = 0;
    }
}

/* INT2 hook: count the 32-bit timer down (every 100 ticks while waiting for the callback the remaining
 * hundredths go to the display routine), then the two 16-bit timers */
void dl_timers_tick(void)
{
    if (dl_timeout_ticks != 0) {
        dl_timeout_ticks--;
        if (dl_timeout_ticks % 100 == 0 && dl_line_state_fn == dl_st_wait_callback)
            display_callback_time(dl_timeout_ticks / 100);
    }
    if (dl_timer16a != 0)
        dl_timer16a--;
    if (dl_timer16b != 0)
        dl_timer16b--;
}

/* modem r0 by mode: 1Bh in mode 1, else 5Bh */
void dl_modem_r0_by_mode(void)
{
    if (dl_nv_mode_8074 == 1)
        dl_modem_reg_write(0, 0x1b);
    else
        dl_modem_reg_write(0, 0x5b);
}

/* modem r1 = 88h, then r0 by mode */
void dl_modem_r1_88_r0_by_mode(void)
{
    dl_modem_reg_write(1, 0x88);
    if (dl_nv_mode_8074 == 1)
        dl_modem_reg_write(0, 0x1b);
    else
        dl_modem_reg_write(0, 0x5b);
}

/* main-loop hook: run the current state handler */
void dl_state_run(void)
{
    (*dl_line_state_fn)();
}

void dl_nop(void)
{
}

/* agent start: idle state, counters cleared, latch 40h select bits := 2, periph init 0 */
void dl_agent_init(void)
{
    dl_line_state_fn = dl_st_idle;
    dl_word_e07f = 0;
    dl_retry_count = 0;
    dl_cell_e022 = 0;
    dl_p40_sel_bits_set2();
    dl_asci1_config(0);
}

/* check the application's dl status block against its CRC; on mismatch load the defaults and reset the
 * dependent blocks; then re-derive the per-block values, recompute the CRC, copy the mode byte */
void dl_status_block_check(void)
{
    unsigned int crc;

    crc = dl_crc16_far(0, (unsigned char *)&dl_nv_body, 0x7f, 0);
    if (dl_nv_crc != crc) {
        dl_nv_body = *(dl_nv_body_t *)dl_status_default;
        eecfg_read_blk62(dl_nv_callback_bcd);
        eecfg_read_blk22(dl_settings_block_image);
        dl_nv_result = 0;
    }
    eecfg_read_byte74(&dl_target_region);
    eecfg_read_dla_sel(&dl_nv_alt);
    eecfg_read_byte23(&dl_nv_phase);
    eecfg_read_blk76(dl_settings_tail_image);
    dl_nv_tag_a_refresh();
    dl_nv_crc = dl_crc16_far(0, (unsigned char *)&dl_nv_body, 0x7f, 0);
    dl_rx_flag_f55a = dl_target_region;
}

void dl_st_idle(void)
{
}

/* unpack the 10 BCD bytes of the callback number into dl_callback_digits (one digit per byte, 0 end),
 * set the modem up, latch 40h select bits := 7, start the 32-bit timer, enter the state machine */
void dl_callback_build(void)
{
    unsigned char *p;
    unsigned char i;

    p = dl_callback_digits;
    for (i = 0; i < 10; i++) {
        *p++ = dl_nv_callback_bcd[i] >> 4;
        *p++ = dl_nv_callback_bcd[i] & 0x0f;
    }
    *p = 0;
    dl_modem_init_regs();
    dl_p40_sel_bits_set7();
    dl_debounce_mask = 0;
    dl_timeout_ticks = dl_nv_body.start_ticks;
    dl_line_state_fn = dl_st_arm_slot0;
}

void dl_st_arm_slot0(void)
{
    if (dl_timeout_ticks == 0) {
        dl_debounce_arm(0, 2, 0);
        dl_timer16a = 600;
        dl_line_state_fn = dl_st_wait_slot0;
    }
}

void dl_st_wait_slot0(void)
{
    if (dl_debounce_slots[0].state) {
        dl_timeout_ticks = dl_nv_body.wait_800d;
        dl_line_state_fn = dl_st_dial;
    } else if (dl_timer16a == 0) {
        dl_session_abort(5);
    }
}

void dl_st_dial(void)
{
    if (dl_timeout_ticks == 0) {
        dl_dial_tone_ticks = dl_nv_body.dial_tone_ticks;
        dl_dial_gap_ticks = dl_nv_body.dial_gap_ticks;
        dl_dial_start(dl_callback_digits);
        dl_debounce_disarm(0xff);
        dl_line_state_fn = dl_st_after_dial;
    }
    if (dl_debounce_slots[0].state == 0) {
        dl_timer16a = 600;
        dl_line_state_fn = dl_st_wait_slot0;
    }
}

void dl_st_after_dial(void)
{
    if (dl_dial_done == 1) {
        dl_dial_done = 0;
        dl_debounce_arm(1, 2, 1);
        dl_debounce_arm(6, 0x10, 6);
        if (dl_nv_body.flag_8010 || dl_nv_mode_8074 == 1) {
            dl_debounce_arm(2, 4, 2);
            dl_debounce_disarm(3);
        } else {
            dl_debounce_arm(3, 0x28, 3);
        }
        dl_timer16a = 2000;
        dl_line_state_fn = dl_st_wait_slot1;
    }
}

void dl_st_wait_slot1(void)
{
    if (dl_nv_body.flag_8010 || dl_nv_mode_8074 == 1) {
        if (dl_chk_slot2_restart())
            return;
    }
    if (dl_chk_slots3_6_restart())
        return;
    if (dl_timer16a == 0)
        dl_session_abort(5);
    if (dl_debounce_slots[1].state) {
        dl_debounce_arm(2, 4, 2);
        dl_line_state_fn = dl_st_wait_8008;
        dl_timeout_ticks = dl_nv_body.wait_8008;
    }
}

void dl_st_slot2_timeout(void)
{
    if (dl_timeout_ticks == 0) {
        if (dl_nv_mode_8074 == 1) {
            dl_modem_r1_88_r0_1b();
            dl_modem_reg_write(4, 4);
        }
        dl_debounce_arm(3, 8, 3);
        dl_line_state_fn = dl_st_slots_settle;
        dl_timeout_ticks = 6000;
    }
    if (dl_debounce_slots[2].state == 0)
        dl_session_abort(5);
}

void dl_st_wait_8008(void)
{
    if (dl_chk_slot2_restart())
        return;
    if (dl_chk_slots3_6_restart())
        return;
    if (dl_timeout_ticks == 0) {
        dl_timeout_ticks = 10000;
        dl_retry_count = 0;
        dl_line_state_fn = dl_st_retry_wait;
        if (dl_nv_mode_8074 == 1)
            dl_modem_reg_write(4, 4);
    }
}

void dl_st_slots_settle(void)
{
    if (!dl_debounce_slots[3].state && !dl_debounce_slots[0].state &&
        !dl_debounce_slots[2].state && !dl_debounce_slots[1].state)
        dl_session_abort(5);
    if (dl_debounce_slots[3].state && dl_nv_mode_8074 == 1) {
        dl_modem_r1_08_r0_1b();
        dl_modem_reg_write(4, 4);
        dl_debounce_disarm(0xff);
        dl_debounce_arm(3, 8, 4);
        dl_line_state_fn = dl_st_line_seq_a;
        dl_timeout_ticks = dl_nv_body.wait_800a;
    }
    if (dl_debounce_slots[6].state && dl_nv_mode_8074 != 1) {
        dl_debounce_disarm(0xff);
        dl_debounce_arm(3, 8, 4);
        dl_line_state_fn = dl_st_line_seq_a;
        dl_timeout_ticks = 45;
    }
    if (dl_timeout_ticks == 0)
        dl_session_abort(5);
}

void dl_st_line_seq_a(void)
{
    if (dl_timeout_ticks == 0) {
        if (dl_nv_mode_8074 == 1) {
            dl_modem_r0_1b();
            dl_modem_r3_00();
            dl_asci1_config(1);
            dl_line_state_fn = dl_st_wait_slot3_off;
            dl_sched_next_state();
        } else {
            dl_modem_reg_write(1, 0x58);
            dl_modem_reg_write(4, 0x14);
            dl_modem_reg_write(0, 0x1b);
            dl_line_state_fn = dl_st_line_seq_b;
            dl_debounce_arm(5, 0x40, 5);
            dl_timeout_ticks = 11;
        }
    }
}

void dl_st_line_seq_b(void)
{
    if (dl_timeout_ticks == 0) {
        dl_modem_reg_write(1, 0x88);
        dl_modem_reg_write(4, 4);
        dl_line_state_fn = dl_st_wait_slot5;
        dl_timeout_ticks = 1000;
    }
}

void dl_st_wait_slot3_off(void)
{
    if (!dl_debounce_slots[3].state) {
        dl_timer16b = 10;
        dl_line_state_fn = dl_st_slot3_check;
    }
}

void dl_st_slot3_check(void)
{
    if (dl_timer16b == 0 && !dl_debounce_slots[3].state) {
        if (dl_xm_is_idle() == 0 || dl_xm_tx_is_idle() == 0)
            dl_session_abort(4);
    } else {
        if (dl_debounce_slots[3].state)
            dl_line_state_fn = dl_st_wait_slot3_off;
    }
}

void dl_st_retry_wait(void)
{
    if (dl_chk_slots3_6_restart())
        return;
    if (dl_chk_slot2_restart())
        return;
    if (dl_timeout_ticks == 0)
        dl_session_abort(5);
    if (!dl_debounce_slots[1].state) {
        dl_line_state_fn = dl_st_retry_count;
        dl_timeout_ticks = 5000;
    }
}

void dl_st_retry_count(void)
{
    if (dl_chk_slots3_6_restart())
        return;
    if (dl_chk_slot2_restart())
        return;
    if (dl_debounce_slots[1].state) {
        dl_timeout_ticks = 5000;
        dl_line_state_fn = dl_st_retry_wait;
        if (dl_retry_count++ > dl_nv_body.retry_max)
            dl_session_abort(5);
    }
    if (dl_timeout_ticks == 0)
        dl_session_abort(5);
}

void dl_st_wait_slot5(void)
{
    if (dl_debounce_slots[5].state) {
        dl_modem_reg_write(1, 0x88);
        dl_modem_reg_write(4, 4);
        dl_line_state_fn = dl_st_slot5_off;
        dl_timeout_ticks = 1000;
        dl_debounce_arm(3, 8, 4);
    } else if (dl_timeout_ticks == 0) {
        dl_session_abort(5);
    }
}

void dl_st_slot5_off(void)
{
    if (!dl_debounce_slots[5].state) {
        dl_modem_reg_write(4, 5);
        dl_timeout_ticks = 45;
        dl_line_state_fn = dl_st_r4_0d;
    } else if (dl_timeout_ticks == 0) {
        dl_session_abort(5);
    }
}

void dl_st_r4_0d(void)
{
    if (dl_timeout_ticks == 0) {
        dl_modem_reg_write(4, 0x0d);
        dl_timeout_ticks = 15;
        dl_line_state_fn = dl_st_r0_5b;
    }
}

void dl_st_r0_5b(void)
{
    if (dl_timeout_ticks == 0) {
        dl_modem_reg_write(0, 0x5b);
        dl_timeout_ticks = 20;
        dl_line_state_fn = dl_st_line_seq_c;
    }
}

void dl_st_line_seq_c(void)
{
    if (dl_timeout_ticks == 0) {
        dl_modem_reg_write(1, 8);
        dl_modem_reg_write(0, 0x5b);
        dl_modem_r3_00();
        dl_asci1_config(2);
        dl_line_state_fn = dl_st_wait_slot3_off;
        dl_sched_next_state();
    }
}

/* slot 3 (mode 1) or slot 6 (other modes) on -> back to the line sequence; always returns 0 */
unsigned char dl_chk_slots3_6_restart(void)
{
    if (dl_nv_mode_8074 == 1) {
        if (dl_debounce_slots[3].state) {
            dl_debounce_disarm(0xff);
            dl_modem_r1_08_r0_1b();
            dl_debounce_arm(3, 8, 4);
            dl_line_state_fn = dl_st_line_seq_a;
            dl_timeout_ticks = dl_nv_body.wait_800a;
        }
    } else {
        if (dl_debounce_slots[6].state) {
            dl_line_state_fn = dl_st_line_seq_a;
            dl_timeout_ticks = 45;
        }
    }
    return 0;
}

/* slot 2 on -> the slot-2 timeout state; returns 1 when it switched */
unsigned char dl_chk_slot2_restart(void)
{
    if (dl_debounce_slots[2].state) {
        if (dl_nv_mode_8074 == 1)
            dl_modem_r1_88_r0_1b();
        dl_line_state_fn = dl_st_slot2_timeout;
        dl_timeout_ticks = dl_nv_body.wait_800c;
        return 1;
    }
    return 0;
}

/* back to idle: periph 0, modem r0 = 19h / r3 = 80h, latch 40h select bits := 2 */
void dl_line_release(void)
{
    dl_line_state_fn = dl_st_idle;
    dl_asci1_config(0);
    dl_modem_r0_19();
    dl_modem_r3_80();
    dl_p40_sel_bits_set2();
}

/* release the line and run the callback again after `ticks` */
void dl_callback_after(unsigned long ticks)
{
    dl_p40_sel_bits_set2();
    dl_modem_r0_19();
    dl_modem_r3_80();
    dl_line_state_fn = dl_st_wait_callback;
    dl_timeout_ticks = ticks;
}

void dl_st_wait_callback(void)
{
    if (dl_timeout_ticks == 0)
        dl_callback_build();
}
