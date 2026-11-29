# Your family's pets and sticks go here

Put pets and extensions in `family/extensions/<name>/` and stick setup files in `family/sticks/<name>.json`.
StickPets updates leave your pets and setups alone. A family extension with the same name replaces the upstream one.

From `sticks3/`, make `family/extensions/` and `family/sticks/` if needed. Copy `extensions/starter` into
`family/extensions/<name>/`, give the copy its own name and save space, then add `family/sticks/<name>.json`:

```json
{"pet": "<name>", "extensions": [], "language": "en"}
```

Run `STICK=<name> sim/run` to try it. See [Make your own pet](../MAKE-A-PET.md) and the
[update-stickpets skill](../../.agents/skills/update-stickpets/SKILL.md).
