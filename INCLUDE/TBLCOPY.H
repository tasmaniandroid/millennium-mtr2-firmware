/* TBLCOPY.H -- prototypes of the functions TBLCOPY.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef TBLCOPY_H
#define TBLCOPY_H

#include "TYPES.H"
#include "KERNEL.H"

void dma_block_copy_farmem(uint32_t dst, uint32_t src, uint32_t len);
void table_far_copy_dma_setup(uint32_t dst, uint32_t len);

#endif
