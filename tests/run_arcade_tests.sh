#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -e
cd "$(dirname "$0")/.."
mkdir -p build/host
for board in 0 1; do
    printf 'Arcade game regressions (BOARD_SMK37=%s)\n' "$board"
    "${CC:-cc}" -O1 -Wall -Wno-unused-function -DBOARD_SMK37="$board" \
        -Ifirmware/hal -Ifirmware/src -Ifirmware/gen \
        -o "build/host/arcade-games-$board" tests/arcade_games_test.c
    "build/host/arcade-games-$board"
done
