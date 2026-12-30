#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Gas (gaskb)
"""Tests for release version identities (including v1.0.0 & RCs) and exact 4-package validation."""
import hashlib
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import fm1pkg_make as M  # noqa: E402
import release_id as R  # noqa: E402
import validate_release as V  # noqa: E402


def test_identities_and_boundaries():
    # Stable releases including v1.0.0
    assert R.product_id("fm1", "pro", "0.11.1") == "FM-1_02701101"
    assert R.product_id("smk37", "pro", "0.11.1") == "SMK-37 Pro_0270111"
    assert R.product_id("smk37", "elite", "0.11.1") == "SMK-37 Elite_0270111"
    assert R.product_id("smk37", "mke", "0.11.1") == "MKE-P37_0270111"

    assert R.product_id("fm1", "pro", "1.0.0") == "FM-1_02710000"
    assert R.product_id("smk37", "pro", "1.0.0") == "SMK-37 Pro_0271000"
    assert R.product_id("smk37", "elite", "1.0.0") == "SMK-37 Elite_0271000"
    assert R.product_id("smk37", "mke", "1.0.0") == "MKE-P37_0271000"

    # Prerelease candidates must never collide with stable v1.0.0
    assert R.parse_version("v1.0.0-rc1")["is_prerelease"] is True
    assert R.parse_version("v1.0.0")["is_prerelease"] is False
    assert R.product_id("fm1", "pro", "1.0.0-rc1") == "FM-1_02710091"
    assert R.product_id("fm1", "pro", "1.0.0-rc2") == "FM-1_02710092"
    assert R.product_id("smk37", "pro", "1.0.0-rc1") == "SMK-37 Pro_0271009"
    assert R.product_id("smk37", "elite", "1.0.0-rc1") == "SMK-37 Elite_0271009"
    assert R.product_id("smk37", "mke", "1.0.0-rc1") == "MKE-P37_0271009"

    for ver in ("0.12.0", "1.0.0", "1.0.0-rc1", "9.99.8"):
        specs = R.expected_release_packages(ver)
        ids = [s["product"] for s in specs]
        assert len(ids) == len(set(ids)) == 4
        assert all(len(i) <= R.MAX_PRODUCT_LEN for i in ids)

    # Boundary rejections
    for bad in ("10.0.0", "1.100.0", "1.0.9", "1.0.0-rc0", "1.0.0-rc10", "1.0.0-beta1", "1.0.1-rc1", "bad"):
        try:
            R.parse_version(bad)
        except ValueError:
            pass
        else:
            raise AssertionError(f"expected ValueError for {bad!r}")


def _make_synthetic_release(out_dir, version, sdk_dir):
    M.SDK = sdk_dir
    dummy_app = b"\x04\x81\x80\x00" + b"\x11" * 1020
    dummy_ota = b"FELUCCA-LOADER-1" + b"\x22" * 512
    specs = R.expected_release_packages(version)
    sums_lines = []
    for s in specs:
        M.set_board(s["board"])
        pkg = M.ufw(M.flash_image(dummy_app, M.KEY), dummy_ota, s["product"])
        p = out_dir / s["filename"]
        p.write_bytes(pkg)
        digest = hashlib.sha256(pkg).hexdigest()
        sums_lines.append(f"{digest}  {s['filename']}")
    (out_dir / "SHA256SUMS").write_text("\n".join(sums_lines) + "\n", encoding="utf-8")
    return specs


def test_validate_release_happy_and_error_paths():
    with tempfile.TemporaryDirectory() as td:
        root = Path(td)
        sdk = root / "sdk"
        (sdk / "cpu/wl82/tools/cfg").mkdir(parents=True)
        (sdk / "cpu/wl82/tools/uboot.boot").write_bytes(b"SPL" * 64)
        (sdk / "cpu/wl82/tools/cfg_tool.bin").write_bytes(b"CFG" * 32)
        (sdk / "cpu/wl82/tools/cfg/eq_cfg_hw.bin").write_bytes(b"EQ" * 16)

        for ver in ("1.0.0", "1.0.0-rc1"):
            rel_dir = root / f"rel-{ver}"
            rel_dir.mkdir()
            specs = _make_synthetic_release(rel_dir, ver, sdk)
            errs, _ = V.validate_release_dir(ver, rel_dir)
            assert errs == [], f"unexpected errors for {ver}: {errs}"

            # Corrupted SHA256SUMS must fail
            sums = rel_dir / "SHA256SUMS"
            orig_sums = sums.read_text(encoding="utf-8")
            sums.write_text("0" * 64 + f"  {specs[0]['filename']}\n", encoding="utf-8")
            errs, _ = V.validate_release_dir(ver, rel_dir)
            assert any("SHA256SUMS" in e for e in errs), errs
            sums.write_text(orig_sums, encoding="utf-8")

            # Wrong version identity check must fail
            other = "1.0.0-rc2" if ver == "1.0.0-rc1" else "1.0.1"
            errs, _ = V.validate_release_dir(other, rel_dir)
            assert errs, "expected validation failure for mismatched version"

            # Corrupted package bytes must fail CRC check
            target = rel_dir / specs[1]["filename"]
            data = bytearray(target.read_bytes())
            data[-32] ^= 0xFF
            target.write_bytes(bytes(data))
            errs, _ = V.validate_release_dir(ver, rel_dir, check_sums=False)
            assert any("damage" in e for e in errs), errs


if __name__ == "__main__":
    test_identities_and_boundaries()
    test_validate_release_happy_and_error_paths()
    print("Release identity and package validation tests passed")
