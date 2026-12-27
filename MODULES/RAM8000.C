/* RAM8000.C -- the RAM map 8000-86E5 (RAM8).
   Every RAM cell of the range is defined once, in address order, the unused gaps as pad_XXXX arrays.
   The modules that use a cell see its declaration in GLOBALS.H.

   Layout: SLINK places BSS in link order, and with the ROM's link order at most 315 of the 1,010 cells of
   8766-CC80 could sit in a module that uses them, so the original kept its RAM as one map in address
   order (the period ram.c idiom); this unit reproduces it.  Where it lands:
     8000-86E5  segment RAM8, FW.LNK (RAM8,start=8000h): below the C library's BSS

   SC180 lays a module's BSS out in REVERSE order of first declaration (headers included), so the block
   below declares every object of this file highest address first, before any header that declares it:
   do not reorder it, and keep cell declarations out of the headers included above it.

   Only the headers that define the cells' types are included, not GLOBALS.H: SC180 1.60d holds 3,903
   symbols per file (Fatal error 1027), and the whole map with every cell type already comes close.  A type
   that exists only inside a GLOBALS.H declaration is defined here with its cell.  Cell types are spelled
   by their typedef: `struct Config config_image;` (tag spelled like its typedef) would allocate nothing.
   */
#include "TYPES.H"

/* early declarations, highest address first (see above) */
extern uint16_t sram_magic_marker_d;
extern uint16_t sram_magic_marker_c;
extern uint8_t pad_86e1[1];
extern uint8_t ram_u8_86e0;
extern struct provision_table provision_table_checksum;
extern union stats_record_block_u stats_record_block;
extern union ncc_terminal_id_u ncc_terminal_id;
extern union ncc_l2_flags_u ncc_l2_flags;
extern uint8_t ncc_l2_ctrl;
extern uint8_t ncc_tx_seq;
extern uint8_t line_event_notify_enable;
extern union asci1_b03_tx_count_u asci1_b03_tx_count;
extern union msg_record_buf_ptr_u msg_record_buf_ptr;
extern struct ncc_data_frame ncc_data_frame_buf;
extern struct ncc_ctl_frame ncc_ctl_frame_buf;
extern uint8_t *ncc_tx_frame;
extern uint8_t asci1_b03_tx_abort;
extern uint8_t asci1_b03_tx_cur;
extern uint8_t asci1_b03_tx_param;
extern union asci1_b03_tx_len_u asci1_b03_tx_len;
extern uint8_t ncc_slots_8124[3][0x107];
extern uint8_t ncc_nack_count;
extern uint8_t ncc_rx_retry_count;
extern uint8_t ncc_rx_state;
extern uint8_t ncc_rx_ack_flags;
extern uint8_t ncc_slot_index;
extern uint8_t rx_ctrl_class;
extern uint8_t ram_811d;
extern uint8_t ram_811c;
extern uint8_t *ncc_slot_ptr;
extern uint8_t *ncc_rx_data_ptr;
extern uint16_t ncc_rx_remaining;
extern uint8_t ncc_rx_error_code;
extern uint8_t ncc_rx_next_seq;
extern uint8_t ncc_rx_seq_cur;
extern int16_t ncc_rx_bytes_left;
extern int16_t ncc_rx_record_len;
extern uint8_t *ncc_rx_frame_ptr;
extern uint8_t *ncc_rx_frame_accepted_ptr;
extern uint8_t *ncc_rx_record_desc_ptr;
extern uint8_t ncc_conn_seen;
extern uint8_t ncc_conn_cfg_copy;
extern uint16_t ncc_tx_kick_arg;
extern uint16_t ncc_connect_tmo;
extern uint16_t ncc_l2_timeouts;
extern uint8_t line_call_step_counter;
extern uint16_t sram_magic_marker_a;
extern uint8_t dl_settings_tail_image[128];
extern uint8_t pad_807d[1];
extern uint8_t boot_stage;
extern uint8_t dl_misc_block_image[22];
extern uint8_t pad_8045[33];
extern uint8_t config_hook_count;
extern uint8_t pad_8028[28];
extern uint8_t hook_count_nv_image;
extern uint8_t dl_settings_block_image[1];
extern uint8_t ram_u8_8025;
extern uint8_t ram_u8_8024;
extern uint8_t ram_u8_8023;
extern uint8_t ram_u8_8022;
extern uint8_t ram_u8_8021;
extern uint8_t ram_u8_8020;
extern union dl_status_block_view dl_status_block;
extern uint16_t dl_block_check;
extern uint8_t port40_out_shadow;
extern uint8_t pad_8000[2];

#include "NCCFRAME.H"
#include "NCCPROV.H"
#include "RAMVIEWS.H"

/* segment RAM8 (FW.LNK): this pragma must stay in effect to the end of the file */
#pragma SEG(BSS,RAM8)

/* ===== 0x8000-0x8FFF  low RAM: boot/NCC L2, kernel vars, card/APDU session ===== */
uint8_t pad_8000[2];                         /* 8000: unused RAM 8000-8001 */
uint8_t port40_out_shadow;                   /* 8002: shadow of output port 0x40 (hardware-ports.md) | output latches for 0x40 / 0x41 */
uint16_t dl_block_check;                     /* 8003: dl status block, naming-fidelity */
union dl_status_block_view dl_status_block;  /* 8005: dl status block (0x1b B, 8005..801f: the fields dl_block_fill_status writes, checksummed into dl_block_check); .f typed members, .raw bytes */

