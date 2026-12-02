# SixDice (gamekit port)

SixDice is an original six-dice scorecard game for the Logos **gamekit** SDK: six dice,
three rolls, fifteen categories, thirteen rounds against a deterministic opponent.

This repository is the game's source: the C++ core, the QML view, and the WebAssembly
verifier recipe. It is a new port of SixDice to gamekit, not the older monolithic QML
package.

## Status

Source-complete and locally tested. **Not yet listed in the Logos Arcade, not installed in
Basecamp from this repository, and not built as an `.lgx` package here.**

What passes locally:

- `core/test/run.sh`: rules, a deterministic bot over twelve games, record replay/tamper,
  the signed claim size, the leaderboard score message, and the module surface — 0 failures.
- The native verifier built from the same rules source replays all recorded test games to the
  same tick count, state hash and won/lost verdict (5/5 in the last run).
- The view renders and plays offscreen against the real core host (`harness/` in the
  development tree, not published here).

What is not built here:

- the wasm32 verifier (needs Nix, the wasi32 toolchain and `node`);
- the `sixdice_core` and `sixdice` LGX packages (needs the pinned `logos-module-builder`/
  Nix toolchain).

## Controls

- Click a die to hold or release it.
- **Roll** throws the dice that are not held (three rolls per hand).
- When the rolls are done, click a category to write the hand.
- **Push** keeps the current hand after the second roll; an empty hand scores −5.
- `R` or `Space` rolls, `Q` pushes, `1`–`6` hold dice 0–5.
- `P` pauses, `Esc` gives up, `Enter` starts.

The upper half pays the dice and pays **+35** at 84 or more. The lower half pays the card
and pays **+20** at 180 or more. A win means the player's total is greater than the
opponent's after all thirteen hands are written and every queued hand is proven.

## Layout

```
core/       sixdice_core: rules, session loop, record, proof of work, check, RLN claim,
            leaderboard; gk/ is the vendored gamekit SDK
ui/         sixdice: the QML view on GameShell
verifier/   spec_entry.cpp and build.sh (native + wasm32), verify-native-check.py
licenses/   the third-party licence texts (MIT, Apache-2.0)
```

The core and view are gamekit modules. `core/gk/` and `ui/qml/GameShell.qml` are vendored
from gamekit with `sdk/vendor.sh`; they are not this project's code.

## Build and test

The tests need a gamekit checkout. Either place this repository at `games/sixdice` inside
one, or point `GK_SDK` at its `sdk/` directory:

```sh
GK_SDK=/path/to/gamekit/sdk bash core/test/run.sh 12
```

The native verifier:

```sh
g++ -O2 -std=c++17 -Wall \
    -I"$GK_SDK/gk" -I"$GK_SDK/wasm" -Icore/src -I/usr/include \
    "$GK_SDK/wasm/verify_json.cpp" "$GK_SDK/gk/record.cpp" \
    core/src/sixdice.cpp verifier/spec_entry.cpp "$GK_SDK/wasm/native_main.cpp" \
    -o /tmp/sixdice-verify-native
```

The wasm verifier and the package build use the gamekit build flow (`verifier/build.sh`,
the module `flake.nix` files, and the pinned `logos-module-builder`).

## Licence and rights

- **Code and view: Mozilla Public License 2.0** (`LICENSE`). You may use, modify and
  redistribute them; if you distribute a modified version of these files, those files stay
  under MPL-2.0.
- **Name and logo:** the "SixDice" name and the game's logo are trademarks of the copyright
  holder. MPL-2.0 does not grant trademark rights. See `TRADEMARK.md`.
- **Icon/art:** see `ASSETS.md`.
- **Contributions:** see `CONTRIBUTING.md` (DCO, inbound = outbound).
- **Redistribution for the Logos Arcade:** the copyright holder permits the Arcade to build
  and redistribute `sixdice_core` and `sixdice` packages from a reviewed commit of this
  repository under MPL-2.0.

Copyright © 2026 Golden NFT Platform (`goldennftplatform-svg`).

SixDice is an independent project. It is not an official Logos release and is not
affiliated with or endorsed by Logos or the gamekit authors.

## Third-party

gamekit's `gk/` library and `GameShell.qml` are Copyright © 2026 Václav Pavlín,
dual-licensed MIT / Apache-2.0. Qt is used under its own licence. See
`THIRD-PARTY-NOTICES.md` and `licenses/`.
