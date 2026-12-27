/* dlb.h -- "Download Appl 0.95" (second flash chip, image B): shared declarations of the download agent's C modules.
 * RAM cells are externs of definitions placed by the link (labels/flash1-ram-b.txt); hand-asm entries are declared with the
 * stack ABI the compiler emits for them (arg1 in HL and on the stack). */
#ifndef DLB_H
#define DLB_H
#include "CC89COMP.H"
#include <CPUZ180.H>

/* --- 32-bit constants in the boot block (dlb_crt0.asm) --- */
extern unsigned long dl_phys_base;     /* 000B8000h */
extern unsigned long dl_ram_lo_bound;       /* 00008002h: a buffer address below this is flash, not RAM */
extern unsigned long dl_crc_table_phys;     /* 000BF000h: the CRC table on this chip */

/* --- kernel (dlb_kern.asm) --- */
extern unsigned int dl_crc16_tab[256];
extern unsigned char dl_status_default[33];
extern unsigned char dl_debounce_bit_tab[4];
void dl_outport(unsigned int port, unsigned char value);
void dl_modem_reg_write(unsigned char reg, unsigned char value);
void dl_modem_init_regs(void);
void dl_modem_r0_1b(void);
void dl_modem_r0_19(void);
void dl_modem_r1_08_r0_1b(void);
void dl_modem_r1_88_r0_1b(void);
void dl_modem_r3_00(void);
void dl_modem_r3_80(void);
void dl_dial_start(unsigned char *digits);
void dl_p40_sel_bits_set7(void);
void dl_p40_sel_bits_set2(void);
void dl_wdog_strobe(void);

/* --- far-block helpers (dl_far.c) --- */
unsigned char dl_null_stub(unsigned int unused);
unsigned int dl_crc16_far(unsigned char bank, unsigned char *ptr, unsigned int len, unsigned char kind);
unsigned char dl_far_is_erased(unsigned char bank, unsigned char *ptr, unsigned int len);
void dl_far_memcpy(unsigned char bank, unsigned char *src, unsigned int len, unsigned char *dst);

/* --- routines copied to RAM with the DATA segment (run while the flash is busy) --- */
void dl_ram_copy_from_bank(unsigned char bank, unsigned char *src, unsigned char *dst, unsigned int len, unsigned char kind);
void dl_ram_restart_app(unsigned int arg);

/* --- agent RAM --- */
extern unsigned char dl_block_buf[];           /* e0da: staging copy of a far block */
#endif
