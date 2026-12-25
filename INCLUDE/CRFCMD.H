/* CRFCMD.H -- prototypes of the functions CRFCMD.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRFCMD_H
#define CRFCMD_H

#include "TYPES.H"
#include "CRAFT.H"

uint8_t craft_op_check_coin_unit(uint8_t a, uint8_t b, uint8_t *out);
void craft_op_cleanup_task_11(void);

#endif
