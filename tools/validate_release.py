#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Gas (gaskb)
"""Validate all four exact tagged release packages, identities, layouts, loader metadata, and SHA256SUMS."""
import argparse
import hashlib
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import fm1_install as I  # noqa: E402
import fm1pkg_make as M  # noqa: E402
import release_id as R  # noqa: E402

EXPECTED_REGIONS = {
    "fm1": [
        (0x93000, 352256, 0x12, 0x80, 0, bytes.fromhex("564d00ffffffffffffffffff00800000")),
        (0, 0x93000, 0x92, 0x82, 0, bytes.fromhex("5052435400ffffffffffffff434f4445")),
        (0xE9000, 0x1000, 0x92, 0x80, 0, bytes.fromhex("4254494600ffffffffffffff4155544f")),
        (0xEA000, 0x12000, 0x92, 0x81, 1, b"USR\0" + b"\xff" * 12),
    ],
    "smk37": [
        (0x9D000, 0x23000, 0x12, 0x81, 0, bytes.fromhex("564d00ffffffffffffffffff00800000")),
        (0, 0x9D000, 0x92, 0x82, 0, bytes.fromhex("5052435400ffffffffffffff434f4445")),
        (0xC0000, 0x1000, 0x92, 0x82, 0, bytes.fromhex("4254494600ffffffffffffff4155544f")),
        (0xC1000, 0x1000, 0x92, 0x81, 0, bytes.fromhex("5553525452494d00ffffffffffffffff")),
        (0xC2000, 0x29000, 0x92, 0x81, 0, bytes.fromhex("555352464c41534800ffffffffffffff")),
        (0xF4000, 0xA000, 0x92, 0x81, 1, b"USR\0" + b"\xff" * 12),
    ],
}

EXPECTED_FLASH_SIZE = {"fm1": 0x93000, "smk37": 0x9D000}


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


def validate_package(path, board, expected_product):
    errors = []
    p = Path(path)
    if not p.is_file():
        return [f"missing package: {p}"]
    raw = p.read_bytes()
    try:
        image, n = I.deinterleave(raw)
    except Exception as exc:
        return [f"{p.name}: deinterleave failed: {exc}"]

    if n != 20:
        errors.append(f"{p.name}: expected 20 interleave blocks, got {n}")
    actual_product = I.product_of(raw)
    if actual_product != expected_product:
        errors.append(f"{p.name}: identity mismatch: expected {expected_product!r}, got {actual_product!r}")
    dmg = I.package_damage(image)
    if dmg:
        errors.append(f"{p.name}: package CRC/structure damage: {dmg}")
    if I.LOADER_MARK not in raw:
        errors.append(f"{p.name}: missing loader marker {I.LOADER_MARK!r}")

    e0 = I._dec(image[0x40:0x90])
    typ, _, _, _, off, size = struct.unpack_from("<HHHHII", e0, 0)
    want_size = EXPECTED_FLASH_SIZE[board]
    if typ != 0 or size != want_size:
        errors.append(f"{p.name}: flash.bin type={typ} size={size:#x}, expected type=0 size={want_size:#x}")
        return errors

    flash = bytearray(image[off:off + size])
    if flash[:0x4000] == b"\xff" * 0x4000:
        errors.append(f"{p.name}: empty flash head [0, 0x4000)")

    area = bytearray(flash[0x4000:0x4000 + 0x400])
    M.sfc(area, 0, len(area), 0, M.KEY)
    ents = []
    for k in range(1, 12):
        e = bytes(area[k * 32:(k + 1) * 32])
        if M.crc16(e[2:]) != struct.unpack_from("<H", e)[0]:
            break
        _, eoff, esize, flags, resvd, index = struct.unpack_from("<HIIBBH", e, 2)
        ents.append((eoff, esize, flags, resvd, index, e[16:32]))

    if [e[5][:7] for e in ents[:2]] != [b"app.bin", b"cfg_too"]:
        errors.append(f"{p.name}: app.bin and cfg_tool.bin must be first in app area")
    if ents[2:] != EXPECTED_REGIONS[board]:
        errors.append(f"{p.name}: region table does not match expected {board} layout")

    return errors


def validate_sha256sums(build_dir, expected_files):
    errors = []
    sums_path = Path(build_dir) / "SHA256SUMS"
    if not sums_path.is_file():
        return [f"missing checksum file: {sums_path}"]
    seen = {}
    for lineno, line in enumerate(sums_path.read_text(encoding="utf-8").splitlines(), 1):
        line = line.strip()
        if not line:
            continue
        parts = line.split()
        if len(parts) != 2:
            errors.append(f"SHA256SUMS:{lineno}: malformed line {line!r}")
            continue
        digest, fname = parts
        fname = fname.lstrip("*")
        seen[fname] = digest.lower()

    expected_set = set(expected_files)
    if set(seen.keys()) != expected_set:
        errors.append(
            f"SHA256SUMS file set mismatch: expected {sorted(expected_set)}, got {sorted(seen.keys())}"
        )
    for fname in expected_files:
        p = Path(build_dir) / fname
        if not p.is_file() or fname not in seen:
            continue
        actual = sha256_file(p)
        if actual != seen[fname]:
            errors.append(f"SHA256SUMS mismatch for {fname}: expected {seen[fname]}, got {actual}")
    return errors


def validate_release_dir(version, build_dir, check_sums=True):
    specs = R.expected_release_packages(version)
    errors = []
    for spec in specs:
        pkg_path = Path(build_dir) / spec["filename"]
        errors.extend(validate_package(pkg_path, spec["board"], spec["product"]))
    if check_sums:
        errors.extend(validate_sha256sums(build_dir, [s["filename"] for s in specs]))
    return errors, specs


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--version", required=True, help="Release version (e.g. 0.12.0, 1.0.0, 1.0.0-rc1)")
    ap.add_argument("--dir", type=Path, default=ROOT / "build", help="Directory containing .fwsc and SHA256SUMS")
    ap.add_argument("--no-checksums", action="store_true", help="Skip SHA256SUMS verification")
    args = ap.parse_args(argv)

    errors, specs = validate_release_dir(args.version, args.dir, check_sums=not args.no_checksums)
    if errors:
        for e in errors:
            print(f"FAIL: {e}", file=sys.stderr)
        return 1
    kind = "prerelease" if specs[0]["is_prerelease"] else "stable"
    print(f"OK: validated all {len(specs)} {kind} release packages for {args.version}:")
    for s in specs:
        print(f"  - {s['filename']} ({s['product']})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
