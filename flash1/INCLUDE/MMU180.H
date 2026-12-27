/* mmu180.h -- Z180 on-chip MMU + Softools MMU180 bank-switch runtime.
 *  Addresses are NKA1X02's.
 */
#ifndef MM_MMU180_H
#define MM_MMU180_H

#include <STDINT.H>

/* Z180 MMU registers (I/O ports). CBAR splits the 64K logical space; CBR/BBR give the physical
 * base of the common-1 (SRAM) and bank windows. */
#define IO_CBR         0x38
#define IO_BBR         0x39
#define IO_CBAR        0x3A

/* Line-wide logical layout (CBAR = 0x85 on the main MTR1/MTR2 app images; 12AAV08 uses 0x96, X1 has a 0x81 variant):
 *   0x0000-0x4FFF  resident ROM, 1:1
 *   0x5000-0x7FFF  bank window:  phys = logical + (BBR << 12)
 *   0x8000-0xFFFF  SRAM:         phys = logical + (CBR << 12)
 * CBR discriminates board generation: 0x38 (MTR1, 256 KB) / 0xB8 (MTR2, 512 KB). */
#define CBAR_VALUE     0x85
#define CBR_MTR1       0x38
#define CBR_MTR2       0xB8
#define BANK_WINDOW    0x5000
#define bank_phys(addr, bbr)   ((uint32_t)(addr) + ((uint32_t)(bbr) << 12))

/* MMU180 bank-switch runtime (resident). A banked routine is reached through a 6-byte resident
 * stub, and ordinary code just CALLs the stub:
 *     stub:  CALL __bank_call ; DW target ; DB bank        (see BankEntry)
 * __bank_call reads the inline (target,bank), switches BBR, calls, and restores. */
typedef struct BankEntry {       /* 6-byte resident thunk (table @ 0x32F2)                      */
    uint8_t  call_op;            /* 0xCD (CALL)                                                 */
    uint16_t dispatch;           /* -> __bank_call                                              */
    uint16_t target;            /* banked address (0x5000-0x7FFF)                              */
    uint8_t  bank;               /* BBR value                                                   */
} BankEntry;

void __bank_init(void);          /* 0x324E                                                      */
void __bank_call(void);          /* 0x3260 -- dispatcher (reads inline target,bank)              */
void __bank_jump(void);          /* 0x32AD                                                      */
void __bank_ret(void);           /* 0x32C9                                                      */
/* NB: the dispatcher address is per-build; it auto-finds as the dominant CALL target whose
 * inline descriptor lands in the bank window. In the ROM code, banked calls appear as
 * far_bNN_xxxx(). */

#endif /* MM_MMU180_H */
