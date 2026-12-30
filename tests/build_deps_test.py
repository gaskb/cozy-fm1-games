#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Gas (gaskb)
"""Unit tests for pinned build dependency verification (tools/verify_deps.py)."""
import hashlib
import json
import sys
import tempfile
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(SRC / "tools"))
import verify_deps  # noqa: E402


def _write(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)
    return hashlib.sha256(data).hexdigest()


def test_manifest_structure():
    manifest = verify_deps.load_manifest()
    assert manifest["ac79_sdk"]["tag"] == "AC79NN_SDK_V1.2.1_2023-12-13"
    assert len(manifest["ac79_sdk"]["commit"]) == 40
    assert set(manifest["ac79_sdk"]["files_sha256"].keys()) == {
        "uboot.boot",
        "cfg_tool.bin",
        "cfg/eq_cfg_hw.bin",
    }
    assert set(manifest["jieli_toolchain"]["files_sha256"].keys()) == {
        "pi32v2/bin/clang",
        "pi32v2/bin/ld",
        "common/bin/objcopy",
        "common/bin/objdump",
    }


def test_verify_synthetic_pass_and_tamper():
    with tempfile.TemporaryDirectory() as td:
        root = Path(td)
        sdk = root / "sdk"
        tc = root / "tc"
        manifest = {
            "ac79_sdk": {
                "tag": "TEST_SDK",
                "commit": "0" * 40,
                "files_sha256": {
                    "uboot.boot": _write(sdk / "cpu/wl82/tools/uboot.boot", b"spl-data"),
                    "cfg_tool.bin": _write(sdk / "cpu/wl82/tools/cfg_tool.bin", b"cfg-data"),
                    "cfg/eq_cfg_hw.bin": _write(sdk / "cpu/wl82/tools/cfg/eq_cfg_hw.bin", b"eq-data"),
                },
            },
            "jieli_toolchain": {
                "files_sha256": {
                    "pi32v2/bin/clang": _write(tc / "pi32v2/bin/clang", b"clang-bin"),
                    "pi32v2/bin/ld": _write(tc / "pi32v2/bin/ld", b"ld-bin"),
                    "common/bin/objcopy": _write(tc / "common/bin/objcopy", b"objcopy-bin"),
                    "common/bin/objdump": _write(tc / "common/bin/objdump", b"objdump-bin"),
                }
            },
        }
        mpath = root / "deps.json"
        mpath.write_text(json.dumps(manifest), encoding="utf-8")

        # Happy path
        assert verify_deps.verify_sdk(sdk, manifest=manifest, check_git_commit=False) == []
        assert verify_deps.verify_toolchain(tc, manifest=manifest) == []
        assert verify_deps.main(["--manifest", str(mpath), "--sdk", str(sdk), "--toolchain", str(tc), "--no-git-commit"]) == 0

        # Tampered SDK file must fail
        (sdk / "cpu/wl82/tools/uboot.boot").write_bytes(b"corrupted")
        errs = verify_deps.verify_sdk(sdk, manifest=manifest, check_git_commit=False)
        assert any("uboot.boot" in e and "mismatch" in e for e in errs), errs
        assert verify_deps.main(["--manifest", str(mpath), "--sdk", str(sdk), "--no-git-commit"]) == 1

        # Missing toolchain binary must fail
        (tc / "pi32v2/bin/ld").unlink()
        errs = verify_deps.verify_toolchain(tc, manifest=manifest)
        assert any("pi32v2/bin/ld" in e and "missing" in e for e in errs), errs

        # Tampered toolchain binary must fail
        (tc / "pi32v2/bin/clang").write_bytes(b"tampered-clang")
        errs = verify_deps.verify_toolchain(tc, manifest=manifest)
        assert any("pi32v2/bin/clang" in e and "mismatch" in e for e in errs), errs


if __name__ == "__main__":
    test_manifest_structure()
    test_verify_synthetic_pass_and_tamper()
    print("Build dependency verification tests passed")
