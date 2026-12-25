/* fw_iface.h — the firmware interface the SD mod depends on.
 *
 * Everything the SD driver needs from the existing (reconstructed) firmware. At integration these
 * resolve to the real symbols in the reconstruction's headers; for host unit tests, provide stubs.
 * These are the port and shadow-cell facts already documented in the firmware headers
 * (Z180.H, HW.H, CFGTYPE.H).
 *
 * Interrupt/critical-section note: the SD bus lines (0x40/0x41/0x42) are SHARED with the EEPROM, the
 * modem datapump and the VFD control latch, so SD transactions must not be preempted by an ISR that
 * drives those shadows. SD provisioning is intended to run at BOOT / maintenance time (not during
 * live call handling), so bracketing a transaction with the firmware's critical section is
 * acceptable. CRIT_ENTER/CRIT_EXIT below map to that convention at integration (di/ei or
 * save/restore); kept abstract here.
 */
#ifndef MOD_SD_FW_IFACE_H
#define MOD_SD_FW_IFACE_H

#include <stdint.h>

#if defined(SD_HOST_TEST)
  /* Host build: port I/O + shadows are faked by the test harness. */
  extern uint8_t  sd_test_in0(uint8_t port);
  extern void     sd_test_out0(uint8_t port, uint8_t val);
  #define in0(p)       sd_test_in0((uint8_t)(p))
  #define out0(p, v)   sd_test_out0((uint8_t)(p), (uint8_t)(v))
  #define CRIT_ENTER() ((void)0)
  #define CRIT_EXIT()  ((void)0)
  #define WDOG_KICK()  ((void)0)
  extern uint8_t eeprom_ctrl_shadow, port41_out_shadow, port40_out_shadow, ctrl43_out_shadow, card_pwrsel_shadow;
#else
  /* Firmware build: provided by the reconstruction's toolchain/driver headers.
   *   in0/out0            — SC180 Z180 port intrinsics (Cpuz180.h)
   *   __di/__ei           — interrupt control
   *   *_shadow            — the write-only-port shadows (b9f7/b9f8/port40) owned by the drivers */
  #include "io_z180.h"   /* in0, out0 */
  #include "z180.h"      /* port + bit defines */
  extern uint8_t eeprom_ctrl_shadow;   /* b9f7 — 0x42 CTRL_LATCH shadow (SCLK bit7; CONFIRMED) */
  extern uint8_t port41_out_shadow;    /* b9f8 — 0x41 OUT shadow (MOSI bit0, our CS bit7; CONFIRMED) */
  extern uint8_t port40_out_shadow;    /* 0x40 OUT shadow (EEPROM CS bit6) @ 0x8002 — CONFIRMED
                                        * ROM-side: all 8 out0 (0x40),A sites RMW 0x8002; standalone,
                                        * not in the b9f5..b9f8 cluster. */
  extern uint8_t ctrl43_out_shadow;    /* b9f6 — 0x43 OUT shadow; bit7 is the SD chip-select (free bit) */
  extern uint8_t card_pwrsel_shadow;   /* b9f5 — 0x63 CARD_PWRSEL output shadow; bit7 = MAX690A watchdog WDI */
  #define CRIT_ENTER() _asm("\tdi")   /* inline di/ei — no __di/__ei runtime calls needed in the cave */
  #define CRIT_EXIT()  _asm("\tei")
  /* Kick the hardware watchdog during long bit-bang spins so a present-but-malfunctioning SD card can
   * never starve the MAX690A and boot-loop the terminal — which would block the stock EEPROM/NCC path.
   * We pulse the WDI (0x63 bit7) INLINE rather than calling the resident wdog_strobe (0x09ac): on its
   * way out wdog_strobe conditionally re-enables interrupts (`ei` when global c032==0, at 0x09cc),
   * which would break the atomicity of our di-protected shared-bus bit-bang and let an ISR corrupt the
   * SD transaction. The inline pulse toggles only bit7 on the port (high then low, edge-triggers the
   * MAX690A) and never persists it to the shadow — exactly what wdog_strobe does to the port, minus
   * the di/ei. Runs safely inside CRIT_ENTER/CRIT_EXIT. */
  #define WDOG_KICK()  ((void)(out0(0x63, (uint8_t)(card_pwrsel_shadow | 0x80)), \
                               out0(0x63, (uint8_t)(card_pwrsel_shadow & 0x7f))))
#endif

/* --- EEPROM / modem select bits we must hold inactive while SD is selected (shared bus) --- */
#define EEPROM_CS_BIT_40   0x40    /* 0x40 bit6: EEPROM chip select (keep deasserted during SD) */

/* --- config/provisioning side (reconstruction: config/config.c) — used by the provisioning adapter.
 * config_image is the EEPROM-backed provisioning buffer; three signature words gate in-service:
 *   magic 0xA5C4 @ +0x00, sig2 0x1F2E @ +0x18 (primary gate, checked ~25x), sig1 0x5A3B @ +0x90.
 * ROM-derived addresses (nka1x02 FW2.11, from the reconstruction maps — pinned 2026-12-03):
 *   config_image        RAM  0x970C, 156 bytes (0x9C)
 *   config_save         bank_06:75A3  (resident far-thunk far_b06_75a3 @ 0x4390 — call via this)
 *   config_image_valid  bank_0F:79F9  (3-signature predicate; far — or inline the sig check below)
 *   config_load         bank_06:72D2  (the integration hook site; see sd_provision.c) */
#ifndef CONFIG_IMAGE_LEN
#define CONFIG_IMAGE_LEN   0x9C    /* real config_image size @ 0x970C (was placeholder 0x100) */
#endif
/* Signature offsets + values, for an inline in-service check when a far-call to
 * config_image_valid is inconvenient (e.g. from a ROM code-cave patch). */
#define CFG_SIG_MAGIC_OFF  0x00
#define CFG_SIG_MAGIC_VAL  0xA5C4
#define CFG_SIG2_OFF       0x18
#define CFG_SIG2_VAL       0x1F2E
#define CFG_SIG1_OFF       0x90
#define CFG_SIG1_VAL       0x5A3B
extern uint8_t config_image[CONFIG_IMAGE_LEN];   /* @ 0x970C */
/* bank_06:75A3 — write `len` bytes of `src` into config_image AND the EEPROM (word-by-word,
 * verifying each). Signature is (src, off, len), NOT void: the firmware's own full-image persist is
 * config_block_rw(&config_image, 0, CFG_SIZE) -> config_save(&config_image, 0, 0x9C). off=0 resolves
 * (via the struct's _pre[-4] staging) to config_image+0. Returns 1 on success, 0 on a verify fail.
 * NB: calling this with no args (the earlier mistake) passes stack garbage as src/off/len and the
 * routine thrashes the EEPROM with reads and never commits — see SD emulator diagnosis. */
extern uint8_t config_save(const void *src, uint8_t off, uint16_t len);   /* bank_06:75A3 thunk 0x4390 */
extern uint8_t config_image_valid(void); /* bank_0F:79F9 — the three-signature in-service predicate */

#endif /* MOD_SD_FW_IFACE_H */
