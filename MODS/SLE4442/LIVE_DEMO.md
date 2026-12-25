# Live SLE4442 card call — integration map (2026-12-03)

Driving the emulator toward a *live* demo (the firmware's own session reading an SLE4442, recognising it, and
debiting it during a real call) — vs. the function-level proofs already in `TestSLE4442InROM`. This documents
what was learned empirically and what the remaining integration requires.

## Emulator enabler (DONE)
`card_insert(kind="sle4442", hex_image=..., psc=...)` now inserts an SLE4442 through the HTTP/Python API and
the firmware detects it (card sensors seated). Committed: emulator `1d54cbd`.

## The install → in-service flow (empirical, via the Python API)
Driving `nka1x02_combined_1mb.bin` (board mtr2) with mm_manager on 127.0.0.1:16420:
1. Boot → "out of service". Craft entry (cover open, `55555*`), install menu (`#`).
2. C.O. line test (go offhook; modem answer) → passes.
3. **NCC download**: "Press * to start NCC download" → run continuously at 64× → "Completed: 02", ~30 KB of
   tables received, clock/tables provisioned.
4. **Keypad test**: "Go offhook, press all buttons, then onhook" — must go offhook, press every key, onhook.
5. **Card-acceptance test**: "Please insert and remove your card" → "Insert entire card then remove quickly"
   (a swipe). The firmware reads the card and checks its type against the provisioned Card table:
   - A **magnetic** swipe (default track2) → read OK but **"Not an accepted card. See list"** (PAN not in a
     provisioned accepted range).
   - An **SLE4442** → **"Cannot read card. Try a different card"** — the firmware attempts its native
     **SLE4406 synchronous read**, which does not understand the SLE4442, so the read itself fails.
6. (After an accepted card) → in service.

## Why the firmware can't read an SLE4442 — the read stack (RE)
`card_cmd_handler` (bank_6c:742d) → `card_read_verify_region` (bank_6c:72d8) → `card_read_bytes`
(bank_6c:6fbc) → **`ReadSle4406Byte` (resident @0x0d17)**, a per-byte SLE4406 bit-bang. `card_read_verify_region`
reads the region **twice and compares** (returns 0x9525 on mismatch = "Cannot read card"). The SLE4442 speaks a
different (command-based) protocol, so the SLE4406 bit-bang returns inconsistent garbage → 0x9525.

## The remaining integration (the live demo needs all of this)
1. **Read-hook** — the firmware must read the SLE4442. Cleanest point: the resident per-byte reader
   `ReadSle4406Byte` (0x0d17), or `card_read_bytes` (bank_6c:6fbc). When an SLE4442 is present, serve the
   bytes of a **synthesised GPM103 record** (manufacturer[0-2], card-details[3], serial[4-6], checkbyte[7],
   counter[8-12]) built from the SLE4442's main memory (read via the mod driver) instead of the bit-bang.
2. **DES mint** — the synthesised record's checkbyte must satisfy `card_type_scard_des_check`. Either the
   read-hook serves raw bytes that BCD-build (via `card_record_build_bcd_9x`) to a DES-consistent record, or
   the record-build hook **RB** (veneer 0x33F7, already proven to dispatch) mints byte7 =
   `scard_des_encrypt(key[svc], record)` after the BCD build. The mod minting at runtime avoids any card-side
   crypto.
3. **Card-table coupling** — the synthesised serial must fall in a provisioned accepted PAN range, and
   card[1]/card[3] must match that entry's prefix/nibble/service-code (or the mod provisions a matching entry).
4. **Recognition + value + debit** — already proven in `TestSLE4442InROM` (recognition ACCEPTS; the value and
   debit veneers drive the SLE4442). During a live call these fire from the firmware's APDU session
   (`apdu_session_proc_b`, bank_78, at state 0xFF80, which calls the record-build veneer 0x33F4 → RB).
