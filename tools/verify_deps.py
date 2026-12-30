#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Gas (gaskb)
"""Verify pinned JieLi AC79 SDK and JieLi Linux toolchain digests against tools/build_deps.json."""
import argparse
import hashlib
import json
import os
import subprocess
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
MANIFEST_PATH = SRC / "tools" / "build_deps.json"


def load_manifest(path=MANIFEST_PATH):
    return json.loads(Path(path).read_text(encoding="utf-8"))


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


def verify_sdk(sdk_root, manifest=None, check_git_commit=True):
    manifest = manifest or load_manifest()
    sdk_cfg = manifest["ac79_sdk"]
    root = Path(sdk_root)
    errors = []
    if not root.is_dir():
        return [f"SDK directory not found: {root}"]
    for rel, expected in sdk_cfg["files_sha256"].items():
        p = root / "cpu" / "wl82" / "tools" / rel
        if not p.is_file():
            errors.append(f"SDK file missing: {p}")
            continue
        actual = sha256_file(p)
        if actual != expected:
            errors.append(
                f"SDK digest mismatch for {rel}: expected {expected}, got {actual}"
            )
    if check_git_commit and (root / ".git").exists():
        r = subprocess.run(
            ["git", "-C", str(root), "rev-parse", "HEAD"],
            capture_output=True,
            text=True,
        )
        if r.returncode == 0:
            head = r.stdout.strip()
            expected_commit = sdk_cfg.get("commit")
            if expected_commit and head != expected_commit:
                errors.append(
                    f"SDK git commit mismatch: expected {expected_commit} ({sdk_cfg.get('tag')}), got {head}"
                )
    return errors


def verify_toolchain(tc_root, manifest=None):
    manifest = manifest or load_manifest()
    tc_cfg = manifest["jieli_toolchain"]
    root = Path(tc_root)
    errors = []
    if not root.is_dir():
        return [f"Toolchain directory not found: {root}"]
    for rel, expected in tc_cfg["files_sha256"].items():
        p = root / rel
        if not p.is_file():
            errors.append(f"Toolchain binary missing: {p}")
            continue
        actual = sha256_file(p)
        if actual != expected:
            errors.append(
                f"Toolchain digest mismatch for {rel}: expected {expected}, got {actual}"
            )
    return errors


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--manifest", type=Path, default=MANIFEST_PATH)
    ap.add_argument("--sdk", type=Path, help="Path to JieLi AC79 SDK checkout")
    ap.add_argument("--toolchain", type=Path, help="Path to JieLi Linux toolchain directory")
    ap.add_argument("--no-git-commit", action="store_true", help="Skip SDK git HEAD commit check")
    args = ap.parse_args(argv)

    manifest = load_manifest(args.manifest)
    errors = []
    checked = False

    sdk_path = args.sdk or (Path(os.environ["AC79_SDK"]) if os.environ.get("AC79_SDK") and not args.toolchain else None)
    tc_path = args.toolchain or (Path(os.environ["JIELI_TOOLCHAIN"]) if os.environ.get("JIELI_TOOLCHAIN") and not args.sdk else None)

    if sdk_path is not None:
        checked = True
        errors.extend(verify_sdk(sdk_path, manifest=manifest, check_git_commit=not args.no_git_commit))
    if tc_path is not None:
        checked = True
        errors.extend(verify_toolchain(tc_path, manifest=manifest))

    if not checked:
        ap.error("specify --sdk and/or --toolchain (or set AC79_SDK / JIELI_TOOLCHAIN)")

    if errors:
        for e in errors:
            print(f"FAIL: {e}", file=sys.stderr)
        return 1
    print("OK: verified build dependencies match tools/build_deps.json")
    return 0


if __name__ == "__main__":
    sys.exit(main())
