/* FARFETCH.H -- prototypes of the functions FARFETCH.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef FARFETCH_H
#define FARFETCH_H

#include "TYPES.H"
#include "HW.H"
#include "KERNEL.H"

void call_rec_tmp_nv_byte_copy(uint8_t *dst);
void call_route_fetch(uint8_t *out, uint8_t index);
void dma0_start_to_e(uint16_t dst, uint16_t src_off, uint16_t count);   /* hand asm, ASM/FARFETCH.ASI */
int16_t dma0_start_mem_xfer(uint16_t nv_addr, uint16_t ram_dst, uint16_t len);   /* hand asm, ASM/FARFET_2.ASI */
uint16_t dma0_start_2byte_copy(uint16_t off, uint16_t *p);   /* hand asm, ASM/FARFETCH.ASI */
void dma0_start_2byte_xfer(uint16_t off, uint16_t *p);   /* hand asm, ASM/FARFETCH.ASI */
void entry_fetch(uint8_t *out, uint8_t index);
void far_copy_by_opcode_class(const uint8_t *desc, const uint8_t *src, uint16_t len, uint16_t more);
uint16_t far_lang_msg_rows_fetch(uint8_t *dst, uint16_t row, int16_t lang, int16_t nrows);
void far_npa_key_fetch(uint8_t *dst, uint8_t idx);
void far_npa_nxx_rate_fetch(uint8_t *dst, uint8_t idx, int16_t k);
void far_rate_elt_fetch(uint8_t *dst, uint8_t idx);
uint16_t msgtab_fetch(uint8_t *dst, uint16_t row, uint16_t lang);

#endif
