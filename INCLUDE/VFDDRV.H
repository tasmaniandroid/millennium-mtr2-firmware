/* VFDDRV.H -- prototypes of the functions VFDDRV.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef VFDDRV_H
#define VFDDRV_H

#include "TYPES.H"
#include "UI.H"

void put_nibble_glyph(uint8_t v);
void vfd_clear_line(uint8_t row);
void vfd_clear_screen(void);
void vfd_col_restore(void);
void vfd_col_save(void);
void vfd_ctrl_cmd(uint8_t code, uint8_t arg);
void vfd_last_char_reset(void);
void vfd_put_char(uint8_t ch);
void vfd_put_int_base(int value, int base, uint8_t width);
void vfd_set_cursor(uint8_t col);
uint8_t vfd_status_read(void);   /* hand asm, ASM/VFDDRV_3.ASI */
void vfd_write_byte(uint16_t v);   /* hand asm, ASM/VFDDRV.ASI */
void vfd_write_cursor(uint8_t pos);   /* hand asm, ASM/VFDDRV_2.ASI */

#endif