5. **Call flow** — drive a card-paid call (offhook, dial, select card payment) so the firmware runs the APDU
   session against the inserted SLE4442.

## Status
The card *logic* is fully proven (driver, recognition, value, debit, the RB dispatch) and the firmware
integration is now fully mapped. The live demo is a multi-piece build on top of that — principally the
**read-hook** (so the firmware's own read sees the SLE4442) plus the DES-mint and the call-flow driving.

## UPDATE (2026-12-03): production ROM built; the read-hook is multi-stage (WIP)

`build_prod_rom.sh` builds a dormant production mod (no selftest / no boot hook): READ-HOOK at
`ReadSle4406Byte` (0x0d17) → cave stub serving `SYNTH_BUF` (the SLE4442 read once by
`sle4442_build_synth`); RB at veneer 0x33F7 (builds the record from the card serial, mints the DES via
the cave `scard_des_encrypt` veneer, calls `card_type_match_lookup`); value/debit veneers to the SLE4442
prepaid path. Commit mods 754698e.

**Finding:** hooking the per-byte reader 0x0d17 alone does **not** make the firmware read an SLE4442 — the
install card test still shows "Cannot read card". The SLE4406 read is **multi-stage**:
`card_cmd_handler` (bank_6c:742d) dispatches APDU-style commands (read region 0xD4, verify, counter ops),
gated by `func_0x3436` (a precondition — card powered/present) before `card_read_verify_region`. The
failure is at the **power-up / ATR / precondition** stage, earlier than the per-byte read, so a working
read bridge needs a hook there too (or a higher-level hook at `card_cmd_handler` / `card_read_verify_region`
that synthesises the whole SLE4406 response from the SLE4442). 0x0d17 is also shared by a power-probe and a
compare-read, so a per-byte hook is not the right seam.

**Assessment:** bridging the SLE4406↔SLE4442 protocol across all the firmware read stages (power-up, ATR,
precondition, region read+verify) is a substantial RE+build effort — a dedicated-session task, larger than
a single deadline window. All the *card logic* above the read (recognition, value, debit, the RB dispatch)
is already proven; the remaining gap is this protocol bridge in the firmware's read path.

## UPDATE 2 (2026-12-03): the install card test is MAGNETIC-only — the smart read is call-path only

Diagnostics with the production ROM (read-hook @0x0d17 + a precheck hook @0x3436) show the byte reader
0x0d17 is **never reached** during the install card test (SLE_PRESENT stays 0, SYNTH_BUF stays zero,
_card_bit_pos stays 0 across every insert/remove cycle), even with the precheck forced OK. So the install
"Insert entire card then remove quickly" test is a **magnetic swipe**: an SLE4442 (a smart card, held
seated, never swiped) yields no swipe data → "Cannot read card", and the firmware's SLE4406 synchronous
read path (card_cmd_handler → card_read_verify_region → card_read_bytes → 0x0d17) is not involved.

**Consequences for the live demo:**
1. **In service** must be reached with a **magnetic** card whose PAN is in a provisioned accepted range
   (the SLE4442 cannot pass the install card test — that test is not where a smart card is used).
2. The SLE4442 smart-card read (and thus the read-hook / RB / value / debit) is exercised only during a
   **card-paid call**, not install. So the live demo is: in-service (magnetic) → start a card call →
   insert the SLE4442 → the call's smart-card read → recognition → debit.
3. The correct smart-read seam for the call path still needs confirming (0x0d17 is the SLE4406 byte
   reader, but whether the call's card session routes through it — vs. another path — was not observable
   from the install test, which never does a smart read).

**Honest status:** the live demo is a dedicated-session effort. All the card *logic* (driver, recognition,
value, debit, the RB dispatch) is proven in `TestSLE4442InROM`; the emulator can insert an SLE4442; the
install/read internals are mapped. What remains is multi-part firmware-flow integration (in-service via a
magnetic card, the card-call flow, and confirming + bridging the call's smart-read seam) — more than fits a
single deadline window.
