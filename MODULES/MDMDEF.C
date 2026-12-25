/* MDMDEF.C -- Modem register default initialisation.
 * Window 06, logical 7C27-7C4E; 1 C function(s).
 */
#include "TYPES.H"
#include "TCB.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "DESCBLK.H"
#include "CARDSLOT.H"
#include "PCHANQ.H"
#include "CFGTYPE.H"
#include "HW.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "EEPROM.H"
#include "GLOBALS.H"
#include "Z180.H"
#include "MDMDEF.H"
#include "MDMREG.H"






#include <STRING.H>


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
