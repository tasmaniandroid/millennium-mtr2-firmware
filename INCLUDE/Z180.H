/* Z180.H -- definitions of Z180.H that differ from the subsystem header's (kept apart) */
#ifndef Z180_H_R
#define Z180_H_R

/* z180.h -- I/O port map: Z180 on-chip peripherals + the Millennium MTR board peripherals.
 * The board ports are from our RE (the analysis notes/ docs, labeled in the label tables); the on-chip registers are the
 * standard Z180 internal I/O map (ICR = 0).
 */

/* ---- Z180 on-chip registers (standard, base 0x00) ---- */
/* ASCI0 / ASCI1 -- the two UARTs (modem/datapump + TTY/craft) */
#define CNTLA0  0x00
#define CNTLA1  0x01
#define CNTLB0  0x02
#define CNTLB1  0x03
#define STAT0   0x04
#define STAT1   0x05
#define TDR0    0x06
#define TDR1    0x07
#define RDR0    0x08
#define RDR1    0x09
/* CSI/O -- clocked serial (ISO7816 smart-card test path) */
#define CNTR    0x0A
#define TRDR    0x0B
/* PRT timer 0 (the RTOS tick) / timer 1 */
#define TMDR0L  0x0C
#define TMDR0H  0x0D
#define RLDR0L  0x0E
#define RLDR0H  0x0F
#define TCR     0x10
#define TMDR1L  0x14
#define TMDR1H  0x15
#define RLDR1L  0x16
#define RLDR1H  0x17
#define FRC     0x18
/* DMA (0x20-0x2F) + control */
#define DSTAT   0x30
#define DMODE   0x31
#define DCNTL   0x32
#define IL      0x33
#define ITC     0x34
#define RCR     0x36
/* MMU: see mmu180.h (CBR 0x38, BBR 0x39, CBAR 0x3A) */
#define OMCR    0x3E
#define ICR     0x3F
/* CCR (CPU control, Z8S180) appears in the firmware's init */
#define CCR     0x1F

#endif
