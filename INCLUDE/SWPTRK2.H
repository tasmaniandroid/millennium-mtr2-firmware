/* SWPTRK2.H -- prototypes of the functions SWPTRK2.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef SWPTRK2_H
#define SWPTRK2_H

#include "TYPES.H"
#include "CARD.H"

void pack_nibbles_to_bytes(uint8_t n, uint8_t *src, uint8_t *dst);
uint8_t swipe_begin(void);   /* hand asm, ASM/SWPTRK2.ASI */
void swipe_bufs_init(void);
uint16_t track2_parse_expiry_yymm(uint8_t *p);

#endif
