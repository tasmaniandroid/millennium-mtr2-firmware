/* SLE4442.H -- prototypes of MODULES\SLE4442.C, the SLE4442 protected-memory card transport (mods-2.11 feature,
   built only with MODS=SLE4442).  The SLE4442 is a 2-wire synchronous card on the same contacts the resident
   SLE4406 driver bit-bangs: I/O on port 0xC0 bit1 (CARD_DO_BIT, bidirectional), clock on 0xC1 bit3 (CARD_SK_BIT,
   through card_bus_c1_shadow), reset on 0xC2 bit3 (through card_power_status_flags).  Written from the public
   Infineon SLE4442 data sheet; the card was never in the original firmware.

   Card layout used by this mod (main memory, 256 bytes; the issuer writes it):
     main[0..12]   the 13-byte card record exactly as the terminal's native reader would read it off a prepaid
                   card (manufacturer and issuer areas, serial, check byte, counter stages); the recognition
                   path is unchanged and sees this record
     main[16..17]  units balance, unsigned 16-bit little-endian (value and debit go here, not to the stages)
     main[13..15], main[18..255]  unused by the mod */
#ifndef SLE4442_H
#define SLE4442_H

#include "TYPES.H"

#define SLE_OK            0
#define SLE_NO_CARD       1      /* reset produced no plausible answer-to-reset                              */
#define SLE_PSC_FAIL      2      /* programmable security code mismatch: writes stay locked                   */
#define SLE_VERIFY_FAIL   3      /* post-write read-back mismatch                                            */
#define SLE_BAD_PARAM     4

#define SLE_BALANCE_ADDR  16     /* main[16..17] = units balance                                             */
#define SLE_RECORD_LEN    13     /* main[0..12]  = the card record                                           */

uint8_t sle4442_reset(uint8_t *atr4);                               /* reset, capture the 4-byte ATR          */
uint8_t sle4442_read_main(uint8_t addr, uint8_t *buf, uint16_t len); /* READ MAIN MEMORY, no PSC needed       */
uint8_t sle4442_read_security(uint8_t *sec4);                       /* READ SECURITY MEMORY (byte 0 = tries)  */
uint8_t sle4442_verify_psc(const uint8_t *psc3);                    /* present the PSC; SLE_OK unlocks writes */
uint8_t sle4442_update_main(uint8_t addr, uint8_t data);            /* UPDATE MAIN MEMORY + read-back verify  */

#endif