/* --- DLA: DLA hand-off --- */
uint8_t ram_u8_8020;                         /* 8020 */
uint8_t ram_u8_8021;                         /* 8021 */
uint8_t ram_u8_8022;                         /* 8022 */
uint8_t ram_u8_8023;                         /* 8023 */
uint8_t ram_u8_8024;                         /* 8024 */
uint8_t ram_u8_8025;                         /* 8025 */
uint8_t dl_settings_block_image[1];          /* 8026 */

/* --- HK: hook tables --- */
uint8_t hook_count_nv_image;                 /* 8027 */
uint8_t pad_8028[28];                        /* 8028: unused RAM 8028-8043 */
uint8_t config_hook_count;                   /* 8044 */
uint8_t pad_8045[33];                        /* 8045: unused RAM 8045-8065 */

/* --- DLA: DLA hand-off --- */
uint8_t dl_misc_block_image[22];             /* 8066 */
uint8_t boot_stage;                          /* 807c: stage byte tested against 0x10 */
uint8_t pad_807d[1];                         /* 807d: unused RAM 807d-807d */
uint8_t dl_settings_tail_image[128];         /* 807e */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint16_t sram_magic_marker_a;                /* 80fe */
uint8_t line_call_step_counter;              /* 8100 */

/* --- NCC: NCC network link --- */
uint16_t ncc_l2_timeouts;                    /* 8101: three timeouts (ticks) */
uint16_t ncc_connect_tmo;                    /* 8103: three timeouts (ticks) */
uint16_t ncc_tx_kick_arg;                    /* 8105: three timeouts (ticks) */
uint8_t ncc_conn_cfg_copy;                   /* 8107 */
uint8_t ncc_conn_seen;                       /* 8108 */
uint8_t *ncc_rx_record_desc_ptr;             /* 8109: current record descriptor */
uint8_t *ncc_rx_frame_accepted_ptr;          /* 810b: frame accepted for dispatch */
uint8_t *ncc_rx_frame_ptr;                   /* 810d: frame just received (asm _ncc_rx_frame_ptr) */
int16_t ncc_rx_record_len;                   /* 810f: / 8111 (signed: ROM uses __icmp) */
int16_t ncc_rx_bytes_left;                   /* 8111: 810f / 8111 (signed: ROM uses __icmp) */
uint8_t ncc_rx_seq_cur;                      /* 8113 */
uint8_t ncc_rx_next_seq;                     /* 8114 */
uint8_t ncc_rx_error_code;                   /* 8115 */

/* --- SIO: serial I/O (ASCI, CSIO) --- */
uint16_t ncc_rx_remaining;                   /* 8116 */
uint8_t *ncc_rx_data_ptr;                    /* 8118 */
uint8_t *ncc_slot_ptr;                       /* 811a: current slot pointer; base = ram:8124 */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint8_t ram_811c;                            /* 811c */

/* --- SIO: serial I/O (ASCI, CSIO) --- */
uint8_t ram_811d;                            /* 811d */
uint8_t rx_ctrl_class;                       /* 811e */
uint8_t ncc_slot_index;                      /* 811f: loop counter */
uint8_t ncc_rx_ack_flags;                    /* 8120: (written by the parser, read by the L2 task) */
uint8_t ncc_rx_state;                        /* 8121 */

/* --- NCC: NCC network link --- */
uint8_t ncc_rx_retry_count;                  /* 8122 */
uint8_t ncc_nack_count;                      /* 8123 */
uint8_t ncc_slots_8124[3][0x107];            /* 8124: , byte +6 = slot index */
union asci1_b03_tx_len_u { uint16_t w; struct { uint8_t lo, hi; } b; } asci1_b03_tx_len; /* 8439 */
uint8_t asci1_b03_tx_param;                  /* 843b */
uint8_t asci1_b03_tx_cur;                    /* 843c */
uint8_t asci1_b03_tx_abort;                  /* 843d: ram:???? [low inferred] - ADDRESS UNRESOLVED (set in ncc_l2_reset); place via linker/unknown */
uint8_t *ncc_tx_frame;                       /* 843e: the frame currently being built */
struct ncc_ctl_frame ncc_ctl_frame_buf;      /* 8440 */
struct ncc_data_frame ncc_data_frame_buf;    /* 8547 */
union msg_record_buf_ptr_u { uint16_t w; uint8_t *p; } msg_record_buf_ptr; /* 864e: NCC tx frame write cursor (near address) | tx buffer write cursor (RE: msg_out_ptr) */
union asci1_b03_tx_count_u { uint16_t w; int16_t sw; struct { uint8_t lo, hi; } b; } asci1_b03_tx_count; /* 8650: (signed: ROM uses __icmp) */
uint8_t line_event_notify_enable;            /* 8652 */
uint8_t ncc_tx_seq;                          /* 8653 */
uint8_t ncc_l2_ctrl;                         /* 8654 */
union ncc_l2_flags_u { uint16_t w; struct { uint8_t lo, ncc_l2_status; } b; } ncc_l2_flags; /* 8655: (8655/8656 also written as one word) */
union ncc_terminal_id_u ncc_terminal_id;     /* 8657 */
union stats_record_block_u stats_record_block; /* 865c */
struct provision_table provision_table_checksum; /* 86a4: 0x3c block (b0 = sum8) */

/* --- STB: stubs --- */
uint8_t ram_u8_86e0;                         /* 86e0: byte cleared at boot (clear_86e0_stub, called from hw_init_clear_ram); below the canary words 86e2/86e4 */
uint8_t pad_86e1[1];                         /* 86e1: unused RAM 86e1-86e1 */

/* --- HW: hardware and boot (ports, board, CPU setup) --- */
uint16_t sram_magic_marker_c;                /* 86e2 */
uint16_t sram_magic_marker_d;                /* 86e4 */
