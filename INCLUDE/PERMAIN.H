/* PERMAIN.H -- prototypes of the functions PERMAIN.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef PERMAIN_H
#define PERMAIN_H

#include "TYPES.H"
#include "PERIPH.H"

int periph_main_task_handler(uint16_t cmd);

#endif
