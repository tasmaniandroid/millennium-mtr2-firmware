/* EEPROM.H -- Microwire EEPROM and the configuration image */
#ifndef EEPROM_H
#define EEPROM_H

#include "TYPES.H"

/* constants moved from bank_06.c for the allocator extractor */
#define EE_SK_BIT   0x80
#define EE_EWEN     0x30
#define EE_WRITE    0x40
#define EE_EWDS     0x00

/* Validation signature words. The firmware accepts the EEPROM only if three 16-bit words match,
 * at EEPROM word addresses 0x00 / 0x90 / 0x18 (the 0x18 word also lives at image offset 0x18,
 * i.e. config_sig_1f2e @ 0x9724). */
#define CONFIG_SIG0        0xA5C4    /* EEPROM word 0x00                                        */
#define CONFIG_SIG1        0x5A3B    /* EEPROM word 0x90                                        */
#define CONFIG_SIG2        0x1F2E    /* EEPROM word 0x18 == image +0x18                         */

/* ---- "dtmf_sess" (task 0x0c) session control --------------------------------------------------- */
#define CONFIG_SIG2_OK 0x1F2E

/* ---- types the modules of one bank shared (one definition each) ---- */
struct evrec { uint8_t f; uint8_t a[2]; uint8_t b[8]; };
struct ptab { uint8_t op; uint8_t pad1[3]; uint16_t w4; uint16_t w6; uint16_t w8; };
struct r57_rec { uint8_t pad[7]; int32_t x; };
struct sum8_rec { uint8_t sum; uint8_t flag; };
struct trec { uint8_t flags; uint8_t sum; uint8_t d[5]; int32_t l7; uint8_t pad[4]; };

/* ---- data declared by more than one module (one declaration each) ---- */
extern const uint8_t b06_cfg_default_7212[117];
extern const uint8_t b06_cfg_default_7288[6];
extern const uint8_t b06_cfg_default_728f[31];
extern const uint8_t rom_const_7287;
extern const uint8_t rom_const_728e;



#endif
