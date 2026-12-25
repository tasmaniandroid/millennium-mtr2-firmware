# SLE4442 live card-paid call — scope & milestone

**Status:** the SLE4442 **money path** (value + debit) is integrated and validated in-ROM. A full **live
card-paid call** (card recognised → call rated → card debited, end-to-end) is a larger milestone that this
doc scopes. Not yet done.

## What's already proven (in-ROM, `TestSLE4442InROM`)
- The SC180-compiled driver + prepaid adapter drive an inserted SLE4442 (reset/ATR, read/update main, PSC
  verify, units balance at `main[4..5]`).
- The firmware's **own resident value/debit veneers** (`0x33E8` → `card_value_decode_times_c24b`; `0x3412` →
  `card_security_verify_compare_large`, both bank_6f) are repointed (3-byte descriptor patches) to cave
  trampolines, so **the firmware's value path reports the SLE4442 balance and its debit path debits the
  SLE4442**. This is the hard part — it proves the phone can take payment from an SLE4442.

## Why the live call is a separate, larger milestone
A card-paid call has two firmware phases; we've done phase 2, not phase 1:

1. **Recognition / card session (phase 1 — not done).** Before payment, the firmware runs a card session on
   the synchronous-memory-card (SLE4406/GPM103) path: `ReadSle4406Byte` (`ram:0d17`, bit-bangs data on
   `IN0 0xc0` bit 1, MSB-first) → `ReadSle4406CardBytes` → `card_read_verify_region` (a **read-stability**
   check: retry budget, fail→`0x9525`, ok→`0x9000`) → card commands D3–D7 (`card_counter_op`, bank_6c) →
   **online authorization to the NCC**.
2. **Payment (phase 2 — done).** The value/debit veneers, now trampolined to the SLE4442.

**Key finding (from the card-driver RE):** the accept/recognition decision is **not** a local card-type gate
we can trampoline to "accept" — and, crucially, **recognition only runs once the phone is NCC-provisioned and
in the customer card flow.** There is **no in-ROM shortcut**: the firmware won't enter the card-read path at
all until it's in service and a card call is under way. So a live call inherently needs the NCC stand-up.

## The three pieces a live call needs
1. **NCC provisioning (mm_manager) — PROVEN (2026-12-03).** The full NCC loop stands up: the emulated
   terminal boots, runs the craft install, dials the NCC, connects to `mm_manager` over TCP, and completes a
   **full provisioning table download** (~155 tables, ~30 KB; the clock is set from the time-sync table).
   Reproducible via `millennium-emulator/python/examples/provision_ncc.py`; full recipe + the key finding
   (run the emulator **continuously at 64× realtime** during the download so the ACK protocol stays in sync
   with mm_manager's wall-clock timeouts, and supply modem carrier via `phone.answer(...)`) in
   `millennium-emulator/NCC_BRINGUP.md`. Reaching full **in-service** then needs the post-download acceptance
   tests — a keypad test and a **card insert/remove that must present an *accepted* card** (recognition runs
   against the provisioned Card table; a default magnetic card gives "Not an accepted card"). That card-
   acceptance stage is exactly where the SLE4442 card-type checks (below) plug in.
2. **SLE4442 card-read path.** The firmware's phase-1 reads use the SLE4406 bit-bang protocol, which our
   command-protocol SLE4442 device does not answer. Two options:
   - **(a) Present-as-SLE4406:** have the emulator's SLE4442 device also answer `ReadSle4406Byte`-style reads
     with a valid SLE4406-shaped record (identity/credit), so `card_read_verify_region` is satisfied; or
   - **(b) Trampoline the read primitives:** repoint `ReadSle4406Byte` / `ReadSle4406CardBytes` /
     `card_counter_op` to our SLE4442 driver, returning SLE4406-shaped data from the card.
   (a) is less invasive to the ROM and is probably the right first cut for a demo.
3. **Value/debit** — done.

### TODO (tracked future task): build the SLE4442 card-type checks
Distinct from the read-path *transport* above (piece 2 = "read the card's bytes"), the firmware's
**card-type / acceptance checks** decide whether an inserted card is a *valid, accepted type* at all. Per
`analysis/card-acceptance.md` this isn't a simple local card-type gate — acceptance is largely **NCC-gated**
(online authorization), keyed off the **Card table (NCC table 0x86 @`ram:ae1f`)** and, for async cards, the
**Smart Card Parameters (NCC table 0x5D)**. So "building the card-type checks" for the SLE4442 means:
- adding/provisioning an **accepted card-type entry** for the SLE4442 (NCC Card-table `0x86` side, and any
  local type-consistency logic the sync path applies before the online auth), and
- making sure the recognition path treats the SLE4442 as that accepted type end-to-end.

**Not needed for the value/debit integration already proven; required for a *clean* live call** (as opposed to
the present-as-SLE4406 shortcut in piece 2a). Captured now at the user's request even though it will likely be
built later, after the NCC loop (piece 1) is standing.

## Suggested order when this is taken up
1. Stand up `mm_manager` + the emulator server and get a **coin** or **plain** call to complete end-to-end
   first (proves the NCC + server + Python-driven call loop works, no card complications).
2. Add the SLE4442 card-read path (option **a** first), insert the SLE4442, and drive a **card** call; the
   already-trampolined value/debit veneers then debit the card at the end of the session.
3. Validate the whole loop, then fold the recognition read-path change into the design here.

## References (clean-room, public-ROM-derived)
- the `card-acceptance` analysis note — the three card transports + what each variant accepts.
- the `sle4406-card-driver` analysis note — the synchronous read/verify framework + primitives.
- the `ncc-provisioning` analysis note — the provisioning route (mm_manager).
- `../../millennium-emulator/PERIPHERALS.md` (card + NCC), `AGENT_API.md` (the scripting API).
