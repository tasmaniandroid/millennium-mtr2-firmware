# Mod: SLE4442 smart-card support

**Goal.** Add support for the **SLE4442** protected-memory card (common, readily available) to the
existing card reader, so the terminal can read/use a modern, obtainable card instead of the obsolete
SLE4406 prepaid cards it was built for.

**Status:** design + **first-attempt transport driver written** (`src/sle4442.c` + `src/sle4442.h`,
2026-12-03) — the full SLE4442 bus protocol (reset/ATR, START/STOP, byte I/O, READ/UPDATE MAIN, READ
SECURITY, PSC verify) from the public Infineon spec, in the reconstruction's `sle4406.c` house style.
Not built/tested yet (no sle4442 build pipeline or emulator sync-card device). Targeted at an
**interim non-byte-exact build** (we don't need the full 190/190 — the card reader block is the
dependency, and this is additive new code). New feature, not clean-room reconstruction.

**Derivation / clean-room method (user-directed 2026-12-03):** the released mod derives only from the
**public ROM image** (carve the bits we reuse, reimplement, verify byte-exact) and public specs —
nothing else. The SLE4442 *transport* is new (public Infineon spec; the ROM has
SLE4406, not SLE4442, so there is nothing to carve for it). The smart-card *application* features we
reuse (card-type dispatch, the DES authenticity check = ROM op 728, NOT Mondex stored-value which is
defunct) ARE in the ROM and are already traced in the reconstruction's card analysis notes — so "borrow from the Mondex-enabled
firmware" means re-derive those from the ROM and verify, not copy. House style is matched from our own `sle4406.c` (the tree this merges into).

**Boundaries.**
- New by construction: the SLE4442 was never in the original firmware, so there is nothing to copy
  from. This is written from the public Infineon SLE4442 spec plus the reconstruction's reader primitives.
- Additive only: new driver module + a card-type dispatch branch. **Does not alter** the reconstruction's
  reproduction of existing functions. The validated byte-exact snapshot is preserved/tagged as the
  provenance artifact; feature work happens on a branch off it.
- Lives on the mods-2.11 branch, apart from the byte-identical reconstruction on main.

## 0. Why an interim build is fine here
- SLE4442 is **5 V** — same as the existing card interface. **No level-shifter, no front-end change**
  (unlike the SD mod).
- It **reuses the existing synchronous reader hardware** (the SLE4406 path): same contacts, same bit
  primitives. Nothing new on the board.
- It's **additive** — a new protocol driver + a dispatch branch. The validation just needs to cover the
  reader primitives we call (confidence), not the whole image.

## 1. Hardware interface (existing, reused)
The SLE4442 is a 2-wire synchronous card (CLK + bidirectional I/O + RST) on the same contacts the
SLE4406 driver already bit-bangs:

| Line | Port/bit (reconstruction) |
|---|---|
| I/O (data, **bidirectional**) | `CARD_DATA` 0xC0 bit1 |
| CLK | `CARD_CLK` 0xC1 bit3 (via `card_c1_shadow`) |
| RST | `CARD_RST` 0xC2 bit3 |

Reused primitives from `card/sle4406.c`: `card_clock_high()`, `card_clock_low()`, the I/O read bit
(`in0(CARD_DATA) & CARD_DO_BIT`), and reset handling.

**One thing to confirm:** SLE4442 writes and the START/STOP conditions require **driving** the I/O line
*to* the card, not just reading it. The SLE4406 path is read-dominant but its credit-burn step does
drive the line, so a card-I/O-out primitive likely exists; if not, add a minimal `card_io_set(level)`
that drives `CARD_DATA` via its shadow. (Pure hardware-primitive work, no clean-room impact.)

## 2. SLE4442 protocol (public spec)
- **Reset:** pulse RST with CLK running → card clocks out a 32-bit ATR/reset response (used for
  card-type detection, §4).
- **Bus conditions:** START = I/O falling while CLK high; STOP = I/O rising while CLK high.
- **Command = 3 bytes** (control, address, data), clocked LSB-first on I/O:
  | Cmd | Code | Use |
  |---|---|---|
  | READ MAIN MEMORY | 0x30 | stream 256 bytes from `addr` |
  | UPDATE MAIN MEMORY | 0x38 | write one byte (needs PSC verified + unprotected) |
  | READ SECURITY MEMORY | 0x31 | 4 bytes: error counter + (unreadable) PSC |
  | UPDATE SECURITY MEMORY | 0x39 | write security byte (error counter) |
  | COMPARE VERIFICATION DATA | 0x33 | submit a PSC byte/bit |
  | READ/WRITE PROTECTION MEMORY | 0x34 / 0x3C | protect first 32 bytes |
