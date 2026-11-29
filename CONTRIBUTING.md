# Contributing to StickPets

Thank you for helping! Anyone can open a pull request: a new pet, an extension, a language, a fix. A maintainer
reviews every one, and the checks below run on it automatically.

## Make an extension

Everything a family adds is a folder. Make yours in your own copy first, in `sticks3/family/extensions/<name>/`, and
play it on your stick. To send it here, move the folder to `sticks3/extensions/<name>/` and add it to a stick setup
file in `sticks3/sticks/` (or give it a `checkStick`) so the checks replay it.

- A new pet: [MAKE-A-PET.md](sticks3/MAKE-A-PET.md).
- A game, a menu row, something to wear, something at bedtime: [extensions/README.md](sticks3/extensions/README.md),
  or ask your agent to use the `make-extension` skill (`.agents/skills/`).
- A language: "Languages" in [extensions/README.md](sticks3/extensions/README.md#languages).

Each extension has an `extension.json`, its code, and a `check.sim` that plays it in the simulator. Keep it in its own
folder: a pull request that changes `sticks3/core/` needs a reason in its description, and a change to the core's API
needs an entry under **Breaking changes** in [CHANGELOG.md](sticks3/CHANGELOG.md) saying what a family's extensions
must change. There are no compatibility shims: families' agents fix their own extensions from that entry.

## Run the checks

From `sticks3/`, with PlatformIO and SDL2 installed ([sticks3/README.md](sticks3/README.md)):

```sh
./stickpets check --strict      # every stick in the simulator (also in Spanish and Italian), and its firmware build
./stickpets check --strict <stick>   # just one stick while you work
../tools/leak-check             # no MAC addresses, home IP addresses, keys or home folder paths
```

`--strict` turns the extension safety lint's warnings into failures: an extension may not reach the stick's storage,
Wi-Fi, web or updates (the family's Wi-Fi password lives there). Pull requests need it to pass. Building firmware
needs an update password: `OTA_PASSWORD=anything WIFI_FROM_NVS=1 ./stickpets check --strict` builds without your
Wi-Fi details.

Before you send anything from a family's copy, run the leak check with your own list of words too (your children's
names, your street, your Wi-Fi name), kept outside the repository: `tools/leak-check --words ~/my-words.txt`.

## Content for children

StickPets is played by children. Everything here must be kind and safe for them, and free to share:

- **No copyrighted tunes, characters or stories.** Write your own melodies, or use ones in the public domain.
- **No trademarks or brands** (games, toys, films, bands, sports clubs).
- **No personal details:** no real names, photos, addresses, schools or anything that tells who a child is.
- No scary, violent or grown-up content, no ads, no links out, nothing that collects data.
- Words fit the stick's small screen: run the checks in every language and look at the screenshots in `sim/out/`.

A family's private copy can have anything they like; this repository is shared with everyone.

## Pull requests

- **One topic per pull request:** one pet, one extension, one fix. Small ones are reviewed fastest.
- Say what it adds and how you tried it (the simulator, a real stick).
- Add a line to `CHANGELOG.md` under `[Unreleased]` when it changes what families get.
- The checks must be green.

## Licence

StickPets is MIT licensed ([LICENSE](LICENSE)). By opening a pull request you agree that your contribution is
licensed under the MIT licence too.
