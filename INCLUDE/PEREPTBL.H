/* PEREPTBL.H -- prototypes of the functions PEREPTBL.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef PEREPTBL_H
#define PEREPTBL_H

#include "TYPES.H"
#include "PERIPH.H"

void periph_ep3_init_mode0_noop(void);
void periph_ep3_init_mode1_noop(void);
void periph_ep3_init_mode2_noop(void);
void periph_ep5_init_mode2_noop(void);
void periph_ep6_init_mode0_noop(void);
void periph_ep6_init_mode1_noop(void);
void periph_ep6_init_mode2_noop(void);
void periph_ep7_init_mode0_noop(void);
void periph_ep7_init_mode1_noop(void);
void periph_ep7_init_mode2_noop(void);
void periph_ep10_init_mode2_noop(void);
void periph_ep12_init_mode0_noop(void);
void periph_ep12_init_mode1_noop(void);
void periph_ep12_init_mode2_noop(void);
uint16_t periph_ep3_cmd_unsupported(uint8_t *msg, uint8_t *reply);
uint16_t periph_ep6_cmd_unsupported(uint8_t *msg, uint8_t *reply);
uint16_t periph_ep7_cmd_unsupported(uint8_t *msg, uint8_t *reply);
void periph_ep3_result_noop(void);
void periph_ep4_result_noop(void);
void periph_ep5_result_noop(void);
void periph_ep6_result_noop(void);
void periph_ep7_result_noop(void);
void periph_ep9_result_noop(void);
void periph_ep12_result_noop(void);

#endif
