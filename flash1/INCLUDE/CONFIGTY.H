/* config_type.h -- TYPE ONLY: the 156-byte provisioning image struct (struct config_rec / Config) and CONFIG_SIZE.
 * The tag is deliberately NOT spelled `Config`: SC180 1.60d mis-handles `struct Config x;` when the tag has the same
 * spelling as its typedef (the object is not a struct: Error 423, definitions allocate nothing). Use the typedef
 * `Config x;` for definitions, or `struct config_rec x;` -- globals_ram.h declares `extern struct config_rec config_image;`.
 * Included by config.h (API prototypes, signatures) and by every TU that dereferences config_image. */
#ifndef MM_CONFIG_TYPE_H
#define MM_CONFIG_TYPE_H
#include <STDINT.H>
#define CONFIG_SIZE        0x9c      /* 156 bytes; RAM image `config_image` @ 0x96d0            */
/* The 156-byte provisioning image. Anchors now pinned (magic, two signatures, install_mode,
 * sel_count); the bulk is still TODO and maps to mm_manager Table 0x15/0x49 fields (our number,
 * NCC#s, call-in schedule, CDR threshold, rate table).
 *
 * IN-SERVICE GATE: a unit is treated as provisioned/in-service when `sig2 == CONFIG_SIG2`
 * (0x1F2E) -- checked in ~25 places; a bad signature routes to the out-of-service / unprovisioned
 * paths. `install_mode` (+0x02, values 0-3) is the secondary install-state field (3 is likely
 * fully in-service; unconfirmed). (Earlier guess ram:9857 is NOT the gate -- it is a latched
 * terminal-condition bitfield;  */
typedef struct config_rec {
    uint16_t magic;                     /* +0x00  == CONFIG_SIG0 (0xA5C4) */
    uint8_t install_mode;               /* +0x02  install / in-service state (0-3) */
    uint8_t sel_count;                  /* +0x03  selection count (& 7) */
    uint8_t prov_ncc_num1_head[6];      /* +0x04  was ram cell prov_ncc_num1_head */
    uint8_t prov_ncc_num2_head[6];      /* +0x0a  was ram cell prov_ncc_num2_head */
    uint8_t prov_ncc_speed_flag;        /* +0x10  was ram cell prov_ncc_speed_flag */
    uint8_t prov_msg_record_bytes[4];   /* +0x11  was ram cell prov_msg_record_bytes */
    uint8_t startup_delay_bcd;          /* +0x15  was ram cell startup_delay_bcd */
    uint8_t startup_select_char;        /* +0x16  was ram cell startup_select_char */
    uint8_t prov_dial_select_flags;     /* +0x17  was ram cell prov_dial_select_flags */
    uint16_t sig2;                      /* +0x18  == CONFIG_SIG2 (0x1F2E) -- the in-service signature gate */
    uint8_t prov_dial_prefix_ab[10];    /* +0x1a  was ram cell prov_dial_prefix_ab */
    uint8_t prov_craft_tel_number[0x4e];/* +0x24  was ram cell prov_craft_tel_number */
    uint8_t dla_window_index;           /* +0x72  was ram cell dla_window_index */
    uint8_t raw_73[2];                  /* +0x73  TODO */
    uint8_t config_sel_hi_byte;         /* +0x75  was ram cell config_sel_hi_byte */
    uint8_t raw_76[6];                  /* +0x76  TODO */
    uint8_t config_sel_lo_byte;         /* +0x7c  was ram cell config_sel_lo_byte */
    uint8_t raw_7d[3];                  /* +0x7d  TODO */
    uint8_t prov_dial_prefix_c[6];      /* +0x80  was ram cell prov_dial_prefix_c */
    uint8_t prov_ncc_num1_tail[4];      /* +0x86  was ram cell prov_ncc_num1_tail */
    uint8_t prov_ncc_num2_tail[6];      /* +0x8a  was ram cell prov_ncc_num2_tail */
    uint16_t sig1;                      /* +0x90  == CONFIG_SIG1 (0x5A3B) */
    uint8_t raw_92[10];                 /* +0x92  TODO */
} Config;                    /* sizeof == CONFIG_SIZE (156)                                      */
#endif /* MM_CONFIG_TYPE_H */
