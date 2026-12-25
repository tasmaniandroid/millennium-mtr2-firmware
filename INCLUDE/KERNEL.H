/* KERNEL.H -- tasks, events, software timers, RTC/date and boot state */
#ifndef KERNEL_H
#define KERNEL_H

#include "TYPES.H"

/* constants moved from boot.c for the allocator extractor */
#define BSF_STAGE34_DONE   0x40
#define BSF_RESET_HANDLED  0x80
#define BSF_STAGE_MASK     0x3c
#define BSF_NOSTART_MASK   0x4a
#define BSF_JUMP_MASK      0xac

#define CRAFT_TASK_ID      0x11      /* task signalled with the smartcard-check verdict */

#define TASK_MENU 0x11                     /* UI "task 0x11" menu-node engine                      */

#define CARD_MSG_TASK_ID 0x21          /* task id used by card_msg_task / route layer (inferred from the call args) */

/* moved from bank_00.c for the allocator extractor */
extern const uint8_t rtc_month_len_2473[24];

/* ---- ROM handler bodies installed into the slots (bank_00 resident code, hand asm) ---- */

/* ---- ROM constants ---- */
#define SECS_PER_DAY   86400UL            /* u32 at ROM 246d (80 51 01 00) */

/* constants moved from bank_1e.c for the allocator extractor */
#define TASK_PERIPH 0x1b

/* Task ids (kernel/rtos-kernel.md numbering) and event-log module ids. */
#define PCHAN_A_TASK        0x33
#define PCHAN_B_TASK        0x35

/* ---- types the modules of one bank shared (one definition each) ---- */
typedef struct mnode { uint8_t a, nxt, fl, x, tab[1]; } mnode_t;
typedef struct { uint8_t b0, b1, rd, wr; } ring_hdr_b03;
struct ctl_ent { uint8_t b0; uint8_t type; uint8_t b2; uint8_t b3; uint16_t ref; uint8_t pad[4]; };
struct ent { uint8_t state; };
struct flagbyte { uint8_t b; };
struct lcfg { uint8_t b0, b1, b2, b3; };
struct msg_reply_c72 { uint8_t pad[3]; uint16_t len; uint8_t data[1]; };
struct nvh { uint16_t w0; uint16_t w2; uint8_t type; uint8_t b5; };
struct nvh7 { uint16_t w0; uint16_t w2; uint8_t type; uint16_t len; };
struct opc_rec { uint8_t cls; uint8_t b1; uint16_t size; uint16_t dst; uint16_t len; uint16_t src; };
struct rng_ent { uint16_t w0, w1, w2; };
struct sm_cfg { uint8_t unk_00[2]; uint16_t t_seize; uint16_t t_settle; uint16_t t_dial; uint16_t unk_08; uint8_t unk_0a[4]; uint16_t t_connect; uint8_t unk_10[0x22 - 0x10]; uint8_t flags_22; };
struct w72_date { uint16_t year; uint8_t f[5]; };
struct w72_hdr { uint8_t tag; uint8_t b1; uint16_t w; };

/* ---- data declared by more than one module (one declaration each) ---- */
extern const uint8_t b63_pad_5239[256];
extern const uint16_t crc16_ccitt_kermit_tbl[256];
extern const uint8_t frm_init[0x20];
extern struct lcfg line_cfg[];
extern struct ctl_ent ncc_rec_tab_a_ctl_ent[];
extern struct ctl_ent ncc_rec_tab_b_ctl_ent[];
extern const uint8_t nib_char_tab_3212[];

/* ---- functions: one prototype each, as defined ---- */
uint32_t strtoul(uint8_t *s, uint16_t b, uint16_t c);
void uart1_idle_handlers_on_reset(void);

#endif
