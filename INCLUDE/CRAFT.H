/* CRAFT.H -- craft (installer) menu */
#ifndef CRAFT_H
#define CRAFT_H

#include "TYPES.H"

/* result codes handed to craft_smartcard_result_sig (same 0xA0xx family as the card/apdu codes) */
#define CRAFT_SC_RES_PASS  0xA013u   /* signalled as 0x0100 to task 0x11 [inferred: smartcard check ok]   */
#define CRAFT_SC_RES_FAIL  0xA014u   /* signalled as 0x0200 to task 0x11 [inferred: smartcard check failed] */

/* ---- types the modules of one bank shared (one definition each) ---- */
typedef struct l0c_item { uint16_t id; uint8_t flags; uint16_t msg_a; uint16_t msg_b; uint8_t (*handler)(int, int, int); uint8_t *aux; } l0c_item;
typedef struct l0c_qrec { uint8_t tag; uint8_t pad_01[3]; uint16_t unk_04; uint8_t data[1]; } l0c_qrec;
struct tar_band { uint16_t charge; int16_t period; int16_t len; int16_t first_step; };
struct tar_ent { uint16_t a, b, c; };
struct twr_ent { uint16_t key; uint8_t val; };
typedef struct l0c_grp { uint16_t id; uint8_t mode; uint8_t flags; uint16_t *timeout_p; l0c_item *items; uint8_t count; uint8_t (*gate_fn)(void); uint8_t (*done_fn)(int, int); void (*leave_fn)(void); } l0c_grp;
struct twr { uint8_t h0, h1, h2, h3, mode4, v5, h6; struct twr_ent e[200]; };

/* ---- data declared by more than one module (one declaration each) ---- */
extern const uint16_t craft_msg_count;
extern const char craft_msg_en[79][40];
extern const char craft_msg_es[79][40];
extern const char craft_msg_fr[79][40];
extern uint8_t *craft_msg_lang_tbl[3];

#endif
