#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Gas (gaskb)
"""Deterministic release version parsing and board/model package identity rules.

Package identities in the .fwsc 20-block interleave format are limited to 20 ASCII bytes.
  - FM-1:         FM-1_027{maj}{min:02d}{pat:02d}       (13 bytes)
                  Stable patch: 00..89. Prerelease -rc1..-rc9: 91..99 (zero collision with stable).
  - SMK-37 Pro:   SMK-37 Pro_027{maj}{min:02d}{p}       (18 bytes)
  - SMK-37 Elite: SMK-37 Elite_027{maj}{min:02d}{p}     (20 bytes, format maximum)
  - MKE-P37:      MKE-P37_027{maj}{min:02d}{p}          (15 bytes)
                  Stable patch: 0..8. Prerelease -rc1..-rc9: 9 (zero collision with stable).
"""
import re

MAX_PRODUCT_LEN = 20

MODELS = {
    "pro": "SMK-37 Pro",
    "elite": "SMK-37 Elite",
    "mke": "MKE-P37",
}

VARIANTS = (
    ("fm1", "pro", ""),
    ("smk37", "pro", "-smk37"),
    ("smk37", "elite", "-smk37-elite"),
    ("smk37", "mke", "-smk37-mke"),
)

VERSION_RE = re.compile(r"^(\d+)\.(\d+)(?:\.(\d+))?(?:-([A-Za-z0-9]+))?$")
RC_RE = re.compile(r"^rc([1-9])$", re.IGNORECASE)


def parse_version(raw):
    """Parse X.Y, X.Y.Z, or X.Y[.Z]-rcN into a validated dict."""
    v = raw[1:] if raw.startswith("v") else raw
    m = VERSION_RE.fullmatch(v)
    if not m:
        raise ValueError(f"invalid release version {raw!r}: expected X.Y, X.Y.Z, or X.Y.Z-rcN")
    maj, mino, pat = int(m[1]), int(m[2]), int(m[3] or 0)
    suffix = m[4]
    if not (0 <= maj <= 9):
        raise ValueError(f"major version {maj} out of identity range 0..9")
    if not (0 <= mino <= 99):
        raise ValueError(f"minor version {mino} out of identity range 0..99")

    rc_num = None
    if suffix is not None:
        rm = RC_RE.fullmatch(suffix)
        if not rm:
            raise ValueError(f"unsupported prerelease suffix -{suffix!r}: use -rc1..-rc9")
        rc_num = int(rm[1])
        if pat != 0:
            raise ValueError(
                f"prerelease {raw!r} must target patch 0 (e.g. {maj}.{mino}.0-rc{rc_num}) to keep identities unambiguous"
            )
    else:
        if not (0 <= pat <= 8):
            raise ValueError(
                f"patch version {pat} out of cross-board identity range 0..8 (9 is reserved for prereleases)"
            )

    app_ver = f"{maj}.{mino}.{pat}" if m[3] is not None else f"{maj}.{mino}"
    if suffix is not None:
        app_ver = f"{app_ver}-{suffix}"

    return {
        "raw": v,
        "major": maj,
        "minor": mino,
        "patch": pat,
        "suffix": suffix,
        "rc": rc_num,
        "is_prerelease": suffix is not None,
        "app_ver": app_ver,
    }


def product_id(board, model="pro", version=None):
    """Compute the exact .fwsc identity string for (board, model, version)."""
    if board == "fm1":
        if model != "pro":
            raise ValueError("fm1 board does not accept model overrides")
        prefix = "FM-1_027"
    elif board == "smk37":
        if model not in MODELS:
            raise ValueError(f"unknown smk37 model {model!r}")
        prefix = f"{MODELS[model]}_027"
    else:
        raise ValueError(f"unknown board {board!r}")

    if version is None:
        ident = prefix + ("00000" if board == "fm1" else "0000")
    else:
        parsed = parse_version(version)
        maj, mino, pat, rc = parsed["major"], parsed["minor"], parsed["patch"], parsed["rc"]
        if board == "fm1":
            tail = f"{maj}{mino:02d}{90 + rc:02d}" if rc is not None else f"{maj}{mino:02d}{pat:02d}"
        else:
            tail = f"{maj}{mino:02d}9" if rc is not None else f"{maj}{mino:02d}{pat}"
        ident = prefix + tail

    if len(ident) > MAX_PRODUCT_LEN:
        raise ValueError(f"identity {ident!r} exceeds {MAX_PRODUCT_LEN} bytes")
    return ident


def package_filename(board, model="pro", version=None):
    suffix = "" if board == "fm1" else ("-smk37" if model == "pro" else f"-smk37-{model}")
    if version is None:
        return f"cozy-fm1-games{suffix}.fwsc"
    parsed = parse_version(version)
    return f"cozy-fm1-games-{parsed['raw']}{suffix}.fwsc"


def expected_release_packages(version):
    """Return list of dicts describing all four exact release packages for version."""
    parsed = parse_version(version)
    return [
        {
            "board": board,
            "model": model,
            "filename": package_filename(board, model, parsed["raw"]),
            "product": product_id(board, model, parsed["raw"]),
            "is_prerelease": parsed["is_prerelease"],
        }
        for board, model, _ in VARIANTS
    ]
