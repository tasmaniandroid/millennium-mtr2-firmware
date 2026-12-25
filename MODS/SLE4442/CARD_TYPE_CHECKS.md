# SLE4442 as a full card — card-type checks: investigation + completion roadmap

Goal: the firmware **recognises, accepts, and debits** an SLE4442 as a prepaid card across a real call —
not just the value/debit math (already proven in-ROM), but the full card session end to end.

This doc records what was established by investigation (2026-12-03) and the concrete remaining steps. It is a
real, multi-step RE + integration effort; several pieces still need **dynamic traces** to pin.

## Already proven
- **Money path:** the firmware's value/debit veneers (0x33E8, 0x3412) redirect to the SLE4442 — value reads
  the SLE4442 balance, debit decrements it (`TestSLE4442InROM`).
- **NCC loop:** full provisioning table download from mm_manager works (`../../millennium-emulator/NCC_BRINGUP.md`).

## The card subsystem (three physical interfaces — don't conflate them)
1. **Magstripe** (DMA, port 0x40) — Track-2 credit/debit swipe.
2. **SLE4406/GPM103 synchronous** (ports 0xC0–0xC2: data 0xC0 bit1, clock 0xC1 bit3, reset 0xC2 bit3) — the
   classic prepaid phone card. **The SLE4442 mod lives here** (`sle44Miso` drives 0xC0 bit1).
3. **ISO-7816 microprocessor** (Z180 CSI/O, ports 0x0A/0x0B) — the admin "Smart Card Test" path / MONDEX.

## The SLE4406 card model (from the emulator's `emu/cards.go`, firmware-matched)
- Image read **bit-serial, MSB-first**: `bit = image[addr>>3] >> (7-(addr&7))`. Clock advances `addr`; reset
  zeroes it.
- **Bytes 0–7 = issuer/manufacturer (immutable)** — carry the family/type/consistency fields.
- **Bytes 8–12 = the five counter stages (the debitable value)** — debit = programming counter bits (long
  clock pulse while reset high; carries into the next stage). Only 8–12 are writable.

## Acceptance rules (card-acceptance.md / sle4406-card-driver.md / HARDWARE.md)
`DispatchCardFamilyDescriptor` (bank_3c:7950) switches on the record's **family byte** → **family 8 =
RecognizeSle4406Card** (bank_6c:742d). Accepted iff **card-type ∈ {D3,D4,D5,D6,D7}** with a per-type
field-consistency rule (e.g. D4: `len==5`; D5/D6: `len==field9+6`; D7: `len==6 && field9==1`).
**Caveat:** the exact on-card bit offsets of len/field7/field9 are **not pinned statically** (runtime-computed
address chain) — HARDWARE.md says pin them with **a one-watchpoint trace of the card-read addresses during a
recognition pass**. The reader banks (bank_6c/6f) only *run commands* (D3–D7) and return ISO-7816 status
words; `card_read_verify_region` is only a **read-stability** check. The accept/reject *decision* sits above
the reader and may be **online to the NCC** (CARD_AUTH) — unconfirmed.

## Empirical findings (driving the provisioned emulator)
- Install acceptance tests after the NCC download: a keypad test, then **"Please insert and remove your
  card."** A **magnetic** card → **"Not an accepted card"** (readable, rejected by the list). A **smart**
  `ff`×13 → **"Cannot read card"** (no valid SLE4406 record). So a valid, readable, accepted image is needed.
- **In-service gate:** `config_image` @ `ram:970c`. After the download: sig1 `0xA5C4`@+0 ✓, sig3 `0x5A3B`@+0x90
  ✓, **sig2 `0x1F2E`@+0x18 (ram:9724) = 0x0000 ✗** (and `config_status`@ram:9853 bit 0x04 "signature bad"
  set). The completion signature sig2 is written when the **install acceptance tests finish**, not by the
  download. **Poking sig2=0x1F2E + install_mode (970c+2) = 3 did NOT force in-service** → the service state has
  further runtime gating (the acceptance tests must actually complete, or a runtime service-state var governs
  the display). Forcing in-service by memory poke is the wrong tool; the install must be completed properly.

## The card format + recognition — RESOLVED (GPM103 public format + ROM behaviour)

The prepaid card is a **Gemplus GPM103 / SLE4406-family** synchronous memory card. Its 13-byte layout is
public (Gemplus GPM103 datasheet; *Smart Card Handbook*, Rankl & Effing) and matches the emulator's model:

