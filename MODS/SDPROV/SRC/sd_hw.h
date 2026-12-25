/* sd_hw.h — SD-card pin bindings on the shared Microwire bit-bang bus.
 *
 * The SD card shares the EEPROM's bit-bang clock/data lines (SPI mode 0, MSB-first — compatible with
 * the Microwire timing) and adds its own chip-select. Port facts are from the reconstruction
 * (io_z180.h / z180.h); see mods/sd-provisioning/DESIGN.md §1.
 */
#ifndef MOD_SD_HW_H
#define MOD_SD_HW_H

#include "fw_iface.h"

/* --- clock: SK = bit7 of the 0x42 control latch (the EEPROM serial clock) --- */
#define SD_SCK_PORT     0x42
#define SD_SCK_BIT      0x80
#define SD_SCK_SHADOW   eeprom_ctrl_shadow   /* b9f7 (shared with VFD ctrl bits) */

/* --- MOSI: data to device = 0x41 bit0 (the shared serial data-out line) --- */
#define SD_MOSI_PORT    0x41
#define SD_MOSI_BIT     0x01
#define SD_MOSI_SHADOW  port41_out_shadow    /* b9f8 */

/* --- MISO: data from device = 0x40 bit3 (input) — SHARED with the EEPROM DO line. The firmware
 * reads serial data-in on Status1 (0x40) bit3; EEPROM drives it when its CS is active, the SD when
 * SD_CS is active (CS-gated, like SPI MISO). NB: 0x40 bit1/bit2 are the card-reader CP/CFS sensors —
 * must NOT be used for MISO (they'd collide with an inserted card). --- */
#define SD_MISO_PORT    0x40
#define SD_MISO_BIT     0x08

/* --- chip-select: configurable. Default = the 0x41 bit7 "panic-only" line (DESIGN.md §2).
 * Retarget by overriding these three (and point SD_CS_SHADOW at the new port's shadow). --- */
#ifndef SD_CS_PORT
/* SD chip-select = 0x43 bit7 (shadow ctrl43_out_shadow @ b9f6). 0x43 is a separate output latch whose
 * firmware use is only bits 0-2 (card sequencing) + bit5 (a step pulse), so bits 3/4/6/7 are FREE.
 * The original choice (0x41 bit7) was NOT free: on MTR2 0x41 is PioA (modem) and the firmware drives
 * bit7 high at boot (panic/safe-state + modem idle) — the emulator caught the SD being spuriously
 * selected from CPU cycle 38. 0x43 bit7 is never written by the firmware, so it idles deselected. */
#define SD_CS_PORT      0x43
#define SD_CS_BIT       0x80
#define SD_CS_SHADOW    ctrl43_out_shadow
#endif

/* CS is active-HIGH on this line. The default CS pin (0x41 bit7, the panic-fatal bit) sits at 0 in
 * normal operation, so an active-LOW CS there would leave the SD permanently selected and corrupt the
 * shared EEPROM/Microwire bus during ordinary boot traffic. Active-high keeps the SD deselected
 * (bit7 = 0) except while we explicitly drive it. If retargeted to a normally-high CS line, flip these.
 * CS writes are read-modify-write on the shared shadow (preserve MOSI/EEPROM/modem bits); callers run
 * them inside CRIT_ENTER/CRIT_EXIT (see fw_iface.h). */
/* NB: these use a comma-expression, NOT the usual do{...}while(0) statement-macro idiom.
 * SC180 1.60d MIS-COMPILES `do { ... } while(0)`: it emits the loop back-edge as an
 * UNCONDITIONAL jump instead of treating the constant-false condition as fall-through, so the
 * body runs forever (verified by disassembly — sd_init hung at the first SD_BUS_CLAIM). A
 * ((void)(a, b)) comma-expression compiles correctly and is still dangling-else-safe. Any
 * statement-macro in SC180-compiled code must avoid do{}while(0) for the same reason. */
#define SD_CS_ASSERT()    ((void)(SD_CS_SHADOW |=  SD_CS_BIT,          out0(SD_CS_PORT, SD_CS_SHADOW)))
#define SD_CS_DEASSERT()  ((void)(SD_CS_SHADOW &= (uint8_t)~SD_CS_BIT, out0(SD_CS_PORT, SD_CS_SHADOW)))

/* Other devices on the shared bus must be deselected before we drive the SD, so we explicitly
 * deassert EEPROM CS (0x40 bit6) before each SD transaction. Port 0x40's output shadow is at 0x8002
 * (CONFIRMED ROM-side: all 8 `out0 (0x40),A` sites read-modify-write 0x8002 — it is standalone, not
 * part of the b9f5..b9f8 cluster). The RMW preserves the other 0x40 output bits. Belt-and-suspenders:
 * the hook already runs just after config_read_range leaves EEPROM CS deasserted, but doing it
 * explicitly keeps the driver correct independent of entry timing. */
#define SD_BUS_CLAIM()    ((void)(port40_out_shadow &= (uint8_t)~EEPROM_CS_BIT_40, out0(0x40, port40_out_shadow)))

#endif /* MOD_SD_HW_H */
