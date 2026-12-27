/* MDMDEF.C -- Modem register default initialisation.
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
#include "MDMDEF.H"
#include "MDMREG.H"

struct ptab;

struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void modem_regs_init_defaults(void);

void modem_regs_init_defaults(void)
{
    b03_gap_64af(0, 0x19);
    b03_gap_64af(1, 0x08);
    b03_gap_64af(3, 0x80);
}
