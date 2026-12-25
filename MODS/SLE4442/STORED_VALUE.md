# Future feature option: coin-topped stored-value cash card (SLE4442)

**Status:** future option — design sketch, not scheduled. Builds on the SLE4442 transport driver
(`src/sle4442.c`, first attempt done), a non-byte-exact dev build, and an emulator sync-card device.

**The pitch.** A reusable **stored-value "cash card"** the payphone **tops up by accepting coins** and
**debits per call**. It is self-contained: the value is backed by real coins in the cashbox, so there is
**no online backend, no credit-card/PIN/ORCA leg, and no dependency on the defunct MONDEX
infrastructure**. It gets you the end result MONDEX promised — a card you load and spend at the phone —
using only hardware the Millennium already has.

**Boundaries.** New feature, not clean-room reconstruction. Derived only from the **public ROM** (the
coin path, card-auth, and UI pieces we reuse are carved + verified off the image) plus public specs
(Infineon SLE4442). Lives on the mods-2.11 branch.

**Application model (decided 2026-12-03): mimic the original prepaid phone card.** The card presents to
the phone like the Millennium's original **SLE4406 prepaid card** — a **units/credit** card the terminal
rates and debits per call through the *existing* prepaid-card accept + debit path (`card_counter_op`,
bank_6c:73ae; recognize/accept via the bank_6c endpoint-8 handler), not a novel balance scheme. The
SLE4442 simply carries the units in PSC-protected memory; **coin top-off adds units**; everything the
phone does to rate and debit a call against a prepaid card is reused unchanged. So the call-handling and
the user experience are identical to the card the phone was built for — the SLE4442 is a modern,
*reloadable* stand-in for the (obsolete, non-reloadable) SLE4406. Where this doc says "balance," read it
as prepaid **units** in the SLE4406 sense; the coin→units conversion uses the same coin-value table
(0x32) the phone already rates calls against, so a dropped quarter buys the same call-time it always did.

---

## 1. Why coin top-off is the right model

The payphone is **already a validated coin-collection machine**, and that is exactly the hard part of a
stored-value system solved for free:

- **[FACT]** Landis & Gyr coin validator (`drivers/coin.c`; reply set A=all-well, C=hw-fault, D=escrow-fault,
  I=jam, J=entry-fraud, plus per-coin denomination chars — see `analysis/hardware-ports.md`).
- **[FACT]** Denominations/values are provisioned, not hard-coded: NCC **table 0x32 `TBL_COIN_VALIDATION`**.
- **[FACT]** A coin-collection call state already exists: `CS_COIN_COLLECT` (0x04) with `coin_accept`
  (`far_b39_682a`, bank_39:682a) and the escrow → collect(-to-cashbox) / return path, cashbox accounting
  (alarms 27–30), and CDR logging.

So "load value onto a card" reduces to: **run the existing coin-collect loop, and instead of applying the
collected total to a call, apply it to the card balance.** The coins are the value — no trust model to
invent, no settlement network to talk to.

## 2. The card (SLE4442)

256-byte protected-memory card, used so the **phone owns the balance** (unlike MONDEX, whose value/crypto
lived on the card + a backend that no longer exist):

- **Protection memory (first 32 bytes, lockable read-only at issuance):** card identity — `magic`,
  `version`, `currency`, `serial`, and the **DES authenticity check value**. Locked, so it cannot be
  altered after issuance.
- **Main memory (PSC-gated writes):** the mutable `balance` (units). Writes require the PSC
  (`sle4442_verify_psc`), so a casual read/clone of the memory cannot forge a balance without the passcode.

**Canonical main-memory map** (the card-issuer provisions this; see
`../../SLE4406_Emulate/handovers/sle4442-millennium-card-issuer.md`):

