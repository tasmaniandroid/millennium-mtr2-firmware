/* PRVTAB.H -- prototypes of the functions PRVTAB.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef PRVTAB_H
#define PRVTAB_H

#include "TYPES.H"
#include "EEPROM.H"

void error_report_gated(uint16_t code);
void provision_tables_load_all(void);
int16_t ram_table_audit_step(void);

#endif
