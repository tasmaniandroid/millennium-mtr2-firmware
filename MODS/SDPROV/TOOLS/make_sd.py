#!/usr/bin/env python3
"""make_sd.py — build or validate a MILLENNI.CFG SD-provisioning image for the
Millennium SD-provisioning mod.

The firmware's code-cave reads a FAT SD card, loads the 156-byte file MILLENNI.CFG
from the root, validates its three in-service signatures, and (if different) copies
it into config_image and persists it to EEPROM — provisioning the terminal with no
NCC dial-back. See ../VALIDATION.md and ../DESIGN.md.

This tool wraps a 156-byte config image (dumped from a provisioned unit, or built to
spec) into a FAT16 disk image the firmware reads. The FAT geometry matches the
emulator-validated test image (512 B/sec, 1 sec/clus, 2 FATs, 240 root entries;
MILLENNI.CFG at cluster 2 / data sector 40).

Usage:
    make_sd.py build  CONFIG.bin [-o millenni.img] [--size-mb 2] [--stamp-sigs]
    make_sd.py check  CONFIG.bin | IMAGE.img

No third-party dependencies. The config CONTENT (provisioning tables) is yours to
supply; this only frames and signature-checks it.
"""
import argparse
import struct
import sys

CFG_LEN = 0x9C  # 156 bytes — the real config_image size @ RAM 0x970C

# (offset, little-endian 16-bit value, human name) — the three in-service signatures.
SIGS = [
    (0x00, 0xA5C4, "magic (first_validity_flag)"),
    (0x18, 0x1F2E, "sig2 (terminal_installed — the in-service gate)"),
    (0x90, 0x5A3B, "sig1 (last_validity_flag = ~magic)"),
]

CFG_NAME_83 = b"MILLENNICFG"  # 8.3 packed name of MILLENNI.CFG


def w16(v):
    return struct.pack("<H", v)


def check_sigs(cfg, fix=False):
    """Return (ok, messages). If fix, stamp the signatures in place (cfg is bytearray)."""
    msgs = []
    ok = True
    for off, val, name in SIGS:
        got = cfg[off] | (cfg[off + 1] << 8)
        if got != val:
            if fix:
                cfg[off:off + 2] = w16(val)
                msgs.append(f"  stamped {name} @0x{off:02X} = 0x{val:04X} (was 0x{got:04X})")
            else:
                ok = False
                msgs.append(f"  BAD {name} @0x{off:02X}: got 0x{got:04X}, want 0x{val:04X}")
        else:
            msgs.append(f"  ok  {name} @0x{off:02X} = 0x{val:04X}")
    return ok, msgs


def build_fat16(cfg, size_mb):
    """Build a FAT16 image (bytes) with CFG as MILLENNI.CFG at the root.

    Geometry fixed to the firmware-validated layout: 512 B/sec, 1 sec/clus, 1 reserved
    sector, 2 FATs of 12 sectors, 240 root entries -> FAT@1, root@25, data@40.
    """
    BPS, SPC, RSVD, NFAT, ROOTENT, SPF = 512, 1, 1, 2, 240, 12
    total_sec = (size_mb * 1024 * 1024) // BPS
    img = bytearray(total_sec * BPS)

    # --- boot sector / BPB (sector 0) ---
    bs = img  # write into place
    bs[0:3] = bytes([0xEB, 0x3C, 0x90])
    bs[3:11] = b"MSWIN4.1"
    bs[11:13] = w16(BPS)
    bs[13] = SPC
    bs[14:16] = w16(RSVD)
    bs[16] = NFAT
    bs[17:19] = w16(ROOTENT)
    bs[19:21] = w16(total_sec if total_sec < 0x10000 else 0)
    bs[21] = 0xF8  # media
    bs[22:24] = w16(SPF)
    bs[24:26] = w16(32)   # sec/track
    bs[26:28] = w16(2)    # heads
    bs[28:32] = struct.pack("<I", 0)  # hidden
    bs[32:36] = struct.pack("<I", total_sec if total_sec >= 0x10000 else 0)
    bs[36] = 0x80         # drive num
    bs[38] = 0x29         # ext boot sig
    bs[39:43] = struct.pack("<I", 0x4D494C4C)  # volume id
    bs[43:54] = b"MILLENNIUM "
    bs[54:62] = b"FAT16   "
    bs[510:512] = bytes([0x55, 0xAA])

    root_start = RSVD + NFAT * SPF          # sector 25
    root_sectors = (ROOTENT * 32 + BPS - 1) // BPS
    data_start = root_sectors + root_start  # sector 40

    # --- FATs (cluster 0 reserved/media, cluster 1 EOF, cluster 2 = EOC single-cluster file) ---
    fat = bytearray(SPF * BPS)
    fat[0:2] = bytes([0xF8, 0xFF])
    fat[2:4] = bytes([0xFF, 0xFF])
    fat[4:6] = bytes([0xFF, 0xFF])  # cluster 2 -> EOC (file is <= 1 cluster)
    for i in range(NFAT):
        off = (RSVD + i * SPF) * BPS
        img[off:off + len(fat)] = fat

    # --- root dir: one entry for MILLENNI.CFG at cluster 2 ---
    ent = bytearray(32)
    ent[0:11] = CFG_NAME_83
    ent[11] = 0x20  # archive
    ent[26:28] = w16(2)             # first cluster
    ent[28:32] = struct.pack("<I", len(cfg))
    roff = root_start * BPS
    img[roff:roff + 32] = ent

    # --- data: config at cluster 2 (data_start sector) ---
    doff = data_start * BPS
    img[doff:doff + len(cfg)] = cfg
    return bytes(img)


