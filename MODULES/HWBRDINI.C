/* HWBRDINI.C -- Board init: IO latches, card power lines off.
 * Window 06, logical 7C4F-7CCC; 4 C function(s).
 */
#include "TYPES.H"
#include "TIMERREQ.H"
#include "TCB.H"
#include "SLOTTAB.H"
#include "REC33.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "PCHANREC.H"
#include "NCCRING.H"
#include "NCCQUEUE.H"
#include "DESCBLK.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "PMSG.H"
#include "PCHANQ.H"
#include "NVHDR.H"
#include "NCCRECS.H"
#include "NCCPROV.H"
#include "NCCFRAME.H"
#include "DT6.H"
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CDRRECT.H"
#include "CARDTYPE.H"
#include "CARDSEC.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "APDU.H"
#include "EEPROM.H"
#include "GLOBALS.H"
#include "PERIPH.H"
#include "Z180.H"
#include "AUXDEV.H"
#include "HWBRDINI.H"






#include <STRING.H>

struct ptab;








struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };




/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void ret_stub_b06_7c4f(void);
void ret_stub_b06_7c50(void);
void card_power_lines_off(void);
void board_io_latches_init(void);

void ret_stub_b06_7c4f(void) { }

void ret_stub_b06_7c50(void) { }

void card_power_lines_off(void)
{
    /* fold the mask into the OUT (reuse the masked value in A; no reload) -- see port40_clear_bits_0_2 */
    outp(0x43, ctrl43_out_shadow &= 0xf7);
    outp(0x63, port63_out_shadow &= 0xf9);
}

void board_io_latches_init(void)
{
    /* outp(port, shadow = val): the shadow store leaves val in A and outp reuses it (no reload) */
    outp(0x41, port41_out_shadow = 0xbf);
    aux_dev_latch43_reset();
    outp(0x63, port63_out_shadow = 0x06);
    outp(0x42, eeprom_ctrl_shadow = 0xbf);     /* b9f7 */
    outp(0x43, ctrl43_out_shadow = 0x08);
    card_slot_select_index = 0;
    card_power_lines_off();
    outp(0xc2, card_power_status_flags = 0);
    outp(0xc3, card_c3_shadow = 0);
    outp(0xc0, card_c0_shadow = 0x07);
}
