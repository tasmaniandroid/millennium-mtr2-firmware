# SLE4442 — native-tree integration (mods-2.11)

The earlier work in this folder proved the SLE4442 money path and recognition against the firmware's own
routines as a ROM patch: a code cave reached by repointing three resident far-call veneers. On the
mods-2.11 branch the same mod is expressed as source in the tree, behind the build switch `MODS=SLE4442`
(see MODS.TXT). This file is the record of that form.

## Modules and hooks

| Piece | Where | Form |
|---|---|---|
| transport | `MODULES\SLE4442.C`, `INCLUDE\SLE4442.H` | new module; reset/ATR, READ MAIN, READ SECURITY, PSC verify, UPDATE MAIN with read-back; reuses the resident clock primitives of `RESIDENT\SLE4406.ASM` and the three card-port shadows |
| hooks | `MODULES\SLEHOOK.C`, `INCLUDE\SLEHOOK.H` | new module; each hook answers for an SLE4442 and falls through to the original routine otherwise |
| read region | `CRDBITS.C card_read_verify_region`, `CARDIO.C card_read_verify` | `#ifdef MODS_SLE4442` probe at entry: when an SLE4442 answers, the region comes from its main memory and the routine returns SW_OK; else the native SLE4406 read runs unchanged |
| value | `APDTPL.C` calls of `card_value_decode_times` | routed by name to `sle_card_value` (balance at main[16..17]) |
| debit | `APDTPL.C` call of `card_sec_verify_cmp_large` | routed by name to `sle_card_debit` (PSC-gated write of the reduced balance) |
| RAM | `RAMCELLS.C` pad at 0x95c4 | `sle_card_active` (95c4), `sle_card_atr[4]` (95c5); the pad shrinks by 5, no other cell moves |

The ROM-patch form's three veneer repoints (0x33E8 value, 0x3412 debit, 0x33F4 record build) map onto
these as follows: value and debit are the same two functions, now reached by name from their caller
instead of by a patched descriptor; the record-build repoint is no longer needed, because the region
read delivers the card record to the session the way the native reader would, so recognition
(`CRDBCD.C card_rec_build_match_type` → `CRDTYPE.C card_type_match_lookup`) runs unchanged on it.

## Card layout (main memory)

| Bytes | Content |
|---|---|
| 0..12 | the 13-byte card record exactly as the terminal's native reader would read it from a prepaid card; the issuer mints it so the BCD-built record passes the DES check with the deployment's key (see CARD_TYPE_CHECKS.md) |
| 16..17 | units balance, u16 little-endian; value reads it, debit reduces it |
| others | unused by the mod |

PSC: the factory code (FF FF FF) is three defines in SLEHOOK.C for now; a deployment sets its own and the
issuer writes the same to the cards.

## Placement

The two new modules are listed in FW.LNK at the end of window 57 (whole-file `#ifdef MODS_SLE4442`, so they are empty objects on a reference build) (the
largest free tail, 10,662 B in the reference image). The hooked callers are in windows 6c, 6f and 78, so
they reach the hooks through new far-call stubs; the hooks call the CRDBCD.C originals in 6f through the
stubs that already exist. Nothing existing moves.

## Gate record

Branch at the commit that introduces the switch (on top of the 2.11 release commit b3b10481), both images
built headless under DOSBox-X with the 1.60d kit:

| Build | Result |
|---|---|
| reference (MODS unset) | FW.BIN byte-identical to the ROM (sha256 a0b88b3e…); the two mod modules compile to nothing |
| MODS=SLE4442 | PASS: 0 collateral bytes; feature 1,467 B (SLE4442 1,112 + SLEHOOK 355); far-call table 991 → 998 stubs, 4,028 renumbered stub words; 126 relocation operands (modules behind the two grown readers moved inside windows 6c and 6f); 110 touched bytes = the two 52-byte hook insertions in CRDBITS.C and CARDIO.C plus the three redirected call operands in APDTPL.C; RAM segment extents unchanged (no existing cell moved); window 57 code end 0x5c15, 9,195 B still free |

Behaviour is not yet exercised (see the open items).

## Open on this branch

1. **Counter-stage operations after a debit.** The session's later SLE4406 stage operations
   (`CRDBITS.C card_counter_op`, the D5/D6/D7 ops) still run against the slot; with an SLE4442 the debit
   has already happened on the card, so they must become no-ops. Needs the emulator trace to see which
   status the session expects from them before guarding.
2. **Power-up probe.** `CRDATR.C card_power_probe_clear_c2_bit3` reads one byte after the SLE4406 reset
   sequence and takes anything but 00/FF as a card; an SLE4442 should pass this as is. Confirm on hardware.
3. **Emulator.** The emulator's SLE4442 device answers the command protocol; the in-tree form has to be
   run through the install card test and a card call there before hardware.
4. **Issuer tool.** Minting cards for this layout (record bytes 0..12 with the DES check byte, balance at
   16..17, PSC) is a host-side tool; the earlier `make_sd.py` spirit applies.

## Gate record -- rebased onto fw-2.11-nka1x02-r2 (harmonized 2.11 tree)

The branch was rebased onto the harmonized 2.11 tag (lineage step: module names and boundaries aligned with 2.12,
symbolic task ids, named RAM cells, prototype declarations). Conflicts resolved: BUILD.BAT regenerated as the r2
script with the CF switch; APDTPL.C hook block placed before the r2 include list; the card I/O shadow is now
port_c0_shadow (the lineage name: port C0 bits 0-2 select the flash sector, bits above are the card lines).
The hooks sit in card_read_verify (CRDBITS.C, formerly card_read_verify_region) and card_read_verify_b6f (CARDIO.C).

Reference build (MODS unset): FW.BIN byte-identical to FW_2.11_NKA1X02; SLINK "No errors. 112 warnings" (the r2 baseline).
SLE4442 build (SET MODS=SLE4442): classifier PASS, 0 collateral bytes (resident 0, stub table region 0, windows 0);
feature 1467 B (SLE4442 1112 + SLEHOOK 355), renumber 4028, relocate 126, touched 110; stubs 991 -> 998 (+7);
window 57 code-end 5c15, free 9195; RAM: 8 segments, 0 changed extent, 0 new, 0 gone. Same figures as before the rebase.