def read_cfg_from_image(data):
    """Pull the 156 bytes of MILLENNI.CFG out of a FAT16 image (for `check`)."""
    bps = struct.unpack("<H", data[11:13])[0]
    spc = data[13]
    rsvd = struct.unpack("<H", data[14:16])[0]
    nfat = data[16]
    rootent = struct.unpack("<H", data[17:19])[0]
    spf = struct.unpack("<H", data[22:24])[0]
    root_start = rsvd + nfat * spf
    root_sectors = (rootent * 32 + bps - 1) // bps
    data_start = root_start + root_sectors
    ro = root_start * bps
    for i in range(rootent):
        e = data[ro + i * 32: ro + i * 32 + 32]
        if e[0] in (0, 0xE5):
            continue
        if bytes(e[0:11]) == CFG_NAME_83:
            clus = struct.unpack("<H", e[26:28])[0]
            size = struct.unpack("<I", e[28:32])[0]
            off = (data_start + (clus - 2) * spc) * bps
            return data[off:off + size]
    return None


def looks_like_image(data):
    return len(data) >= 512 and data[510] == 0x55 and data[511] == 0xAA


def main(argv):
    ap = argparse.ArgumentParser(description="Build/validate a MILLENNI.CFG SD-provisioning image.")
    sub = ap.add_subparsers(dest="cmd", required=True)

    b = sub.add_parser("build", help="wrap a config into a FAT16 SD image")
    b.add_argument("config", help="156-byte config image (or a table to --stamp-sigs)")
    b.add_argument("-o", "--out", default="millenni.img", help="output image path")
    b.add_argument("--size-mb", type=int, default=2, help="image size in MiB (default 2)")
    b.add_argument("--stamp-sigs", action="store_true",
                   help="write the 3 in-service signatures into the config before framing")

    c = sub.add_parser("check", help="validate a config file or an SD image")
    c.add_argument("path", help="CONFIG.bin or IMAGE.img")

    args = ap.parse_args(argv)

    if args.cmd == "build":
        cfg = bytearray(open(args.config, "rb").read())
        if len(cfg) < CFG_LEN:
            print(f"error: config is {len(cfg)} bytes, need at least {CFG_LEN}", file=sys.stderr)
            return 2
        if len(cfg) > CFG_LEN:
            print(f"note: config is {len(cfg)} bytes; using the first {CFG_LEN}", file=sys.stderr)
        cfg = cfg[:CFG_LEN]
        ok, msgs = check_sigs(cfg, fix=args.stamp_sigs)
        print("\n".join(msgs))
        if not ok and not args.stamp_sigs:
            print("error: config fails the signature gate; pass --stamp-sigs to force, "
                  "or supply a valid dump.", file=sys.stderr)
            return 1
        img = build_fat16(cfg, args.size_mb)
        open(args.out, "wb").write(img)
        print(f"wrote {args.out} ({len(img)} bytes) with MILLENNI.CFG ({CFG_LEN} B) at the root.")
        return 0

    # check
    data = open(args.path, "rb").read()
    if looks_like_image(data):
        cfg = read_cfg_from_image(data)
        if cfg is None:
            print("error: no MILLENNI.CFG found in the image root.", file=sys.stderr)
            return 1
        print(f"found MILLENNI.CFG ({len(cfg)} bytes) in image.")
    else:
        cfg = data[:CFG_LEN]
        print(f"treating {args.path} as a raw {len(data)}-byte config.")
    if len(cfg) < CFG_LEN:
        print(f"error: config is {len(cfg)} bytes, need {CFG_LEN}", file=sys.stderr)
        return 1
    ok, msgs = check_sigs(bytearray(cfg), fix=False)
    print("\n".join(msgs))
    print("VALID — would provision the terminal in service." if ok
          else "INVALID — firmware would reject this (stays out of service).")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
