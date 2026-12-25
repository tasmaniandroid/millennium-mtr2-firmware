/* BUFCHAIN.H -- prototypes of the functions BUFCHAIN.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef BUFCHAIN_H
#define BUFCHAIN_H

#include "TYPES.H"
#include "BUFPOOL.H"

uint8_t bufchain_copy_seq(uint8_t cls, uint32_t h, uint16_t a, uint32_t h2);
uint8_t bufchain_read_farmem(uint8_t cls, uint32_t h, uint16_t off, void *dstv, uint16_t n);
uint8_t bufchain_write_from_farmem(uint8_t cls, uint32_t h, uint16_t off, const void *srcv, uint16_t n);
uint8_t bufchain_write_stream_ext(uint8_t cls, uint32_t src, uint16_t soff, uint16_t len, uint32_t dst, uint16_t doff);

#endif
