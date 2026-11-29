---
name: make-extension
description: Add something to a StickPets pet as an extension (a game in Play, a home-menu row, something in the room, something the pet wears, a daily rhythm, its own saved record) in `sticks3/family/extensions/`, without changing the pet or the shared core. Use for a new game, feature or idea for a stick, or to share one between pets or families.
---

# Make an extension

An extension is one folder that hooks into a pet through the registry; a stick's setup file picks it. The pet and
`sticks3/core/` stay as they are, so upstream updates don't clash with it, and any family can copy the folder.
The full reference is `sticks3/extensions/README.md`; read it first.

## Pick an example to copy

| It should… | Copy | Hooks it uses |
|---|---|---|
| add a game to Play | `extensions/second-game/` | `r.play`, `r.record` |
| add a home-menu row, a scene and something in the room | `extensions/fact-book/` | `r.menu`, `r.scene`, `r.room`, `r.record` |
| be worn by the pet | `extensions/dress-up/` | `r.worn`, `r.menu`, `r.record` |
| happen with the time of day | `extensions/bedtime/` | `r.minute`, `r.room`, `r.record` |

## Steps (from `sticks3/`)

1. **Folder:** `cp -R extensions/<example> family/extensions/<name>`. The name: lowercase letters, digits or `-`,
   at most 12, not used by another extension or the pet's records. A family folder with the same name as an
   upstream one replaces it.
2. **`extension.json`:** set `name` to the folder's name, `version` `0.1.0`, `kinds` (`game`, `feature`), the
   `records` it saves (`<name>` or `<name>-something`) and `checkStick`, the stick its `check.sim` drives.
3. **Code:** rename the namespace to `ext_<name>` (`-` becomes `_`) and keep
   `void registerExtension(stickpets::Registry &r)`. Use the pet only through `stickpets::drawPet`, `petHead` and
   `reward` (`core/stickpets/look.h`), so it works on every pet.
4. **Words:** write them in English in the code, marked `T("…")` (labels, bubbles, game texts), and draw them with
   `tr(…)` and the font roles (`font::title()`, `font::body()`, `font::small()`); the core's helpers already
   translate. Keep bubble lines to about 12 letters. For a stick in another language, add the translations to
   `strings/<language>.json` in the extension (`{"English": "translation"}`); `python3 languages.py --todo
   --language es <name>` prints the ones missing. See "Languages" in `sticks3/extensions/README.md`.
5. **Saving:** a record is a struct starting with `uint16_t version`, registered with `r.record("<name>", data)`.
   A pet that already has a save starts the record at its starting values. Once a record has been saved, never
   change its fields: add another record. Save through the pet after changing it, as the examples do. On a pet with
   its own save (`"ownSave": true`), the records are kept beside that save, never inside it.
6. **Stick:** add the name to the stick's `extensions` list in `family/sticks/<stick>.json`; the order is the order
   of its rows.
7. **Check:** write `check.sim` (hatch, use it, `power` twice, `expect` it kept its record; `r.state` adds its
   words to `/state` for `expect`), look at the `shot`s, then:

   ```sh
   ./stickpets check <stick>
   ```

   It builds the stick for the simulator and the real stick, replays the pet's scripts, and replays the `check.sim`
   of each extension whose `checkStick` is that stick (or that has none). On a stick in another language the text
   audit is on: text past its box or the screen fails, so shorten the translation or use `font::fit`.

## Rules that keep a stick safe

The home Wi-Fi password lives in the stick's own storage (NVS). An extension doesn't include or use `WiFi*`,
`HTTPClient`, `Preferences`, `nvs_*`, `Update.h` or `esp_*` (beyond `esp_random`/`esp_timer_get_time`); the safety
lint in `stickpets check` warns about any of them. Save through `r.record` instead.
Don't change `core/` or another family's pet for an extension: if it needs a new hook, say so (that's an upstream
change, sent as a pull request).
