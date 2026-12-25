# Mod: SD-card local provisioning (FAT, read-only)

**Goal.** Let a Millennium terminal take its configuration from a **FAT-formatted SD card** instead of
dialing the Nortel NCC/Manager or having a tech type it in at the craft menu. Drop a config file on an
SD card from a PC, insert it, and the phone provisions itself and goes in service.

**Status:** design only. Implement after the byte-exact reconstruction is validated (190/190) and we
switch to **non-byte-exact development builds** — this is new code, not part of the clean-room ROM
reproduction.

**Boundaries.**
- Provenance: built from the reconstructed firmware's documented hardware interface plus public
  specifications (SD Physical Layer Simplified Spec, Microsoft FAT).
- Lives on the mods-2.11 branch, apart from the byte-identical reconstruction on main.
- **Non-destructive:** this *adds* a provisioning source. NCC dial-back still works when no SD is
  present; nothing existing is removed.

---

## 1. Hardware interface

### 1.1 Bus (shared with the Microwire EEPROM bit-bang)
The config EEPROM is bit-banged over four lines; the SD card taps the same clock/data (SPI mode 0,
MSB-first — compatible with the Microwire timing) and adds its own chip-select:

| SPI role | Line | Payphone port/bit | Notes |
|---|---|---|---|
| SCLK | SK | `CTRL_LATCH` 0x42, bit7 | pulsed by the EEPROM clock primitive |
| MOSI | DI (to device) | 0x41, bit0 | shared bit-bang data (EEPROM DI / modem) |
| MISO | DO (from device) | 0x40, bit1 (input) | shared serial data-in |
| CS | — | **0x41, bit7 (default, configurable)** | see §2 |

The `0x41` latch is already a **shared, multiplexed** bit-bang bus (EEPROM + modem datapump, selected
by control bits), so the SD card is simply a third device selected by its own CS — architecturally
consistent with what's there.

### 1.2 Hardware mods (owned by hardware side — out of firmware scope)
- **Level shifting**: SD is 3.3 V, the bus is 5 V. A shifter + 3.3 V rail + pull-ups are a board mod.
  *(Handled hardware-side; firmware assumes clean 3.3 V signaling at the socket.)*
- SD socket wiring to SK/MOSI/MISO + the chosen CS pin.

### 1.3 Clock speed
Bit-banged → tens of kHz. Fine for SD SPI init (works at arbitrarily slow clocks) and for
config-sized reads (KB). Not for bulk/fast I/O, which this feature does not need.

---

## 2. Configurable chip-select pin

CS = the `0x41` bit7 line (today written only by `panic_fatal`, so effectively free) — **confirmed as
the committed pin (hardware side)**. Kept **retargetable** via three defines as a cheap safety option,
not because it's unsettled — no driver changes if it ever moves:

```c
/* --- SD chip-select (board wiring; change to retarget) --- */
#define SD_CS_PORT    0x41               /* default: panic-only bit on the 0x41 latch */
#define SD_CS_BIT     0x80               /* bit7 */
#define SD_CS_SHADOW  port41_out_shadow  /* b9f8 — the 0x41 OUT shadow (write-only port) */

#define SD_CS_ASSERT()    do { SD_CS_SHADOW &= ~SD_CS_BIT; out0(SD_CS_PORT, SD_CS_SHADOW); } while (0) /* active low */
#define SD_CS_DEASSERT()  do { SD_CS_SHADOW |=  SD_CS_BIT; out0(SD_CS_PORT, SD_CS_SHADOW); } while (0)
```

Notes specific to `0x41` bit7:
- **Shared shadow.** Bit7 is in the same `port41_out_shadow` (b9f8) as EEPROM DI (bit0) and the modem
  bits; CS writes must read-modify-write to preserve the others (the macros do) and run under the
  same `__di()` discipline the EEPROM/modem drivers already use.
- **panic_fatal coexistence.** `panic_fatal` is the only other writer of bit7, and only on a terminal
  panic — harmless to the SD line at that point. One comment in the driver; no real conflict.
