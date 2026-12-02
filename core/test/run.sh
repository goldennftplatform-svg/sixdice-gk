#!/usr/bin/env bash
# SixDice's rules + module surface tests (no Qt, no Logos SDK): gamekit's test kit with a bot.
# Needs a gamekit checkout: either place this repo at games/sixdice (../../../sdk resolves), or
# set GK_SDK=/path/to/gamekit/sdk. Uses the system nlohmann/json, libsodium and libcurl; override
# with JSON_INCLUDE, SODIUM_INCLUDE, SODIUM_LIB, CURL_INCLUDE, CURL_LIB if they live elsewhere.
set -euo pipefail
cd "$(dirname "$0")/.."
GK_SDK=${GK_SDK:-}
if [ -z "$GK_SDK" ] && [ -d ../../../sdk/gk ]; then GK_SDK="$(cd ../../../sdk && pwd)"; fi
if [ -z "$GK_SDK" ] || [ ! -f "$GK_SDK/test/testkit.cpp" ]; then
    echo "set GK_SDK to a gamekit checkout's sdk/ directory (it must contain test/testkit.cpp)" >&2
    exit 2
fi
NJ=${JSON_INCLUDE:-/usr/include}
SI=${SODIUM_INCLUDE:-/usr/include}
SL=${SODIUM_LIB:-/usr/lib/x86_64-linux-gnu}
CI=${CURL_INCLUDE:-/usr/include}
CL=${CURL_LIB:-/usr/lib/x86_64-linux-gnu}
OUT=${TMPDIR:-/tmp}/sixdice_test
g++ -O2 -std=c++17 -Wall -Wextra -Isrc -Igk -I"$GK_SDK/test" -I"$SI" -I"$NJ" -I"$CI" \
    test/game_test.cpp test/bot.cpp src/sixdice.cpp src/sixdice_host.cpp "$GK_SDK/test/testkit.cpp" \
    gk/record.cpp gk/check.cpp gk/pow.cpp gk/claim.cpp gk/beacon.cpp gk/session.cpp gk/host.cpp gk/score.cpp gk/board.cpp \
    -L"$SL" -L"$CL" -lsodium -lcurl -pthread -o "$OUT"
LD_LIBRARY_PATH="$SL:$CL${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" "$OUT" "$@"