| Bytes | Area | Fields |
|---|---|---|
| 0–2 | manufacturer area | chip code, manufacturer code, customer code |
| 3–7 | issuer area | card-details byte, serial number (3), check byte |
| 8–12 | counter stages (5) | the debitable value, decremented stage-by-stage |

**Recognition (from the ROM):** the firmware reads the card, then **matches it against the provisioned Card
table**; the matching entry's `standard_id` field is what classifies the card as a smart card. Value is
derived from the counter stages × a per-service-code unit multiplier selected via the card's issuer
card-details and the table entry. So a card is accepted iff **there is a provisioned Card-table entry that
matches it** — which is exactly why nothing is accepted on the stock coin table set (it has no smart-card
Card-table entry). This is the "card-type check": provisioning an accepted smart-card entry.

So **"SLE4442 as a full card" = three concrete pieces:**
1. Present a valid GPM103 structure (manufacturer area + issuer card-details/serial + counter stages) — the
   mod synthesises it from the SLE4442 (or, for an emulator-only demo, the SLE4442 device answers the 0xC0
   sync reads with it).
2. Provision a **smart-card Card-table entry** that matches it (via mm_manager's smart-card table, or seed
   the Card table at `ram:ae1f`, or use a preset test table).
3. Value/debit → the SLE4442 (the apdu.c veneers, already trampolined).

