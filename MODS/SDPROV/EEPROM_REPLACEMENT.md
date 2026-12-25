# EEPROM-replacement variant (DESIGN.md §9 #7)

**Status:** design + host-testable backing-store skeleton (`src/sd_eeprom.{c,h}`). Firmware
trampoline wiring + emulator functional test are the next steps (same playbook as SD provisioning).

**Goal.** Make the SD card the *primary* config/NVRAM store, not just a one-time provisioning
source: socket out the serial Microwire EEPROM and redirect the firmware's entire EEPROM read/write
path to an SD-resident image. The unit then keeps all persistent state (config, CDR, call stats,
totals) on the card.

This builds directly on the SD **write** path (DESIGN.md §9 #6: `sd_write_block` / `fat_write_file`
/ `sd_backup`).

---

## 1. What the firmware's EEPROM path looks like (ROM-derived, reconstruction maps)

The config/NVRAM EEPROM is a serial **Microwire 93C-series** device, bit-banged over the shared
Microwire bus. All of it funnels through a small set of bank_06 primitives:

| Routine | Addr (bank_06) | Role |
|---|---|---|
| `eeprom_read_words` | `0x78f6` | read N words from a word-address into a RAM buffer (READ, opcode `0x80`) |
| `eeprom_read_words_rel` | `0x790f` | relative-address variant of the above |
| `eeprom_write_word` | `0x797e` | write one word (EWEN `0x30` -> WRITE `0x40` -> EWDS `0x20`) |
| `eeprom_send_cmd` | `0x79fc` | shift a Microwire {start, opcode, address} frame |
| `eeprom_shift_out_word` / `_bits` | `0x7a38` / `0x7a3e` | shift a 16-bit word / N bits out (DI) |
| `eeprom_clock_bit`, `eeprom_sk_low`, `eeprom_deselect` | `0x79dc` / `0x79ed` / `0x79bf` | SK/CS line helpers |
| `config_block_rw` | `0x78a3` (C) | higher-level config read/write wrapper over the word primitives |
| `eeprom_commit_delay` | bank_00:`0x63fa` | post-write commit delay |

Bus pins (shared Microwire bus, same as the SD lines — see `sd_hw.h`): **CS = 0x40 bit6**,
**DI = 0x41 bit0**, **SK = 0x42 bit7**, **DO read from 0x40** (shifted in bit by bit). Shadows
`port40_out_shadow` / `port41_out_shadow` / `eeprom_ctrl_shadow` (`0xB9F7`).

**The two interception points are `eeprom_read_words` and `eeprom_write_word`.** Everything above
them (config_block_rw, CDR writer, stats) is unchanged; redirecting these two moves the *entire*
EEPROM path onto the SD.

---

## 2. Architecture — RAM shadow, SD-backed

A naive "every word read/write hits the SD" design would be slow (512-byte block RMW per 16-bit
word) and wear the card (CDR writes after every call). Instead:

```
  boot:   EEPROM.BIN (SD, FAT) --load--> RAM shadow (the whole device image, word-addressed)
  read:   eeprom_read_words   -> copy words straight out of the RAM shadow      (fast, no SD)
  write:  eeprom_write_word   -> update the RAM shadow word + mark dirty         (fast, no SD)
  flush:  sd_eeprom_flush()   -> write the dirty image back to EEPROM.BIN        (batched)
```

This mirrors the real chip's behaviour (fast random word access) and batches SD traffic. The shadow
is the runtime source of truth; the SD file is the persistent backing.

**Flush policy (to pin):** flush on a safe cadence — after a call teardown / CDR commit, on an idle
tick, and/or on a bounded dirty-word count — never mid-call, and always watchdog-kicked (a flush is
one or a few 512-byte block writes). A power-loss between a write and a flush loses only the
unflushed delta; the stock EEPROM had the same window between a word write and its commit, so this
is acceptable, and the flush cadence bounds it.

---

## 3. Geometry (PIN WHEN BUILT)

The RAM shadow and `EEPROM.BIN` must match the device size. `config_image` is 156 B (78 words) but
the EEPROM holds more (CDR records, call stats, totals). **Pin the total size by scanning every
`eeprom_read_words` / `eeprom_write_word` call site for the maximum word address used**, then round
up to the device (likely 93C66 = 512 words = 1 KB, or larger). `EEPROM_WORDS` in `sd_eeprom.h` is
the single knob; the host skeleton defaults to 512 words (1 KB) pending that scan.

---

## 4. Firmware hook (trampoline) — next step

Same code-cave playbook as SD provisioning. Two descriptor/prologue trampolines:

- `eeprom_read_words` (0x78f6): redirect to `sd_eeprom_read_words(word_addr, dest, count)` reading
  from the shadow. Register/stack ABI to pin from the decompile (dest ptr via `ix+6/7`; start
  word + count in HL/derived — confirm exact ABI when wiring).
- `eeprom_write_word` (0x797e): redirect to `sd_eeprom_write_word(word_addr, value)` updating the
  shadow + dirty set; schedule a flush per the policy above.

Fallback: if the SD image can't be mounted at boot, **leave the stock EEPROM path intact** (don't
install the trampolines, or have them fall through to the original primitives) so a card-less or
EEPROM-still-present unit boots normally. Non-destructive, like the provisioning hook.

RAM shadow placement: reuse the SD mod's BSS region approach (above the stack, self-initialised);
~1 KB for a 512-word device. Pin the exact SRAM address at integration.

---

## 5. Relationship to provisioning / backup

- **Provisioning** (`sd_provision.c`) seeds `config_image` from `MILLENNI.CFG` once at boot.
- **Backup** (`sd_backup.c`) dumps `config_image` to `MILLENNI.CFG`.
- **EEPROM-replacement** (`sd_eeprom.c`) makes the SD the live backing for the *whole* EEPROM, so
  config/CDR/stats all persist to the card continuously. Provisioning/backup still work (the config
  is a sub-range of the EEPROM image); the card just also carries everything else.

`EEPROM.BIN` is a flat word-addressed image of the device; `MILLENNI.CFG` remains the human-friendly
config-only file. A unit can run from either model.

---

## 6. Open items

1. **Geometry pin** — max word address across all call sites -> `EEPROM_WORDS` (§3).
2. **Exact register/stack ABI** of `eeprom_read_words` / `eeprom_write_word` for the trampolines (§4).
3. **Flush cadence** — the safe hook points (call teardown / idle / dirty-count) (§2).
4. **SRAM placement** of the RAM shadow (§4).
5. **Emulator** — extend the SD device with CMD24 write (shared with §9 #6) and add an EEPROM-backed
   boot test (load `EEPROM.BIN`, exercise read/write/flush), then the in-ROM trampoline test.
