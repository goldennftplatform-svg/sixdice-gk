#!/usr/bin/env bash
# SixDice's verifier: native + wasm32 from the rules source (sdk/wasm/build.sh).
# Needs a gamekit checkout: either place this repo at games/sixdice (../../../sdk resolves), or
# set GK_SDK=/path/to/gamekit/sdk. The wasm half also needs Nix + node; see the SDK's docs.
set -euo pipefail
cd "$(dirname "$0")"
GK_SDK=${GK_SDK:-}
if [ -z "$GK_SDK" ] && [ -d ../../../sdk/wasm ]; then GK_SDK="$(cd ../../../sdk && pwd)"; fi
if [ -z "$GK_SDK" ] || [ ! -f "$GK_SDK/wasm/build.sh" ]; then
    echo "set GK_SDK to a gamekit checkout's sdk/ directory (it must contain wasm/build.sh)" >&2
    exit 2
fi
GAME_SRC="$PWD/../core/src/sixdice.cpp $PWD/spec_entry.cpp" GAME_INC="$PWD/../core/src" NAME=sixdice OUT=${OUT:-$PWD/out} \
    "$GK_SDK/wasm/build.sh"
