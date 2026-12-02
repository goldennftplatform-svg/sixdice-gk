# Contributing

Contributions are welcome. By sending a contribution you agree to the following.

## Developer Certificate of Origin

Sign off every commit with `git commit -s`. The sign-off certifies the Developer
Certificate of Origin, version 1.1: <https://developercertificate.org/>.

```
Signed-off-by: Your Name <you@example.com>
```

Only contribute work you wrote or have the right to submit.

## Licence of contributions

Contributions are accepted under the Mozilla Public License 2.0, the same licence as the
project (inbound = outbound). You keep your copyright; you grant the project the rights
the MPL-2.0 needs to distribute your contribution.

## Ground rules

- Do not include secrets, private keys, seed phrases, wallet data or personal data.
- Keep `core/gk/` and `ui/qml/GameShell.qml` in sync with gamekit via `sdk/vendor.sh`;
  do not edit the vendored copies.
- Rules changes must bump `rulesVersion`; old records must stop replaying cleanly.
- Add a test for a rules change and run `core/test/run.sh` before opening a pull request.
- Keep the view thin: no game logic and no blocking calls in QML.
