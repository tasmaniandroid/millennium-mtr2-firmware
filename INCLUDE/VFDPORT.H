/* VFDPORT.H -- prototypes of the functions VFDPORT.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef VFDPORT_H
#define VFDPORT_H

#include "TYPES.H"
#include "UI.H"

uint8_t vfd_status_read(void);   /* hand asm, ASM/VFDPOR_3.ASI */
void vfd_write_byte(uint8_t b);   /* hand asm, ASM/VFDPORT.ASI */
void vfd_write_cursor(uint8_t pos);   /* hand asm, ASM/VFDPOR_2.ASI */

#endif