| Offset | Field | Locked? |
|---|---|---|
| 0–1 | magic `4D 43` ("MC") | yes |
| 2–3 | serial / card ID (matches the CARD-table PAN range for recognition) | yes |
| **4–5** | **balance — units, u16 LE** (what the trampolines read/debit) | **no — rewritable** |
| 6 | flags / currency | yes |
| 7 | name length (0..24) | yes |
| 8–31 | **NAME** (ASCII) — for a "Hello &lt;NAME&gt;" greeting | yes |
| 32–255 | spare (optional DES-auth check value, txn log, CDR mirror) | no |

Only the balance (4–5) is left unlocked; identity + name are locked in protection memory at issuance. The
phone showing **"Hello &lt;NAME&gt;"** + the balance on the VFD is a future UX item (reads name-length @7 then
the name @8); the card-issuer (handoff) just writes the name at issuance.
- **Anti-clone gate:** the ROM's **smart-card DES authenticity check** (`card_type_scard_des_check` / craft
  op 728, fully traced in `analysis/mondex-smartcard.md`) verifies the card's identity bytes against a DES
  check with **keys you provision yourself** (the keys are NCC-provisioned, *not* baked into the ROM — so
  for a private deployment you set your own). This is what makes a bare memory card trustworthy enough to
  hold value.

## 3. Top-off flow (coin collection)

1. **Enter top-off** — a menu item ("Add value to card") or auto-prompt on inserting a card at idle.
2. **Insert + authenticate the card** — reset/ATR, DES authenticity check, `sle4442_verify_psc`. Abort to a
   clean "card not accepted" if any step fails.
3. **Read current balance** — `sle4442_read_main` of the balance field; show `Card Balance: $X.XX` (reuse
   the MONDEX `0xA7 "Card Balance:"` / `0x10F` prompts).
4. **Accept coins** — run the existing `CS_COIN_COLLECT` loop: each validated coin lands in **escrow**;
   accumulate a running `deposited` total from table 0x32; update the VFD live (`Inserted: $Y.YY`).
5. **Confirm** — caller presses OK / goes on-hook. Nothing is committed yet.
6. **COLLECT, then credit (ordering is load-bearing):**
   a. **Collect** the escrowed coins to the **cashbox** (value captured; coins can no longer be returned).
   b. *Only then* write `balance += deposited` back to the card (`sle4442_update_main`, PSC already
      verified), bump `txn_counter`, refresh the checksum, read-back-verify.
   c. Log a top-off CDR record and show `New Card Balance: $Z.ZZ` (prompt `0x12B`).
7. **Failure handling:** if the card write fails *after* collection, the money is already in the cashbox —
   log a reconciliation event (cashbox credit with no card credit) so it can be refunded/credited manually;
   never silently lose it. If the caller abandons before confirm, **return** the escrow as normal.

**Anti-fraud invariant:** credit the card **after** the coins are irreversibly collected, never against
escrowed/returnable coins. This closes the "load the card, then coin-return the same coins" attack.

## 3a. Units/debit integration — reuse the firmware's prepaid-card path

The firmware already carries a **local prepaid-card value/debit model** (clean-room traced, bank_6f/bank_6c),
so the mod reuses the rating and metering and only swaps the card *storage*:

- **Rating:** the per-call charge comes from the NCC rate table (0x49) via the call state machine's rate
  events (`CS_COIN_COLLECT` → `call_coin_event`); "the actual money (coin accumulation vs card debit) is done
  by downstream banks" (`call/state.c`). So rating is shared between coin and card.
- **Card value model (bank_6f):** `card_unit_weight[5]` = {512,128,32,8,1} and the `c24b` multiplier
  {1,5,10,25} (`card_value_decode_units` @5cde/5df5) turn stored cells into **units**;
  `card_security_verify_compare_large` (62af) plans a debit of N units; `card_counter_op` (bank_6c:73ae)
  applies it. CDR already distinguishes card payment (`cdr_pay_type_is_card`).

