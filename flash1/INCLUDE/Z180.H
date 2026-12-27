/* z180.h -- I/O port map: Z180 on-chip peripherals + the Millennium MTR board peripherals.
 * The board ports are from our RE (the analysis notes/ docs, labeled in the label tables); the on-chip registers are the
 * standard Z180 internal I/O map (ICR = 0).
 */
#ifndef MM_Z180_H
#define MM_Z180_H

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
/* ASCI CNTLA bit fields (both channels) -- Zilog Z8018x manual UM005003;  */
#define CNTLA_MPE   0x80   /* multiprocessor mode enable                                        */
#define CNTLA_RE    0x40   /* receiver enable                                                   */
#define CNTLA_TE    0x20   /* transmitter enable                                                */
#define CNTLA_EFR   0x08   /* read: last MPB; WRITE 0 = Error Flag Reset (clears OVRN/PE/FE)     */
#define CNTLA_MOD2  0x04   /* 0 = 7 data bits, 1 = 8                                             */
#define CNTLA_MOD1  0x02   /* 0 = no parity, 1 = parity                                          */
#define CNTLA_MOD0  0x01   /* 0 = 1 stop bit, 1 = 2                                              */
/* ASCI STAT bit fields (both channels) */
#define STAT_RDRF   0x80   /* receive data register full                                        */
#define STAT_OVRN   0x40   /* overrun error                                                     */
#define STAT_PE     0x20   /* parity error                                                      */
#define STAT_FE     0x10   /* framing error                                                     */
#define STAT_RXERR  0x70   /* = OVRN|PE|FE -- the receive-error mask                             */
#define STAT_RIE    0x08   /* receive interrupt enable                                          */
#define STAT_TDRE   0x02   /* transmit data register empty                                      */
#define STAT_TIE    0x01   /* transmit interrupt enable                                         */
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

/* ---- Board peripherals (RE-derived; , config-eeprom-driver.md) ---- */
/* Port 0x42 is a SHARED write-only CONTROL LATCH (shadow ram:b9f7), NOT a dedicated bus.
 * Both the VFD low-level writer (bank_03 Bank03_6a34) and the Microwire EEPROM clock (bank_06
 * eeprom_clock_bit) drive port 0x42 via that one shadow, each owning different bits. The port-0x42
 * story was wrong TWICE: pre-cycle-6 called it "EEPROM clock", cycle-6 called it "VFD bus" -- it is
 * a shared control latch, and the VFD CHARACTER DATA is actually port 0x60 (Bank03_6a34 writes the
 * char to 0x60 after setting the 0x42 latch). Found 2026-11-26 during the C modules curation. Bit-level
 * ownership is resolved in the analysis notes (summary in the CTRL_* defines below). */
#define CTRL_LATCH      0x42     /* shared control latch (b9f7 shadow): EEPROM clock bit + VFD ctrl */
/* 0x42 latch bit map (shadow b9f7; asm-verified, :
 *   bit7 SK   EEPROM serial clock (eeprom_clock_bit pulses it OUT-only; shadow bit7 kept 0)
 *   bit6      VFD-bus transceiver (U8 74ABT623) enable/select; cleared on every VFD access (vfd_write_byte/_cursor/_read)
 *   bit5 RS   VFD register select: 0 = character data (6a34), 1 = command/cursor/status (6a47, 6a5a)
 *   bit4      VFD-module reset/enable line (measurable hardware fact); pulsed by the bank_06 vfd_bringup_stage
 *             sequencer (Bank06_69ef) immediately before the VFD init script
 *   bits0-3   voiceware ROM bank/language page for the uPD7759 speech synth (U27); the byte written to port 0x61
 *             is its phrase number (Bank03_65f7 queue drain; entries built from the per-language message
 *             tables in bank_24). Exact page/address-line mapping not confidently determined
 *             (behavior known;  */
#define CTRL_SK         0x80
#define CTRL_VFD_BUS    0x40     /* U8 74ABT623 VFD-bus transceiver enable; cleared (0) during VFD accesses */
#define CTRL_VFD_RS     0x20
#define CTRL_B4         0x10
#define CTRL_NIBBLE     0x0F
#define VFD_DATA        0x60     /* VFD data bus D0-D7 (Noritake CU20026 via U8 ABT623 transceiver); OUT = char/command
                                  * by 0x42 RS, IN = status readback (Bank03_6a5a). Confirmed. */
#define SPEECH_DATA     0x61     /* uPD7759 (U27) phrase-number byte; page nibble is 0x42 bits0-3 (CTRL_NIBBLE) */

