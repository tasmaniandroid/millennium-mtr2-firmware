/* VFDDRV.C -- VFD low-level driver: byte write, status read, put char/int, cursor, clear screen.
 * Window 03, logical 6A34-6D1F; 10 C function(s), 4 assembly routine(s).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_vfd_put_char
	.public	_vfd_put_int_base
	.public	_put_nibble_glyph
	.public	_vfd_set_cursor
	.public	_vfd_col_save
	.public	_vfd_col_restore
	.public	_vfd_clear_screen
	.public	_vfd_clear_line
	.public	_vfd_last_char_reset
	.public	_vfd_ctrl_cmd
	.public	_VFD_WRITE_BYTE
	.public	_VFD_WRITE_CURSOR
	.public	_VFD_STATUS_READ
#endasm

#include "TYPES.H"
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
#include "UI.H"
#include "CARD.H"
#include "APDU.H"
#include "GLOBALS.H"
#include "PERIPH.H"
#include "Z180.H"
#include "KUTIL.H"
#include "PERTXQ.H"
#include "VFDDRV.H"










/* ---- functions this module calls ---- */
extern void delay_loop_alt();
void vfd_write_byte_alt2(uint8_t b);
extern void vfd_write_byte(uint16_t v);

/* ---- functions defined in this module ---- */
void vfd_put_char(uint8_t ch);
void vfd_put_int_base(int value, int base, uint8_t width);
void put_nibble_glyph(uint8_t v);
void vfd_set_cursor(uint8_t col);
void vfd_col_save(void);
void vfd_col_restore(void);
void vfd_clear_screen(void);
void vfd_clear_line(uint8_t row);
void vfd_last_char_reset(void);
void vfd_ctrl_cmd(uint8_t code, uint8_t arg);

/* vfd_write_byte_alt2 (03:6a34) -- hand assembly, ASM\VFDDRV.ASI */
#asm
	.cseg
	.include	"ASM\VFDDRV.ASI"
#endasm

/* vfd_write_cursor (03:6a47) -- hand assembly, ASM\VFDDRV_2.ASI */
#asm
	.cseg
	.include	"ASM\VFDDRV_2.ASI"
#endasm

/* vfd_status_read (03:6a5a) -- hand assembly, ASM\VFDDRV_3.ASI */
#asm
	.cseg
	.include	"ASM\VFDDRV_3.ASI"
#endasm

/* mem_fill_20_from_first (03:6a6e): ROM: 03:6a6e (was b03_gap_6a6e) -- hand assembly, ASM\VFDDRV_4.ASI */
#asm
	.cseg
	.include	"ASM\VFDDRV_4.ASI"
#endasm

void vfd_put_char(uint8_t ch)
{
    vfd_write_byte(ch);   /* in-window literal = portable across 03/04 overlap */
    delay_loop(10);
    vfd_column++;
}

void vfd_put_int_base(int value, int base, uint8_t width)
{
    char    buf[16];
    uint8_t n;
    uint8_t neg;
    int     v;

    v = value;
    neg = 0;
    if (base < 0) {                  /* negative base = signed conversion */
        neg = 1;
        if (value < 0)
            v = -value;
        else
            neg = 0;
        base = -base;
    }
    if (base < 2 || base > 16)
        return;
    n = 0;
    while (v != 0) {
        buf[n++] = *(char *)(0xe6 + (uint8_t)v % base);   /* digit table "0123456789ABCDEF" @00e6 */
        v = v / base;
        if (width != 0 && (uint8_t)(n + neg) >= width)
            break;
    }
    if (neg)
        vfd_put_char('-');
    while (width-- > n)
        vfd_put_char('0');
    while (n != 0)
        vfd_put_char(buf[--n]);
}

/* put_nibble_glyph: a put routine between vfd routines -- the ROM places it here (link order kept) */

void put_nibble_glyph(uint8_t v)  { vfd_put_char(vfd_glyph_tab[v]); }

void vfd_set_cursor(uint8_t col)
{
    /* fold the store into the call arg so col (left in A) is reused, not reloaded from (ix+4) */
    vfd_write_cursor(vfd_column = col);
    delay_loop_alt(4);
}

void vfd_col_save(void)
{
    vfd_col_saved = vfd_column;
}

void vfd_col_restore(void)
{
    vfd_set_cursor(vfd_column = vfd_col_saved);
}

void vfd_clear_screen(void)
{
    vfd_write_byte_alt2(VFD_CLEAR);
    delay_loop_alt(0x38);
    vfd_set_cursor(0);
}

void vfd_clear_line(uint8_t row)
{
    uint8_t i;
    vfd_set_cursor((uint8_t)(row * VFD_COLS));   /* in-window literals = portable across 03/04 overlap */
    for (i = 0; i < VFD_COLS; i++)
        vfd_put_char(' ');
    vfd_set_cursor((uint8_t)(row * VFD_COLS));
}

void vfd_last_char_reset(void)    { vfd_last_cmd = 0xff; }

void vfd_ctrl_cmd(uint8_t code, uint8_t arg)
{
    if (vfd_last_cmd != code || code == 0x16) {
        /* fold the store into the call arg so code (in A) is reused, not reloaded from (ix+4) */
        vfd_write_byte_alt2(vfd_last_cmd = code);
        switch (code) {
        case 0x11: case 0x12: delay_loop_alt(0x0c); break;
        case 0x13: case 0x14: delay_loop_alt(0x0a); break;
        case 0x16:                                   /* two-byte command */
            delay_loop_alt(9);
            vfd_write_byte_alt2(arg);
            delay_loop_alt(7);
            break;
        case 0x15: case 0x17: delay_loop_alt(9); break;
        default:
            error_report(0x51);
            error_report(0x2030);
        }
    }
}