- **PROCESSING:** after any write/compare, clock the card ~N pulses while it does the internal EEPROM
  write before the next command.
- **PSC (3-byte passcode)** gate for writes: read error counter → write-attempt bit (decrement) →
  COMPARE the 3 PSC bytes → on match, write error counter back to 0xFF (reset attempts). Then writes
  are authorized. Reads of main memory need no PSC.

## 3. New driver module `sle4442.c`
Low level (on the reused primitives):
`sle4442_reset()→atr`, `sle4442_start()`, `sle4442_stop()`, `sle4442_send_byte(b)`,
`sle4442_read_byte()`, `sle4442_processing(n)`.
High level:
`sle4442_read_main(addr, buf, len)`, `sle4442_read_security(sec4)`, `sle4442_verify_psc(psc3)→ok`,
`sle4442_update_main(addr, data)` (PSC-gated), `sle4442_update_security(...)`.

## 4. Integration (additive)
- **Card-type detection:** on insert/activation, pulse RST and inspect the response — an SLE4442
  reset/ATR is distinguishable from the SLE4406 bitstream and from an async ISO-7816 ATR. Add an
  SLE4442 case to the existing card-type/slot dispatch.
- **Dispatch branch:** route SLE4442 cards to `sle4442.c`; leave the SLE4406 and ISO-7816 paths
  untouched.
- **Application mapping (needs product decision):** what the phone *does* with an SLE4442 — e.g. treat
  it as a stored-value card (map its main memory to the card-credit logic), or as a service/config
  card. That's a separate call from the driver; the driver just exposes read/write.
  - **Lead candidate written up:** `STORED_VALUE.md` — a **coin-topped stored-value cash card** (the
    payphone loads value by accepting coins into the cashbox and debits per call; self-contained, no
    backend; anti-clone via the ROM's DES card-auth with your own keys). This is the recommended path
    for "real stored-value cash cards" — see that doc.

### 4.1 Code-cave + trampoline variant (for *replacing* an existing card module)

If the SLE4442 driver is structured to **replace** an existing card module (not merely add a parallel
branch), build it the way the SD-provisioning mod is built: as a **full, self-contained module in a ROM
code-cave**, reached by a **trampoline/hook** patched into the existing card-type/slot dispatch. Why:

- **Deployable as a ROM patch** — no full non-byte-exact rebuild needed to field it (same path as SD
  provisioning): compile the module, place it in a free cave, hook the dispatch to far-call it.
- **Fully verified in isolation** — the module is a discrete, testable unit (host + emulator) and the
  hook is a small, auditable patch, so the whole thing can be verified before it touches the image.
- **Clean drop-in later** — when the full byte-exact build is ready, the same module lifts out of the
  cave and links in natively (the hook becomes an ordinary call), so the cave work is not throwaway.

Reuse the SD mod's cave mechanics verbatim: compile + size against the cave budget; link with
**SC180.LIB** (the Softools runtime — we have it, it carries the `__l*`/`__ul*` math helpers + `__fent`)
for library helpers; inline `in0`/`out0`; `--defs` the firmware globals; and use the MMU180 far-call
ABI (`__bank_call` 0x3260 / `__bank_jump` 0x32AD, inline `DB lo,hi,bank`) for the cross-bank hook. The
§5 interim (non-byte-exact) build stays the alternative for when a full rebuild is acceptable.

## 5. Interim-build plan
1. **Tag/preserve** the validated byte-exact snapshot first (the clean-room provenance reference) —
   coordinate with the peer so we branch from a known point, not mid-bucket-(b).
2. **Feature branch** off that snapshot (don't edit `main` while the peer is closing bucket-(b) —
   avoids collision and keeps feature work clearly separate from the clean-room line).
3. Compile **non-byte-exact** (normal SC180, optimization allowed) with `sle4442.c` + the dispatch
   branch added; bank-place via the existing slink/MMU180 pipeline.
4. Test the protocol on the emulator (if it models the sync card bus) or on hardware with a real
   SLE4442 and a known main-memory image.

## 6. Open items
1. Confirm the SLE4406 sync primitives (`card_clock_*`, `card_read_byte`) are C-regenerated/validated
   (peer) — raises confidence for building on them. (Not strictly required on a non-byte-exact build.)
2. Confirm/add the card-I/O **drive** primitive (§1).
3. Card-type detection method — exact reset-response discriminator for SLE4442 vs SLE4406.
4. **Application mapping** — the product decision on what an SLE4442 card means to the phone (§4).
5. The non-byte-exact dev-build mechanism must be stood up (depends on validation wrapping).
