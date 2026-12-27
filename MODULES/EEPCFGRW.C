/* EEPCFGRW.C -- Config block read/write and EEPROM clock/SK bit helpers.
 * 3 C function(s), 5 assembly routine(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CPUZ180.H"
#include "CARD.H"
#include "EEPROM.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CFGEEP.H"
#include "EEPCFGRW.H"
#include "ERRCTR.H"
#include "SVCMODE.H"

struct ptab;

struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
uint8_t config_block_rw(void *src, uint8_t off, uint16_t len);
void eeprom_clock_bit(void);
void eeprom_sk_low(void);

uint8_t config_block_rw(void *src, uint8_t off, uint16_t len)
{
    uint8_t rv = 0;
    if ((term_fault_word_b.b.craft_change_flags & 8) == 0) {
        ui_cardslot_flags.b.lo |= 0x40;
        if (config_save(src, off, len) != 1)
            error_report(0x15);   /* does not return */
        else {
            rv = 1;
            eeprom_wr_done_stat_refresh();
        }
    }
    return rv;
}

/* eeprom_read_words (06:6e37): ROM: 06:78f6 (was b06_gap_78f6) -- hand assembly, ASM\EEPCFGRW.ASI */
#asm
	.cseg
	.include	"ASM\EEPCFGRW.ASI"
#endasm

/* eeprom_deselect (06:6f00) -- hand assembly, ASM\EEPCFG_2.ASI */
#asm
	.cseg
	.include	"ASM\EEPCFG_2.ASI"
#endasm

void eeprom_clock_bit(void)
{
    di();
    out0(0x42, eeprom_ctrl_shadow | 0x80);
    nop();
    nop();
    _asm ("\tand\ta,7fh\n\tout0\t(42h),a");
}

void eeprom_sk_low(void)
{
    di();
    out0(0x42, eeprom_ctrl_shadow &= (uint8_t)~EE_SK_BIT);   /* OUT0 (0x42) */
    nop();
    nop();
}

/* eeprom_send_cmd (06:6f3d) -- hand assembly, ASM\EEPCFG_3.ASI */
#asm
	.cseg
	.include	"ASM\EEPCFG_3.ASI"
#endasm

/* eeprom_shift_out_word (06:6f79) -- hand assembly, ASM\EEPCFG_4.ASI */
#asm
	.cseg
	.include	"ASM\EEPCFG_4.ASI"
#endasm

/* eeprom_shift_out_bits (06:6f7f) -- hand assembly, ASM\EEPCFG_5.ASI */
#asm
	.cseg
	.include	"ASM\EEPCFG_5.ASI"
#endasm
