/* NCCL2.H -- prototypes of the functions NCCL2.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef NCCL2_H
#define NCCL2_H

#include "TYPES.H"
#include "NCC.H"

void ncc_l2_reset(void);
uint16_t ncc_l2_task_step_main(void);

#endif
