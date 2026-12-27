/* BUFRING.H -- prototypes of the functions BUFRING.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef BUFRING_H
#define BUFRING_H

#include "TYPES.H"
#include "BUFPOOL.H"

void io_port_store_byte(uint16_t port, uint8_t v);   /* hand asm, ASM/BUFRIN_5.ASI */
uint8_t port_in(uint8_t io_addr);   /* hand asm, ASM/BUFRIN_6.ASI */
uint16_t ring_has_room_u8(uint16_t q, uint8_t n);   /* hand asm, ASM/BUFRING.ASI */
uint16_t ringbuf_pop_byte(uint8_t *q);   /* hand asm, ASM/BUFRIN_2.ASI */
void ringbuf_push_byte_stkarg(uint16_t q, uint8_t b);   /* hand asm, ASM/BUFRIN_3.ASI */

#endif
