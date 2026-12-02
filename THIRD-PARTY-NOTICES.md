# Third-party notices

SixDice includes or links the following third-party components. Their licences apply to
those components; they do not change the MPL-2.0 licence of SixDice's own code.

## gamekit SDK (vendored)

Files: `core/gk/*` (29 files) and `ui/qml/GameShell.qml`.

Copyright © 2026 Václav Pavlín (`vpavlin`).

Dual-licensed under the MIT License and the Apache License, Version 2.0, at your option.
The full texts are in `licenses/MIT.txt` and `licenses/Apache-2.0.txt`.

These files are copied from the gamekit SDK with `sdk/vendor.sh`. They are not this
project's code and should not be edited here; update them by re-vendoring from gamekit.

Source: <https://github.com/vpavlin/gamekit>

## Qt

The view is a Qt Quick/QML module. Qt is provided by the Basecamp host and is not
distributed in this repository.

Qt is available under the GNU Lesser General Public License, version 3, and other
licences; see <https://www.qt.io/licensing/>. No Qt source code is included here.

## nlohmann/json

The core and the tests include `<nlohmann/json.hpp>`. It is a build dependency and is not
vendored in this repository.

MIT License. Copyright © 2013–2022 Niels Lohmann.
See <https://github.com/nlohmann/json>.

## libsodium

The core links libsodium for signatures and hashing. It is not vendored in this
repository.

ISC License. Copyright © 2013–2025 Frank Denis and the libsodium contributors.
See <https://github.com/jedisct1/libsodium>.

## libcurl

The core links libcurl for the beacon's HTTP fetch. It is not vendored in this
repository.

curl License (MIT-like). Copyright © 1996–2025 Daniel Stenberg and the curl project.
See <https://curl.se/docs/copyright.html>.

## Toolchain

The wasm32 verifier is built with the gamekit SDK's pinned Nix toolchain (wasi32 clang
and libc++). None of that toolchain is redistributed in this repository.
