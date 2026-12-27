/* OPCBUF.H -- prototypes of the functions OPCBUF.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef OPCBUF_H
#define OPCBUF_H

#include "TYPES.H"
#include "BUFPOOL.H"
#include "KERNEL.H"

uint16_t crc16_region_dma_chunked(int16_t len, uint16_t src_off, uint16_t dst_off, uint16_t store_flag, uint16_t sel);
uint8_t ctl_table_scan_hij_flags(uint8_t mode);
uint16_t opcode_buf_read_dispatch(const uint8_t *p, uint16_t q);
uint16_t opcode_len_by_class(const uint8_t *p, uint16_t total);
void opcode_buf_load_dispatch(struct opc_rec *p);
uint8_t opcode_data_ptr_by_class(const uint8_t *p);
void opcode_flag_byte_set(const uint8_t *p, uint8_t val);
void region_chunk_scan(uint16_t p1, uint16_t p2, uint8_t *p3, uint8_t p4);

#endif
