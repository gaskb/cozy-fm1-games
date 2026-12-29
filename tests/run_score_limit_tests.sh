#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -e
cd "$(dirname "$0")/.."
mkdir -p build/host
for board in 0 1; do
    "${CC:-cc}" -O1 -Wall -Wno-unused-function -DBOARD_SMK37="$board" \
        -Ifirmware/hal -Ifirmware/src -Ifirmware/gen \
        -o "build/host/arcade-score-limits-$board" tests/arcade_score_limits_test.c
    "build/host/arcade-score-limits-$board"
done
