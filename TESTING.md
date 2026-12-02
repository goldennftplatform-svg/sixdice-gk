# Testing

These are the local results at the published commit. They are reproducible from this tree
with a gamekit checkout; see `README.md`.

## Core tests

```
$ GK_SDK=/path/to/gamekit/sdk bash core/test/run.sh 12
rules: ok
default rules: the bot won 2/3
bot: 3/12 won, avg win 40 s, largest record 399 B
claim: 480 bytes (at most 3584)
score: 171 points, message 934 bytes
ok (0 failures)
host: ok
ok (0 failures)
```

The bot's win count varies with the random seeds it draws (1–4 of 12 across runs); the
test only requires at least one win and no failures. The claim carries the winning game's
whole record, so its size follows that game's length (observed 467–497 bytes, all under
the 3584-byte cap).

## Native verifier

Built from the same rules source with the SDK's `wasm/verify_json.cpp` and
`wasm/native_main.cpp`, then run over the vectors written by the test:

```
game 0: ok won=True  ticks=1220 hash=2940059777 expected_hash=2940059777
game 1: ok won=False ticks=1208 hash=666934310  expected_hash=666934310
game 2: ok won=False ticks=1211 hash=2633079659 expected_hash=2633079659
game 3: ok won=False ticks=1211 hash=2587959144 expected_hash=2587959144
game 4: ok won=True  ticks=1214 hash=2243236766 expected_hash=2243236766
5/5 verified
```

The verifier replays each record with the same seed and params and must reach the same
tick count, state hash and verdict. It does not check proofs; the win check with proofs is
`checkGame` in the core tests.

## View

`qmllint` (Qt 6.10.2) over `ui/qml/Main.qml` and the vendored `ui/qml/GameShell.qml`
reports no warnings in `Main.qml`. The only warnings are three upstream
`Quick.layout-positioning` notes inside `GameShell.qml`.

The view was also run offscreen against the real `sixdice_core` host in the development
tree (not published here): start screen → play → all thirteen rounds → end screen, with
the proof counter reaching 7/13 and the scorecard filled. That run used local stand-ins
for `Logos.Theme` and `Logos.Controls`; it is not a Basecamp install.

## Not tested here

- the wasm32 verifier (no Nix, wasi32 toolchain or `node` in the build environment);
- the `sixdice_core` / `sixdice` LGX packages (no pinned `logos-module-builder`/Nix);
- installation in Basecamp from these packages.
