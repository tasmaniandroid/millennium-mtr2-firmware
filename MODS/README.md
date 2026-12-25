# Millennium Payphone Mods

Deployable code-cave modifications for the Nortel Millennium MTR2 payphone firmware
(NKA1X02, FW 2.11, Zilog Z180 / HD64180, 512 KB banked ROM). Each mod is a ROM patch
that hooks into the stock firmware through a bank-switched code cave, leaving the
original behaviour intact and reversible.

## Mods

### `sd-provisioning/` — SD-card provisioning &nbsp;·&nbsp; **validated in emulator**
Provisions a terminal from a FAT-formatted SD card: a `MILLENNI.CFG` file in the card
root is validated and loaded into the configuration image, carrying the unit **in
service with no NCC dial-back**. The SD card shares the EEPROM's Microwire bit-bang bus
with its own chip-select, so no extra port hardware is required.

- **Non-destructive**: no card / no file / bad read → the stock EEPROM + NCC path runs
  unchanged, so dial-in provisioning still works for anyone who prefers it.
- **Anti-wear**: skips the EEPROM write when the SD image already matches what is loaded.
- **Validated end-to-end** in the Millennium emulator (see `sd-provisioning/VALIDATION.md`):
  valid card → terminal in service; no card → non-destructive.

See `sd-provisioning/DESIGN.md` for the hook, pin bindings, and cave layout.
Build with `sd-provisioning/build/build_rom.sh`; create provisioning cards with
`sd-provisioning/tools/make_sd.py`.

### `sle4442/` — SLE4442 smartcard &nbsp;·&nbsp; *design stage*
A full-module code-cave replacement for the card interface, trampolined from a hook so
it can be dropped in and verified incrementally. See `sle4442/DESIGN.md`.

## Building

The firmware mods compile against the ROM-derived firmware interface (hardware port and
shadow definitions) and link into a free ROM bank, then patch the hook site. The build
driver (`sd-provisioning/build/build_rom.sh`) expects:

- the reconstruction's firmware headers (`io_z180.h`, `z180.h`, `config.h`) on the include path,
- the **Softools SC180** Z180 C compiler + SLINK (the firmware's own toolchain), and
- the base firmware image to patch.

Built ROM binaries, disk images, and link/compile intermediates are regenerable build
artifacts and are intentionally git-ignored — this repository is source-only.

## Provenance

Clean-room work: the mods are built from the ROM-derived reconstruction's documented
hardware interface plus public specifications (SD Physical Layer Simplified Spec,
Microsoft FAT), and analysis of the public firmware image. The toolchain is the Softools SC180 compiler.
