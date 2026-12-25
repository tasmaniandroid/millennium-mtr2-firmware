/* CRFOPS.H -- prototypes of the functions CRFOPS.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CRFOPS_H
#define CRFOPS_H

#include "TYPES.H"
#include "CRAFT.H"

uint8_t craft_digit_entry_handler(uint8_t ev, uint8_t digit, uint8_t n, int mode, uint16_t p, uint8_t *out);
void craft_digit_entry_prompt(uint8_t a, uint8_t b, uint8_t c, uint16_t d, uint8_t e);
uint8_t craft_install_complete(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_op_answer_detection(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_op_check_co_line(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_op_check_dialpad(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_op_check_display(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_op_check_memory(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_op_fw_version(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_op_out_of_service(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_op_output_debug(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_op_run_shared(uint8_t op, uint8_t key, uint8_t *out);
uint8_t craft_op_vfd_brightness(uint8_t op, uint8_t key);
uint8_t craft_serial_number_write(uint8_t a, uint8_t b, uint8_t *c);
void craft_tel_number_show(uint8_t a, uint8_t b, uint8_t *c);
uint8_t craft_tel_number_write(uint8_t a, uint8_t b, uint16_t p);
void craft_string_show(uint8_t a, uint8_t b, uint8_t *c);
uint8_t craft_string_write(uint8_t a, uint8_t b, uint16_t p);
uint8_t craft_ncc_number_write(uint8_t a, uint8_t b, uint8_t *c);
uint8_t craft_amp_number_write(uint8_t a, uint8_t b, uint16_t p);
void craft_ncc_number_show(uint8_t a, uint8_t b, uint8_t *c);
void craft_amp_number_show(uint8_t a, uint8_t b, uint8_t *c);

#endif