## Completion roadmap (the remaining work, in order)
1. **Pin the SLE4406 record format** — the blocker. Watchpoint the card-read addresses (`ReadSle4406Byte`
   ram:0d17 / the emulator's `r.Address` reads) during a recognition pass with a *distinctive* image, and the
   parsed-record fields in RAM, to map raw card bytes 0–7 → family/type/len/field7/field9. Produces a
   **valid accepted image** (family 8, type D4, len 5), and — critically — tells us whether the install card
   test even uses the SLE4406 (0xC0) interface or the ISO-7816 (CSI/O) one.
2. **Reach full in-service** — complete the install acceptance tests with that accepted card (and find the
   runtime service-state gate that sig2 alone didn't satisfy).
3. ~~Confirm the live prepaid-call flow~~ **RESOLVED (2026-12-03, from the RE).** The value/debit veneers we
   trampolined ARE on the live prepaid-call path: `card_value_decode_times_c24b` (6f:5df5) = "units decoded
   from the 5 data cells × multiplier (`card_mult` c24b ∈ {1,5,10,25})"; `card_security_verify_compare_large`
   (6f:62af) = "plan the cell burns to take `units` off the card". **Both are called by `apdu.c` (bank_78)**
   during the card session (apdu.c:353 value, :462 debit seed, :656 availability). So a real prepaid session
   routes value/debit through exactly the stubs we repointed — the money-path trampolines are correctly placed.
   **Subtlety:** the debit veneer normally *plans* SLE4406 cell burns that the reader (`card_counter_op`
   bank_6c:73ae) then physically executes; our trampoline does the debit on the SLE4442 (UPDATE MAIN) directly,
   so the subsequent cell-burn execution must be routed to the SLE4442 or suppressed.
4. **Integrate the SLE4442 read/recognition** — trampoline the card-read/recognition so the firmware reads an
   SLE4442 (command protocol) and sees an accepted SLE4406 record synthesised from it (identity → bytes 0–7,
   balance → counter stages / value), with value/debit on the SLE4442 (done). This is the faithful ROM-mod
   form (vs. an emulator-only "present-as-SLE4406" device shim, which would also demonstrate it but isn't the
   real mod).
5. **Demonstrate** — insert the SLE4442, place a call, watch it recognised and debited.

## Harness (reproducible)
- NCC provisioning to the download: `../../millennium-emulator/python/examples/provision_ncc.py`.
- Session driver scripts (boot→install→download→acceptance experiments) were developed in the scratchpad;
  fold the stable ones into `millennium-emulator/python/examples/` as the work proceeds.

## Build progress (2026-12-03, autonomous)

Standing up a live card recognition in the emulator (mm_manager + emulator server):

- **The default table set already provisions smart-card acceptance.** `tables/default/mm_table_86.bin`
  (Card table, 0x86 = table 134) carries SMART_CARD entries (`standard_id` 0x0A) — one at PAN **902600**, one
  range **900400–999999**; `tables/default/mm_table_5d.bin` (Smart Card Params) gives the unit multiplier (5)
  and per-service-code max-units. So no custom provisioning is needed — provision as a **card terminal**
  (`mm_manager -t tables/card_only`), not coin.
- **Recognition = PAN match:** the card's serial (GPM103 issuer bytes 4–6) forms a 3-byte big-endian value
  matched against the entry's `pan_low..pan_high`; the matched entry's `standard_id` classifies it. So a GPM103
  card with serial `90 26 00` matches the 902600 entry.
- **In-service gate (RE: status.c / config.c):** `config_image`@`ram:970c`; the install signature
  `sig2`@`ram:9724` must == `0x1F2E`, written on **install completion** (not by the NCC download — sig1/sig3
  are, sig2 is not). `term_cond`@`ram:9856` must reach TC_OK (0x04) = sig2 valid AND healthy hardware inputs
  (cover closed, cashbox present, no faults in `fault_word_a/b`@`9850/9852`). Pre-install it reads
  `term_cond=0x40` (FAULT), `config_status`@`9853` bit 0x04 (sig bad).
- **The install card-reader diagnostic** (`craft_if_test_card_reader`) tests both readers and requires a
  **valid, accepted** card read to complete (which sets sig2). Empirically: a magnetic card reads and reaches
  acceptance → "Not an accepted card" (its PAN isn't in the table); a smart GPM103 card **reads** (reads
  counter climbs, "Please remove your card") but on removal re-prompts — it isn't accepted, i.e. the synthezised
  GPM103 bytes aren't yet structurally valid (manufacturer area / check byte). A GPM103 with serial `902600`
  and valid structure should be accepted (PAN matches) → diagnostic passes → sig2 set → in-service.
- **Remaining:** finish a structurally-valid GPM103 image (valid manufacturer/check byte so the read
  validates), get it accepted in the diagnostic (→ in-service), then drive a card call (recognition → apdu.c
  session → value/debit → SLE4442). The GPM103 read-validation detail is the current pin.
- Harness: `millennium-emulator/python/examples/provision_ncc.py` + session scripts.

## Build progress 2 (2026-12-03): the native read doesn't complete; the mod trampolines it

Driving a GPM103 card at the emulator's install card-reader diagnostic: the emulator holds the correct card
image, but the firmware clocks only ~36 bits and **never stores the card** anywhere in RAM (searched physical
SRAM 0xB8000–0xC8000 and the logical bank area) — the native synchronous GPM103 read is not completing.

**Reframing (important):** this is fine — the faithful SLE4442 mod does **not** use the firmware's native
sync read. It **trampolines the card-read/recognition to the SLE4442 driver** (command protocol, proven in
`TestSLE4442InROM`), which reads the real SLE4442 and synthesises the `gemplus_card_data` the recognition
expects — exactly the technique already proven for value/debit. So the native read not completing is moot; the
mod replaces it.

**The remaining recognition build (needs Ghidra):**
1. Locate in the NKA1X02 ROM: the card-read hook, the `gemplus_card_data` buffer, and the recognition entry
   (`scard_use_card_table` / `appl_validate_smart_card` equivalents) — these are **not labelled** in the
   current RE, and **Ghidra was not running** (`:8089` 404) this session, so this is blocked on bringing
   Ghidra up with the NKA1X02 program loaded.
2. Trampoline the card-read to the SLE4442 driver → synthesise a GPM103 structure (serial→PAN **902600**, a
   valid service code, counter units, and a **DES authenticity check byte** = `scard_des_encrypt`(provisioned
   0x5D key, 7 card bytes + 0xFF) per `card_type_scard_des_check` bank_33:5932 — computable from the source +
   the provisioned key).
3. Enable the terminal smart-card facility, then recognition → `apdu.c` → value/debit → SLE4442 (placed).

This is a focused multi-session build. The money path (value/debit → SLE4442) is already proven; the hard
remaining piece is the recognition-read trampoline, which needs Ghidra to locate the NKA1X02 targets.

## Recognition mapped (2026-12-03, via Ghidra) — `card_type_match_lookup` (bank_33:57ac)

The smart-card acceptance decision is `card_type_match_lookup(card_record_ptr, card_number_ptr)`:
1. Builds a 3-byte big-endian card number from `card_number_ptr`, loops the 32 Card-table entries
   (`ram:ae1f`, 0x24-byte stride), and does a **u32 PAN-range match** (`pan_low`@+0 .. `pan_high`@+3,
   `rt_lcmp_u32`).
2. On a PAN match it runs three sub-checks on the card record — **all must return non-zero** to accept:
   - `card_type_scard_des_check` (bank_33:5932): for the entry's 6 service-code bytes (@+0xB, `ae2a`), where
     a byte != 0x0F and its high nibble == card byte 3's high nibble, compute `scard_des_encrypt(key[byte&0xF],
     7 card bytes+0xFF)` and require it to equal **card byte 7** (the check byte). **DES authenticity — cannot
     be skipped** (returns 0 if nothing matches). Keys = provisioned 0x5D table @`ram:ad3b` (XOR-unmasked via
     0x31F8).
   - `card_type_match_nibble_table` (bank_33:59e9): matches card byte 3's low nibble against the entry's
     nibble/service-code table (@+0x11, `ae30`); on match sets the **unit multiplier `DAT_ram_c24b`** and the
     **value `_DAT_ram_8803`** (this is the value/multiplier source the value veneer later uses).
   - `card_type_prefix_match_1f` (bank_33:5bd8): matches card byte 1 against the entry's prefix (@+0x19,
     `ae38`, 0x1F mask); polarity controlled by entry byte 7 (`ae26`) bit 1.
3. Accept → returns 1.

**Consequence:** a valid SLE4442 card must carry serial→PAN in a provisioned entry's range (902600), a card
byte 3 whose nibbles select a service code in that entry, a card byte 1 matching the prefix, and **a card
byte 7 = the DES check value** computed with the provisioned key. So SLE4442 cards are genuinely
DES-authenticated; the card-issuer computes byte 7 at provisioning. In-ROM proof plan: seed a Card-table entry
+ a card record (with a computed DES byte 7), call `card_type_match_lookup`, assert it returns 1 (accepted) —
then value/debit (already proven) complete the full-card path.

## RECOGNITION DEMONSTRATED — ACCEPTED in-ROM (2026-12-03)

The firmware's real recognition function **`card_type_match_lookup` ACCEPTS the SLE4442** in the emulator
(`TestSLE4442InROM`, stage 12). The cave seeds a Card-table entry (ae1f entry 0: PAN 902600, standard_id
SMART_CARD, one service code, a permissive prefix) + a GPM103 record synthesised from the SLE4442's identity
(serial 902600), then:
1. computes the **DES authenticity byte** itself — a cave veneer calls `scard_des_encrypt(key_idx, &card[0])`
   and plants the result at card[7] (so the card carries a valid check byte for the seeded 0x5D key);
2. verifies each sub-check in isolation (cave veneers): `card_type_scard_des_check`,
   `card_type_match_nibble_table`, `card_type_prefix_match_1f` — **all return 1**;
3. calls `card_type_match_lookup` via its resident veneer 0x3A42 → **returns 0x01 (ACCEPT)**.

**So the complete full-card path is proven in-ROM via the firmware's own functions: recognition + value +
debit all drive the SLE4442.** Two ABI findings made it work: (a) banked bank_33 functions must be reached
through a veneer (`call __bank_call` directly from the cave with pushed params corrupts __bank_call's SP+8
return slot); card_type_match_lookup has a resident veneer (0x3A42), the others got cave veneers. (b) The DES
check can't be skipped, but the cave computes the expected byte with the firmware's own DES, so no
reimplementation.

### Remaining (beyond this proof)
- **Live-call integration:** drive recognition→value→debit in one natural firmware card-session flow during an
  actual call (needs in-service + a read path feeding `gemplus_card_data` from the SLE4442), vs. the current
  function-level proof that seeds the record.
- **Production read-trampoline:** on real hardware the mod must populate the card record from the SLE4442
  (read via the driver) rather than seeding it, and own the 0x5D DES key to mint accepted cards.

## The full card-session flow (RE, 2026-12-03) + production read-trampoline design

The firmware reaches recognition like this:
`[card session] -> card_record_build_to_956e(raw_card_ptr)` (bank_6f:606a) which
`card_record_build_bcd_9x(raw, 0x956e)` (bank_6f:5e1e) — BUILDS a BCD card record at **ram:0x956e**
(record[0]=0x90, the rest BCD-packed from the raw read; record[9] |= 0x0E terminator) — then calls
`card_type_match_lookup(record@0x956e, raw_serial)` via the resident veneer **0x3A42**.

So in the live firmware the recognition record is **BCD-built at 0x956e**, not the raw 13-byte GPM103 image.
`card_type_match_lookup`'s sub-checks read record[1]/[3]/[7]/[8] of that 0x956e record. Our function-level
proof seeds those bytes directly (valid — it proves recognition accepts a record with those bytes); the live
path builds them from the card read.

**Implication for a real/live card (and the issuer):** the DES sub-check compares record[7] to
`scard_des_encrypt(key, record[0..6]+0xFF)`, and record[7] is BCD-built from the raw card data — so a genuine
accepted card must carry raw data whose BCD-built record is **DES-self-consistent** (record[7] equals the DES
over record[0..6]). The card-issuer must therefore build the card, run the deployment's DES, and encode the
result so the firmware's BCD build reproduces it. (Added to the SLE4406_Emulate issuer handoff.)

**Production read-trampoline design:** repoint the veneer that the card session uses to call
`card_record_build_to_956e` to a cave stub that, when an SLE4442 is present, builds the 0x956e record (and the
serial) from the SLE4442 read (via the driver) instead of the native SLE4406 read, then tail-calls the
original recognition. Full *live* validation then also needs the terminal in service (the install card-reader
test accepts a card via this same recognition, so a correctly-provisioned card should now pass it).

### Status
- DONE: recognition + value + debit proven in-ROM at the function level (the card logic works on the SLE4442).
- REMAINING (deeper): the production read-trampoline + the issuer's DES-self-consistent BCD card + in-service
  for a live card-paid call. These are a multi-step integration, not a single increment.

## UPDATE (2026-12-03): recognition identity now READ FROM the SLE4442 + the production hook triad

Stage 12 no longer hard-codes the serial — it **reads it off the real SLE4442** (main[20..22], the
issuer-provisioned identity) via `sle4442_read_main` and builds the recognition record from that, then
`card_type_match_lookup` ACCEPTS (commits mods 636029d / emu 578b103). So the recognition identity is sourced
from the card itself — the production read path (the mod synthesises the GPM103 record from what it reads off
the SLE4442), not a seed.

**The three production hook points are all now identified and of one kind — resident veneers we repoint to a
cave stub (`db` descriptor bytes → cave addr, bank 0x79):**

| Veneer | Descriptor | Firmware target (bank_6f) | Role | Status |
|---|---|---|---|---|
| 0x33E8 | 0x33EB | `card_value_decode_times_c24b` (5df5) | read card value | **repointed + proven** |
| 0x3412 | 0x3415 | `card_security_verify_compare_large` (62af) | debit | **repointed + proven** |
| 0x33F4 | 0x33F7 | `card_record_build_to_956e` (606a) | build record @0x956e + recognise | **repointed + proven (function level)** |

Repointing 0x33F7 is the production read-trampoline: when an SLE4442 is present the cave stub builds the 0x956e
record (and serial) from the SLE4442 read and tail-calls recognition; otherwise it far-calls the original. The
value/debit repoints already prove this veneer-repoint mechanism works end-to-end. Full *live* validation
(the card session invoking 0x33F4 during a real call) additionally needs the terminal in service.

## UPDATE (2026-12-03): the production read-trampoline hook (0x33F7) is PROVEN (function level)

`TestSLE4442InROM` now repoints `card_record_build_to_956e`'s veneer (descriptor @0x33F7) to a cave stub (RB)
and invokes it **through the production veneer 0x33F4** — the same entry the firmware's card session uses. RB
builds the recognition record at the real firmware location **ram:0x956e** and far-calls
`card_type_match_lookup` (0x3A42); it runs (0xE052=0xB2) and ACCEPTS (0xE053=0x01), no derail. The nested
veneer dispatch (0x33F4 → `__bank_call` → cave → 0x3A42) works. Commits mods 309dbb1 / emu 5915e98.

So **all three firmware veneers are repointed and proven to drive the SLE4442** (value, debit,
record-build/recognition). What remains for a *live* demo is only the invocation context: the terminal in
service so its own card session calls 0x33F4 during a real card-paid call (the install-gauntlet effort), plus
RB's non-SLE fall-through (far-call the original when no SLE4442 is present) for production coexistence.