/* Microwire config EEPROM (93C46 MTR1 / 93C66 MTR2) -- pinout fully resolved (see drivers/eeprom.c):
 *   CS = port 0x40 bit6 ; DO (from chip) = port 0x40 bit3 ; DI (to chip) = port 0x41 bit0 ;
 *   SK (clock) = bit7 of the 0x42 control latch (pulsed by eeprom_clock_bit). Both earlier "0x41 =
 *   clock" and "0x42 = VFD" labels were wrong. */
#define EEPROM_DATA     0x40     /* CS (bit6) + DO (bit3, serial data out of the chip; eeprom.c EE_DO_BIT=0x08) */
#define EEPROM_DI       0x41     /* EEPROM DI = bit0. SK (clock) is CTRL_LATCH (0x42) bit7.       */
/* Port 0x41 OUT (shadow b9f8) bit map: bit0 serial data (EEPROM DI / modem data), bit1 modem clock,
 * bit2 modem read-gate (low while clocking data out), bit3 modem write strobe (pulsed low),
 * bits4-6 modem register select, bit7 only written by panic_fatal. IN bits (separate pins):
 * modem_reg_read samples bit4; DTMF poller Bank00_68ec uses bit5 = strobe and bits0-3 = digit;
 * Bank03_6729 polls bit6 = active-low request/attention line of a CSI/O peer (peer unidentified, probably the
 * telephony PCP; 0x40 bit7 is sampled as an input by bank_39; no write found). Full table: the analysis notes.
 * Port 0x41 is a SHARED bit-bang serial bus, not EEPROM-only: the modem datapump also hangs off it
 * (see drivers/modem.c) -- bit0 data-out, bit1 clock, bit2 enable, bit4 data-in, bits4..6 = register
 * select. Different devices are selected by those control bits. (Verified from the patcher lead.) */

/* Port 0x43 is a write-only CONTROL LATCH (shadow ctrl43_out_shadow@b9f6, init 0x08; driven via
 * outp/out0/store_byte). Firmware-verified bit map (owning-fn behavior, not schematic):
 *   bits0-2  prepaid card-slot select/enable (3 slots) -- bank_5a card arbiter: set |=0x01/02/04,
 *            clear &=0xfe/fd/fb per slot (bank_5a.c:262-264, 272-274)
 *   bit3     init-set (bank_06.c:334 sets ctrl43=0x08; cleared &=0xf7 at bank_06.c:321; role tbd)
 *   bit4     aux-device enable -- bank_39 hw_latch43_set_bit4 (|=0x10, di/ei hw primitive; kept asm)
 *   bit5     coin-validator / peripheral-link control -- bank_1e periph link |=0x20 / &=0xdf
 *            (bank_1e.c:333,352; also bank_06.c:595)
 *   bits6,7  aux-device reset -- bank_39 aux_dev_latch43_reset clears both (&=~0x40 then &=~0x80) */
#define CTRL43_LATCH    0x43     /* control latch (b9f6 shadow) */
#define CTRL43_SLOT0    0x01
#define CTRL43_SLOT1    0x02
#define CTRL43_SLOT2    0x04
#define CTRL43_BIT3     0x08
#define CTRL43_AUX_EN   0x10     /* bit4 */
#define CTRL43_PERIPH   0x20     /* bit5 */
#define CTRL43_AUX_RST6 0x40
#define CTRL43_AUX_RST7 0x80

/* SLE4406/GPM103 prepaid card. 0xC0 data, 0xC1 clock, 0xC2 reset/power; 0x63 power-select.
 * Bit-level protocol in bank_5d. */
#define CARD_DATA       0xC0
#define CARD_CLK        0xC1
#define CARD_RST        0xC2
#define CARD_PWRSEL     0x63     /* shadow b9f5; bit7 is also pulsed by resident 09af, probably the MAX690A WDI */

/* External coin-validator UART (MTR2): TL16C550 (U36) on 0xE0-0xE5, 16550 register order: E0 THR/RBR/DLL,
 * E1 IER/DLM, E2 IIR/FCR (unused), E3 LCR, E4 MCR, E5 LSR. Divisor 0x0280 = 600 baud 8N1 at 6.144 MHz (inferred
 * clock). Peer = Landis and Gyr coin validator on J8. The "task 0x1b keypad link" is this same link. */
#define COIN_UART_BASE  0xE0     /* 0xE0-0xE5 (TL16C550)                                        */

#endif /* MM_Z180_H */