- Retarget later = change the three defines (point `SD_CS_SHADOW` at the new port's shadow). A runtime
  config byte is possible if a build ever needs field-selectable CS, but compile-time is the default
  (the pin is a fixed board-wiring fact).

### 2.1 Bus arbitration
Only one device may be selected at a time. SD transactions must **deassert EEPROM CS (0x40 bit6) and
the modem enable** before asserting `SD_CS`, and run inside a `__di()` critical section (shared
shadows). The SD driver never leaves its CS asserted across a yield.

---

## 3. Firmware architecture

Four thin layers, bottom-up:

### 3.1 `spi_bitbang` — byte-oriented SPI (reuses the Microwire primitives)
`uint8_t spi_xfer(uint8_t out)` — shift 8 bits MSB-first: drive MOSI (0x41 bit0 via its shadow),
pulse SCLK (0x42 bit7, the existing EEPROM clock edge), sample MISO (0x40 bit1). SPI mode 0. All under
`__di()`; preserves the other shadow bits. `spi_hz` is whatever the bit loop yields — no tuning needed.

### 3.2 `sdcard` — SD SPI block layer (read-only MVP)
- **Init:** ≥74 clocks with CS high; `CMD0` (GO_IDLE) → R1=0x01; `CMD8` (SEND_IF_COND) to detect v2;
  `ACMD41` (with HCS) / `CMD1` loop until ready; `CMD58` (READ_OCR) to learn SDHC/SDXC (block
  addressing) vs SDSC (byte addressing); `CMD16` set block len 512 for SDSC. CRC7 on commands; data
  CRC16 ignored in SPI mode (or disabled via `CMD59`).
- **Read:** `CMD17` (READ_SINGLE_BLOCK); optional `CMD18` (READ_MULTIPLE) later.
- **Addressing:** handle both byte-addressed (SDSC) and block-addressed (SDHC/SDXC).
- No write path in the MVP.

### 3.3 `fat_ro` — read-only FAT reader (petit-FatFs-class, ~2–4 KB)
- Parse MBR partition table → BPB/BIOS-parameter-block; support **FAT12/16/32**.
- Mount, walk the root directory, find the config file by fixed 8.3 name (e.g. `MILLENNI.CFG`),
  follow its cluster chain, stream its bytes. Long-file-name support not required.
- Read-only: no FAT/dir writes in the MVP.

### 3.4 `sd_provision` — adapter into the existing config path
Reads the config file and produces a `config_image`, then hands it to the existing
`config_save()` → `config_load()`/validate path (see §4).

---

## 4. Config file format — TEXT key=value (decided 2026-12-03)

`MILLENNI.CFG` is a **human-editable text key=value file**, not a binary dump — an installer edits it in
any text editor, no PC tool required to author one.

- **Format:** one `KEY = VALUE` per line; `#` comments; whitespace-tolerant; values decimal/hex/string per
  field. Unknown keys ignored (forward-compat); missing keys take a template default.
- **Parser (new cave module `cfg_text`):** reads the file (via `fat_ro` + a small line reader), maps each
  key to its `config_image` field (offset + encoding), merges onto a base template, and **stamps the three
  signatures itself** (`0xA5C4` @+0x00, `0x1F2E` @+0x18, `0x5A3B` @+0x90 — the installer never hand-edits
  magic bytes). The result is the same 156-byte `config_image` the validated path already consumes, so the
  downstream (signature gate → provision → `config_save`) is unchanged and stays covered by the emulator
  test.
- **Binary dump still accepted (fallback):** the validated binary-dump path stays, for cloning an
  already-provisioned unit (dump its EEPROM image, drop it on a card). The loader selects by extension or a
  header line.
- **Open dependency:** the KEY→offset/encoding map — which `config_image` fields to expose and how they are
  encoded (the NCC table encodings the binary MVP deliberately sidestepped). Start from the installer-
  relevant fields (terminal id, dial/NCC params, rate/coin params) over a dumped template and expand as the
  field map is pinned from the reconstruction's config structs.
- `tools/make_sd.py` gains a text mode: author/validate the text file, stamp signatures, build the card
  (today it frames a binary config).

---

## 5. Integration / provisioning flow

Hook point is the terminal's existing loader, `config_load` (bank_06), which today reads
`config_image` from EEPROM, checks the three signatures, falls back to a built-in default, and sets
the in-service decision.

Flow:
```
boot → config_load()
  if EEPROM config_image signatures valid → in service (unchanged)
  else:
     if SD present AND MILLENNI.CFG parses to a valid config_image:
         config_save(image_from_SD)   → EEPROM          [NEW]
         re-validate → in service, no NCC call
     else:
         existing default/out-of-service path (NCC dial-back still available)
```

**Triggers (both):**
1. **Automatic** on boot when the EEPROM config is invalid and a valid SD config is present.
2. **Craft-menu entry** "provision from SD" to (re)load on demand.

NCC provisioning is untouched and remains the fallback when no SD/file is present — so dial-back
becomes *optional*, not removed.

---

## 6. Code placement & size

New modules: `drivers/sdcard.c` (SPI + SD block), `fs/fat_ro.c`, `card_or_boot/sd_provision.c`.
Rough size: SPI ~100 LOC, SD ~300, FAT-RO ~400, adapter ~150 → **~1 KB code**, trivial in 512 KB.
In the non-byte-exact dev build these get assigned to a bank and wired with `__bank_call` stubs via
the existing `slink` + MMU180 banked pipeline (extend, don't invent). Fixed hardware bindings (ports,
the `config_image`/EEPROM layout, vectors) come from the reconstruction's headers.

---

## 7. Testing
- **Host unit tests** for `fat_ro` and the SD SPI state machine against a real FAT image file and a
  recorded card trace — no hardware needed.
- **Emulator**: the vekejsn millennium-emulator would need the bit-bang SD device modeled (it isn't
  today) to test end-to-end in software; otherwise bring-up is on hardware.
- **Hardware bring-up**: scope the bit-bang lines + CS; verify CMD0/CMD8/ACMD41 handshake; read a
  known block; then the full provision flow.

---

## 8. Risks & mitigations
- **SD init on a slow bit-bang clock** — most cards tolerate slow SPI; retry ACMD41 with timeout;
  support CMD1 (older cards) as fallback.
- **FAT variability** (FAT16 vs FAT32, cluster sizes, MBR vs superfloppy) — support all; fail safe to
  the existing NCC path if the card won't parse.
- **Bus contention** — strict CS discipline + `__di()`; never disturb EEPROM/modem shadow bits.
- **CS pin** — resolved: 0x41 bit7 (the panic pin) is confirmed hardware-side; the configurable
  abstraction (§2) stays as a cheap retarget option, not a pending risk.

---

## 9. Dependencies / open items
1. Byte-exact validation complete → non-byte-exact dev build. (Gate for a *full* rebuild only; the
   deployable **code-cave patch path is already proven**, so not a blocker for fielding the patch.)
2. **CS pin — hardware confirm.** CS moved to **0x43 bit7** (the earlier 0x41 bit7 was firmware-driven —
   the emulator caught spurious selection from boot). 0x43 bit7 is logically free (firmware uses only bits
   0-2 + bit5 of this latch). Physical pin to confirm free/available: **Q7 of the 74ACT273 octal output
   latch decoded to I/O port 0x43** — one of U11/U12/U13/U15/U35 (the specific device needs the schematic;
   identify by which ACT273's clock pulses on an `OUT` to 0x43, then Q7 of that chip = the free bit, pin 19
   on a DIP 273). [awaiting hardware check]
3. ~~Level shifter + 3.3 V rail + SD socket~~ — handled hardware-side.
4. ~~Config file format~~ — **resolved: text key=value (§4); binary dump kept as a fallback.**
5. PC-side tool — `tools/make_sd.py` builds/validates the SD image (done); the text-authoring mode +
   `config_image` dump/edit tool is open (§4).
6. **SD WRITE path** — *IMPLEMENTED (block + FAT in-place write; config backup).* `sd_write_block()`
   (CMD24, `sdcard.c`) + `fat_write_file()` (in-place same-size overwrite, no cluster allocation /
   directory changes — `fat_ro.c`) + `sd_backup()` ("Save config to SD": live `config_image` ->
   `MILLENNI.CFG`, `sd_backup.c`). Host-validated byte-exact on FAT12 + FAT16 (`test/test_fatwr.c`,
   write -> re-mount -> read-back). SPI block-write compiles clean and mirrors the validated read
   path; functional in-ROM test needs the emulator CMD24 path (next, same as the read path's
   emulator bring-up). Foundations for CDR offload / event-log capture / field pulls and #7. Shared
   with #7.
7. **EEPROM-replacement variant** — *design + backing-store skeleton done (`EEPROM_REPLACEMENT.md`,
   `src/sd_eeprom.{c,h}`).* Hook the firmware's Microwire EEPROM word primitives (`eeprom_read_words`
   bank_06:78f6 / `eeprom_write_word` 797e) so the whole EEPROM read/write path runs off an SD-resident
   image. Architecture: RAM shadow of the device, loaded from `EEPROM.BIN` at boot, reads served from
   the shadow, writes update it + dirty-flag, batched `sd_eeprom_flush()` to the card (mirrors the
   chip's speed, avoids per-write SD wear). Host-validated byte-exact mount/write/flush/persist on
   FAT12 + FAT16. Builds on the SD write path (#6). Remaining: geometry pin, the two trampolines +
   their ABI, flush cadence, SRAM placement, emulator test — see `EEPROM_REPLACEMENT.md` §6.

## 10. Future extensions (deferred — on hold per owner)
- **§10.1 Operator UX** (menu-triggered provision, VFD filename, VFD SD diagnostics) — **HOLD.**
- **§10.2 Firmware / voiceware update from SD via the DLA** — **HOLD**, but design the SD write + `fat_ro`
  arbitrary-size read layers so it slots in cleanly later (it reuses them; see §10.2).

### 10.1 Operator control & VFD feedback (deferred — post-MVP)

Beyond the automatic boot-time hook, provisioning should be operator-drivable with on-screen feedback:

- **Menu-triggered provisioning.** Add an SD entry to the craft/maintenance menu so an installer
  can provision *on demand* — insert card → select **“Load config from SD”** → `sd_provision_try()`
  runs and the change takes effect without a reboot (re-run `config_load`’s post-load fixup +
  selection-table rebuild so it applies live). Offer the reverse too — **“Save config to SD”** — an
  `sd_backup()` that dumps the live `config_image` to `MILLENNI.CFG` for cloning/backup (needs the
  SD *write* path, shared with the Phase-2 EEPROM-replacement work).
  *RE to pin when built:* the craft/maintenance menu dispatch (menu table + key handler) and how to
  register a new item.

- **Show the filename on the VFD.** During any provision (boot or menu), write the file in use
  (`MILLENNI.CFG`, or the chosen name once multi-file is supported) to the VFD so the operator sees
  what is loading.
  *RE to pin:* the VFD string-write primitive (VFD control latch `0x42` / data port `0x60`, per the
  reconstruction) and the display geometry (line count / width).

- **SD status on the VFD (diagnostics).** A maintenance/diagnostics screen showing SD-subsystem
  state — card present/absent, init result, FAT mount, file found, image valid, last provision
  result — for field troubleshooting. This maps directly from what the driver already exposes:
  `sd_card_t` (`ready`, `sdhc`) plus the `SDP_*` (`sd_provision.h`) and `SD_ERR_*` (`sdcard.h`)
  return codes → short status strings. It’s the natural companion to the menu item and the hook for
  later read/write diagnostics.

The existing driver is already shaped for this — every layer returns a discrete status code rather
than a bare pass/fail, so the VFD strings are a lookup, not new plumbing. All deferred until after
the provisioning MVP lands; the main new RE targets are the **menu dispatch** and the **VFD
string-write routine + geometry**.

### 10.2 Field update from SD — voiceware & firmware via the DLA (deferred — larger mod)

The two-chip design makes this cleaner than it first looks. The **X1 “DLA” (Download Application)**
chip already contains the entire field-update pipeline:
- a RAM-resident **M29F040B flash driver** (unlock `0x5555`/`0x2AAA`, `erase_block`, program),
- a **download engine** with CRC-16/CCITT verification (RX ISR `0x02F9`, 8 KB staging buffer `@0x817C`),
- the VFD status output, and the **U2→DLA handoff** that enters it.

Today the download *source* is the modem (NCC) — the slow, painful part of a field update, because
voiceware and firmware images are large (X1 is ~500 KB; ~462 KB of it programmable). **SD-sourcing
swaps only the source:** feed the DLA’s download engine from SD/FAT block reads instead of the modem
RX ISR. Everything dangerous — flash erase/program, CRC verification, interrupted-update recovery — is
*reused* from the DLA, not reinvented, so it inherits the DLA’s existing safety. `fat_ro` already reads
arbitrary-size files, so the large-payload case is covered by this mod’s layers.

Generalizes beyond voiceware to **any DLA payload**: full U2 firmware, the DLA itself, and voiceware /
per-language voice-prompt packs (the config carries `number_of_languages` + language-scroll order, so a
card could hold several language packs). Natural pairing with the menu item (§10.1): **“Update from SD”**
→ pick a payload → the DLA flashes it, with progress / CRC status on the VFD.

*RE to pin when built:* the DLA download-engine input interface (where it pulls bytes + the image
header/CRC format), the U2→DLA handoff entry, and the flash-region map per payload type. This is bigger
than config provisioning (a DLA-side mod that touches flash), so it lands after the provisioning MVP —
but it reuses this mod’s SD + FAT layers wholesale as the byte source. Flashing is the one genuinely
brick-risky operation, so it stays entirely inside the DLA’s existing verify-before-commit path; SD only
delivers bytes.