**Key design decision — behavioural mimicry, not the 5-cell burn.** The SLE4406 stores units as *burn-only
counter cells* (monotonic down) — which is exactly *why it can't be reloaded*. The SLE4442 is a read/write
card, so we store a plain rewritable **units balance** and reuse the firmware's *rating* (units ↔ call-time,
the weight/multiplier concepts), **not** the burn storage. Same units/credit behaviour and UX as the card the
phone was built for; reloadable because the storage is rewritable. (So we deliberately do **not** route card
writes through `card_counter_op`, which bit-bangs the SLE4406 counter protocol the SLE4442 doesn't speak.)

**The adapter (new mod code, dropped in by code-cave trampolines — the proven SD/SLE4442 pattern):**
1. **Recognise / accept.** On card insert: SLE4442 reset/ATR + the DES authenticity gate (op 728, your keys)
   → accept as a prepaid card; `sle4442_verify_psc` once to authorise writes for the session.
2. **Read balance → credit.** `sle4442_read_main` the units field; present it to the call logic as the same
   "running credit" the coin path feeds, so the acceptance/metering is unchanged.
3. **Debit per call.** On each rate event, convert the charge to units (the shared rate/multiplier) and write
   the decremented balance with `sle4442_update_main` (PSC already verified) — mirroring `CS_COIN_COLLECT`'s
   metering cadence. Read-back-verify each write.
4. **Insufficient funds → stock fallback.** When the balance can't cover the next increment, fall through to
   the stock behaviour (prompt for coins / terminate). Additive: never strands a call the card can't fund.
5. **Top-off** (see §3) adds units via the same coin-value table (0x32) + rating.

**Hook points — PINNED (code-cave trampolines).** The firmware's card payment runs as an APDU session
(`src/card/apdu.c`) that reaches two bank_6f primitives; these are the exact interface the mod intercepts,
gated on an "is-SLE4442" flag set by the recognise hook:
- **Read value:** `card_value_decode_times_c24b(ctx)` (bank_6f:5df5), surfaced as `rec->value` in
  `apdu_resp_status_build`. Hook → return the SLE4442 balance (`sle4442_read_main`) instead of decoding the
  SLE4406 cells.
- **Debit:** `card_security_verify_compare_large(ctx, units)` (bank_6f:62af), invoked from
  `apdu_session_proc_a` with the amount to take off the card. Hook → decrement the balance by `units` via
  `sle4442_update_main` (PSC verified at accept) instead of planning an SLE4406 cell burn.
- **Recognise/accept:** the card-type recogniser (ATR + `card_type_match_lookup` / the scard DES check) sets
  the is-SLE4442 flag and does the one-time `sle4442_verify_psc`. CDR reuses `cdr_pay_type_is_card`.

Everything else is reused unchanged — the rate table, the units/multiplier, the call state machine's metering,
the APDU session orchestration (incl. its `call_fptr_de` dispatch), and CDR; it all just gets SLE4442-backed
value and debit. **New code:** the SLE4442 I/O driver + those two trampolines.

**Still open (finer, pin when built):** the ATR discriminator the recogniser uses to tell an SLE4442 from the
SLE4406; the `ctx`↔SLE4442 mapping (whether the mod populates `apdu_sess_ctx`, or bypasses it since value and
debit are hooked directly); and session write-authorisation (verify the PSC once at accept and hold it for the
call, vs. per-write).

## 4. Debit flow (spending on calls)

Parallel to the normal coin call, drawing from the card instead of the coin slot:

1. Insert + authenticate the card (as §3.2).
2. Rate the call as usual; instead of demanding coins, **debit the card balance** (`balance -= charge`,
   PSC-gated write, read-back-verify) as charges accrue — initial charge at answer, overtime at the rating
   interval, mirroring how `CS_COIN_COLLECT` meters coins.
3. If the balance is insufficient, fall back to the stock behaviour (prompt for coins / terminate), so the
   card is additive and never strands a call it can't fund.

## 5. Accounting & integrity

- **Cashbox-backed and balanced:** a top-off is a coin-collection event — `cashbox += X` **and**
  `card += X`, so the books balance (outstanding card value is covered by captured coins). A spend is a
  call charged to the card — `card -= Y`, **no cash movement** (the value was pre-paid). The cashbox never
  disagrees with the issued card value.
- **CDR:** reuse the stored-value tagging the firmware already carries — payment type `0x8`/e-purse call
  type `0x0E`, and the **`DLOG_MT_MONDEX_DEPOSIT_REC` (0x46)** record (its body is undocumented in this ROM;
  define our own layout for a top-off/spend entry) — plus the card `serial` + `txn_counter` for per-card
  audit. **[INF]** This makes a coin-topped card fully traceable in the same logs as coin calls.

## 6. Threat model (honest)

- **Card cloning / forged balance:** a bare memory card could be copied. Mitigations: PSC-gated writes (no
  write without the passcode), and the **DES authenticity gate with your own keys** (a clone without the key
  fails the check). Good for a private/collector unit or a closed community; **not bank-grade** — a
  determined attacker with the PSC and a blank card could still make counterfeit cards, since the balance
  lives on the card with no online double-spend check.
- **Coin-return fraud:** closed by the collect-then-credit ordering (§3).
- **No cross-terminal settlement:** each card's balance is independent. Fine for a standalone phone; for a
  fleet, track `serial`+`txn_counter` in the CDR to spot anomalies (there is no real-time double-spend
  prevention without a backend — which is the line past which you are rebuilding MONDEX).

## 7. Build approach

Same path as the SD-provisioning mod (now proven end-to-end): a **code-cave + trampoline** ROM patch
hooking the card-type dispatch and the coin-collect state, compiled non-byte-exact for the dev build, linked
with `SC180.LIB`, inline `in0`/`out0`, `--defs` the firmware globals, MMU180 far-call ABI. Reused ROM
primitives (coin path, DES auth, UI) are clean-room off the image; verify byte-exact where any of it is
later folded into the regenerated tree (peer-authored for that merge, to keep its provenance clean).

## 8. Open decisions

1. **Currency / denominations / max balance / rounding** — and whether to read them from coin-validation
   table 0x32 so an NCC-provisioned unit "just works."
2. **Card issuance** — how a blank SLE4442 is initialised (set PSC, write + lock the identity/DES-check in
   protection memory, zero the balance). Likely a **craft op** on the phone and/or a PC tool (extend
   `tools/make_sd.py`'s spirit with an `issue_card` mode once we have a card reader on the bench).
2b. **DES keys** — generated per deployment; the SD-provisioning mod (`mods/sd-provisioning/`) is the natural
   carrier for the key/issuance parameters (provision them like the config image).
3. **UI** — adopt the MONDEX/LOAD prompt set (Card Balance, Enter amount, Transaction complete, New Card
   Balance, the `(xx)` error codes) as the ready-made VFD flow; decide which records to reuse vs. add.
4. **Receipt** — if the unit variant has a printer, print a top-off/spend receipt; otherwise VFD-only.
5. **Optional second top-off path** — the online `TAUTH` "swipe a funding card" LOAD flow (§5 of
   `analysis/mondex-smartcard.md`) could be added later as an *alternative* top-off for units on an NCC
   link; it needs a funding backend, so coin top-off stays the self-contained default.

## 9. Relationship to the other smart-card options

| Option | Backend? | Cards available? | Feasible now? |
|---|---|---|---|
| **Coin-topped SLE4442 (this doc)** | none | yes (SLE4442, current) | **yes** — self-contained |
| Online LOAD (swipe funding card + `TAUTH`) | funding host needed | yes | partial — building blocks exist, no backend |
| Literal MONDEX purse / card-to-card | MONDEX issuer + settlement (defunct) | no (defunct cards) | no |

Coin top-off is the one that delivers a real, working stored-value cash card with what we have.
