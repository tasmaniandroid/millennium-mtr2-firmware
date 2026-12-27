/* CRDASCI0.H -- prototypes of the functions CRDASCI0.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRDASCI0_H
#define CRDASCI0_H

#include "TYPES.H"
#include "CARD.H"

void card_asci0_rx_stop(void);
void card_asci0_tx_int_disable(void);
void card_asci0_tx_start(void);
void card_asci0_tx_stop(void);

#endif
