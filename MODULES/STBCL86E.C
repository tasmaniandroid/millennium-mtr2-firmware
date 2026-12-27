/* STBCL86E.C -- Bank-06 stub: clears variable 0x86e0 (clear_86e0_stub).
 * 1 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "HW.H"
#include "CARD.H"
#include "EEPROM.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

struct ptab;

struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void clear_86e0_stub(void);

void clear_86e0_stub(void) { ram_u8_86e0 = 0; }   /* boot: hw_init_clear_ram calls it via its veneer */
