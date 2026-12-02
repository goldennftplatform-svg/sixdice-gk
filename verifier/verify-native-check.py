#!/usr/bin/env python3
"""Check recorded SixDice games with the native verifier.

Reads the vectors the test kit writes (seed, params, record hex, expected hash,
won) and feeds each one to the verifier binary built from the same rules source:

    g++ -O2 -std=c++17 -Wall -I<gamekit>/sdk/gk -I<gamekit>/sdk/wasm \
        -I<game>/core/src -I/usr/include \
        <gamekit>/sdk/wasm/verify_json.cpp <gamekit>/sdk/gk/record.cpp \
        <game>/core/src/sixdice.cpp <game>/verifier/spec_entry.cpp \
        <gamekit>/sdk/wasm/native_main.cpp -o sixdice-verify-native

usage: verify-native-check.py <sixdice-verify-native> <vectors.json>
"""
import json
import subprocess
import sys


def main() -> int:
    if len(sys.argv) != 3:
        print(__doc__.strip())
        return 2
    verifier, vectors_path = sys.argv[1], sys.argv[2]
    with open(vectors_path, encoding="utf-8") as f:
        vectors = json.load(f)
    failures = 0
    for i, v in enumerate(vectors):
        req = {
            "seed": v["seed"],
            "params": v.get("params", {}),
            "record": v["record"],
        }
        proc = subprocess.run(
            [verifier],
            input=json.dumps(req).encode(),
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            check=False,
        )
        if proc.returncode != 0:
            print(f"game {i}: verifier exited {proc.returncode}: {proc.stderr.decode().strip()}")
            failures += 1
            continue
        try:
            out = json.loads(proc.stdout.decode())
        except json.JSONDecodeError:
            print(f"game {i}: verifier printed non-JSON: {proc.stdout[:200]!r}")
            failures += 1
            continue
        ok = out.get("ok", False)
        same_hash = out.get("hash") == v["hash"]
        same_won = bool(out.get("won")) == bool(v["won"])
        verdict = "ok" if ok and same_hash and same_won else "MISMATCH"
        if verdict != "ok":
            failures += 1
        print(
            f"game {i}: {verdict} won={out.get('won')} ticks={out.get('ticks')} "
            f"hash={out.get('hash')} expected_hash={v['hash']} reason={out.get('reason', '')!r}"
        )
    print(f"{len(vectors) - failures}/{len(vectors)} verified")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
