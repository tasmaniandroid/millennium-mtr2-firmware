/* CFGEEP.C -- EEPROM/config block access: save, verify, range read, validate, deselect.
 * Window 06, logical 75A3-7A52; 7 C function(s), 5 assembly routine(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_EEPROM_READ_WORDS_REL
	.public	_EEPROM_WRITE_WORD
	.public	_config_save
#endasm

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
#include "UI.H"
#include "Z180.H"
#include "CFGEEP.H"
#include "PERTXQ.H"
#include "SVMUI.H"
#include "TMRUPTM.H"






#include <STRING.H>

struct ptab;








struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };




/* ---- functions this module calls ---- */
extern void eeprom_read_words_rel_far(void *base, uint8_t off);

/* ---- functions defined in this module ---- */
uint8_t config_save(const void *src, uint8_t off, uint16_t len);
uint8_t config_verify_word(const uint8_t *expected, uint8_t off);
uint16_t config_read_range(uint8_t off, int16_t len);
uint8_t config_validate(void);
uint8_t config_block_rw(void *src, uint8_t off, uint16_t len);
void eeprom_clock_bit(void);
void eeprom_sk_low(void);

uint8_t config_save(const void *src, uint8_t off, uint16_t len)
{
    uint8_t rv;
    uint8_t *p;
    uint8_t cur;
    rv = 1;
    p = 0;
    if (off & 1)
        cur = off - 1;
    else
        cur = off;
    if (!src)
        rv = 0;
    if ((uint16_t)off > 0x9c)
        rv = 0;
    if (rv) {
        p = (uint8_t *)&config_image;
        p = p + off;
        memcpy(p, src, len);
        p = (uint8_t *)&config_image;
        p = p + cur;
        while ((int16_t)len > 0) {
            eeprom_write_word(0, (uint8_t *)&config_image, cur);
            eeprom_commit_delay();
            eeprom_write_word(1, 0, 0);
            if (config_verify_word(p, cur) != 1) {
                rv = 0;
                break;
            }
            len -= 2;
            cur += 2;
            if ((int16_t)len > 0)
                p += 2;
        }
    }
    return rv;
}

uint8_t config_verify_word(const uint8_t *expected, uint8_t off)
{
    uint8_t buf[156];
    uint8_t *p;
    uint8_t ok;
    p = 0;
    ok = 1;
    if (expected == 0)
        ok = 0;
    if (ok) {
        eeprom_read_words_rel_far(buf, off);
        p = buf;
        p += off;
        if (memcmp(expected, p, 2) != 0)
            ok = 0;
        else
            ok = 1;
    }
    return ok;
}

uint16_t config_read_range(uint8_t off, int16_t len)
{
    uint8_t *p = (uint8_t *)&config_image;
    p += off;
    if (off & 1)
        off--;
    while (len > 0) {
        eeprom_read_words_rel_far(&config_image, off);
        off += 2;
        len -= 2;
    }
    return (uint16_t)p;
}

uint8_t config_validate(void)
{
    uint16_t *magic, *sig1, *sig2;
    uint8_t ok;
    ok = 1;
    magic = (uint16_t *)config_read_range(0, 2);
    sig1 = (uint16_t *)config_read_range(0x90, 2);
    sig2 = (uint16_t *)config_read_range(0x18, 2);
    if (!magic || !sig1 || !sig2)
        ok = 0;
    if (ok) {
        if (*magic != 0xa5c4 || *sig1 != 0x5a3b || *sig2 != 0x1f2e)
            ok = 0;
        else
            ok = 1;
    }
    return ok;
}

uint8_t config_block_rw(void *src, uint8_t off, uint16_t len)
{
    uint8_t rv = 0;
    if ((term_fault_word_b.b.craft_change_flags & 8) == 0) {
        ui_cardslot_flags.b.lo |= 0x40;
        if (config_save(src, off, len) != 1)
            error_report(0x15);                   /* error_report(0x15), does not return */
        else {
            rv = 1;
            eeprom_wr_done_stat_refresh();                 /* stub 437e */
        }
    }
    return rv;
}

/* eeprom_read_words (06:78f6): ROM: 06:78f6 (was b06_gap_78f6) -- hand assembly, ASM\CFGEEP.ASI */
#asm
	.cseg
	.include	"ASM\CFGEEP.ASI"
#endasm

/* eeprom_deselect (06:79bf) -- hand assembly, ASM\CFGEEP_2.ASI */
#asm
	.cseg
	.include	"ASM\CFGEEP_2.ASI"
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

/* eeprom_send_cmd (06:79fc) -- hand assembly, ASM\CFGEEP_3.ASI */
#asm
	.cseg
	.include	"ASM\CFGEEP_3.ASI"
#endasm

/* eeprom_shift_out_word (06:7a38) -- hand assembly, ASM\CFGEEP_4.ASI */
#asm
	.cseg
	.include	"ASM\CFGEEP_4.ASI"
#endasm

/* eeprom_shift_out_bits (06:7a3e) -- hand assembly, ASM\CFGEEP_5.ASI */
#asm
	.cseg
	.include	"ASM\CFGEEP_5.ASI"
#endasm
