# SD provisioning — phase-1 validation

Status: **PASS — functionally validated end-to-end in the millennium-emulator** (2026-12-03).

The patched 1 MB ROM (`build/FW_2.11_NKA1X02_SDprov_1mb.bin`) boots in the emulator with an
emulated SD card presenting a FAT image that holds `MILLENNI.CFG`, and the `config_load` code-cave
provisions the terminal with no NCC dial-back. Tests live in
`millennium-emulator/emu/sd_integration_test.go` (committed on `hardware-reference`, c2f71eb).

## Results

- **`TestSDProvisioningBoot`** — valid `MILLENNI.CFG` on the card:
  `sd_init` → `fat_mount` → `fat_read_file` (blocks `[0,25,40,1]` = boot / root-dir@25 /
  file-data@40 / FAT@1) → `image_sigs_ok` → copy into `config_image` → `config_save` writes all
  156 bytes to EEPROM (verified) → **`config_image.sig2 = 0x1F2E` → terminal in service.**
  Clean single pass; SD selected only after the hook (no spurious boot-time selection).
- **`TestSDNoCardBoot`** (control) — no card: `sd_init` fails fast, `config_load` falls through to
  the stock path, `sig2 = 0xFFFF` → stays out of service. **Non-destructive; NCC path intact.**
  (A no-card run traps late at ~`0x86EA` in the stock *out-of-service* boot continuation the
  emulator does not fully model — this is not the SD cave, and the in-service path never reaches it.)

## Bugs the emulator caught and we fixed

1. **MISO pin** — was `0x40` bit1 (the card-reader CP sensor); corrected to bit3 (shared EEPROM DO).
2. **Chip-select pin/polarity** — `0x41` bit7 is firmware-driven (modem/panic), so the SD was
   spuriously selected from early boot. Moved CS to **`0x43` bit7** (a free output latch bit),
   active-high, shadow `ctrl43_out_shadow` @ `0xB9F6`. *(Pending: confirm `0x43` bit7 is physically
   accessible/free on the target hardware.)*
3. **SC180 1.60d mis-compiles `do { … } while(0)`** into an infinite loop (it emits the loop
   back-edge unconditionally instead of treating the constant-false condition as fall-through).
   `sd_init` hung forever at the first `SD_BUS_CLAIM`. Fixed by rewriting the bus/CS statement-macros
   in `src/sd_hw.h` as `((void)(a, b))` comma-expressions (correct *and* dangling-else-safe).
   **Project-wide lesson: never use `do{}while(0)` in SC180-compiled C** (affects the byte-exact
   reconstruction and all future mods).
4. **`config_save` argument-signature mismatch** — the real routine is
   `uint8_t config_save(const void *src, uint8_t off, uint16_t len)` (bank_06:75A3), not
   `void config_save(void)`. Calling it with no args passed stack garbage and it thrashed the EEPROM
   with reads, never committing. Fixed: `config_save(config_image, 0, CONFIG_IMAGE_LEN)` — matching
   the firmware's own `config_block_rw(&config_image, 0, CFG_SIZE)` full-image persist.

## Hardware-correctness hardening (found by RE, not the emulator)

- **Watchdog kick** — `WDOG_KICK()` originally called the resident `wdog_strobe` (0x09AC). Disassembly
  shows that routine conditionally re-enables interrupts on exit (`ei` when global `c032 == 0`, at
  0x09CC). Since the SD driver calls `WDOG_KICK()` inside its `di`-protected shared-bus bit-bang, that
  `ei` could let an ISR corrupt a transaction. Now `WDOG_KICK()` **pulses the WDI (0x63 bit7) inline**
  (`out0 0x63` high→low on the `card_pwrsel_shadow` @ B9F5, never persisted), edge-triggering the
  MAX690A with no `di`/`ei`. (The emulator models no watchdog, so this is a real-hardware fix the tests
  can't exercise; both tests still pass.)

## Rebuild / re-test

```
mods/sd-provisioning/build/build_rom.sh          # compile → link → emit both ROMs
cd millennium-emulator && go test ./emu/ -run TestSD -v
```
