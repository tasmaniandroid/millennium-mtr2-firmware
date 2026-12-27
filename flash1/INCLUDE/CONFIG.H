/* config.h -- the terminal config / provisioning image.
 *  DRAFT -- the byte layout is only
 * partly mapped; the field set is best pinned against mm_manager's config tables (Table 0x15
 * Terminal Access Parameters, Table 0x49 Rate Table), which deliver exactly this data.
 */
#ifndef MM_CONFIG_H
#define MM_CONFIG_H

#include <STDINT.H>


/* Validation signature words. The firmware accepts the EEPROM only if three 16-bit words match,
 * at EEPROM word addresses 0x00 / 0x90 / 0x18 (the 0x18 word also lives at image offset 0x18,
 * i.e. config_sig_1f2e @ 0x96e8). */
#define CONFIG_SIG0        0xA5C4    /* EEPROM word 0x00                                        */
#define CONFIG_SIG1        0x5A3B    /* EEPROM word 0x90                                        */
#define CONFIG_SIG2        0x1F2E    /* EEPROM word 0x18 == image +0x18                         */

/* The 156-byte provisioning image: struct config_rec / Config, see config_type.h (type only). Notes kept here:

 * Anchors pinned (magic, two signatures, install_mode, sel_count); the bulk is still TODO and maps to mm_manager
 * Table 0x15/0x49 fields (our number, NCC#s, call-in schedule, CDR threshold, rate table).
 * IN-SERVICE GATE: a unit is treated as provisioned/in-service when `sig2 == CONFIG_SIG2` (0x1F2E). */
#include "CONFIGTY.H"


/* `extern Config config_image;` (@ 0x96d0) lives in globals_ram.h, the one declaration of every RAM cell. */

/* API (bank_06). Addresses are NKA1X02's. */
int16_t  config_load(void);          /* 0x72d2 -- read from EEPROM, validate, default on failure  */
extern uint8_t config_save(const void *src, uint8_t off, uint16_t len); /* 0x75a3 -- write image back   */
uint8_t  config_image_valid(uint8_t mode);  /* bank_0f:79f9 -- the in-service predicate            */
uint8_t  config_validate(void);      /* 0x77f1 -- re-read + check the three EEPROM signatures      */
/* config_block_rw (0x78a3); eeprom_* in drivers/eeprom.c.                                         */

#endif /* MM_CONFIG_H */
