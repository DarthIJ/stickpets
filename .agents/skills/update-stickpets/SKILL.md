---
name: update-stickpets
description: Bring an upstream StickPets update into this family's copy, check every stick with `sticks3/stickpets check`, and fix only the family's own extensions in `sticks3/family/` from CHANGELOG.md's Breaking changes. Use when asked to update StickPets or to fix a red Update (the Studio's Update button or `studio/sync`), after an upstream merge arrived (for example a grown-up's changes from `studio/sync`), or when `stickpets check` fails right after one.
---

# Update StickPets

Upstream owns `sticks3/core/`, `sticks3/extensions/` and the tools; the family owns `sticks3/family/` (its pets,
extensions and stick setup files), which upstream never touches. Upstream changes ship without compatibility shims:
when the core changes, the family's extensions change with it, and this is how.

## 1. Find where you start

Commit or put away anything uncommitted first. Then find the commit from before the update:

- **The Studio's Update was red** (Grown-ups' Update button, or `studio/sync`): `main` is as it was, and
  its report (at `~/bunny/update.json` in the default Studio setup) names the release it stopped at (`releaseCommit`), where (`stage`: `merge` for lines changed
  on both sides, `check` for a failed check) and what broke (`failures`). In your checkout:
  `before=$(git rev-parse HEAD)`, then `git merge "$(node -p 'require(process.env.HOME + "/bunny/update.json").releaseCommit')"`.
- **The update is already merged** (for example from an older `studio/sync`): find that merge with
  `git log --merges --oneline -5`; `before=$(git rev-parse <merge>^1)`, its first parent.
- **Not yet:** `before=$(git rev-parse HEAD)`, then bring it in: `git fetch upstream && git merge upstream/main`
  (or the remote and branch the family follows: `git remote -v`).

A conflict from an upstream release is in upstream's files: the Studio's Update refuses (red, naming the files) an
upstream release that changes anything in `family/` other than its README (`studio/extension/update.ts`). A local
release from `studio/sync` may change `family/`; a conflict there is the family's own two versions, so ask the
grown-up which to keep. A conflict in upstream's files means this copy changed an upstream file
(`sticks3/core-edit-check` lists them). Take upstream's version, then put the family's change back as an extension
in `family/extensions/` (or a copy of the upstream extension there, which replaces it). If you can't tell what the
family's change was for, stop and ask the grown-up.

## 2. Was anything broken before?

Only when step 4 shows a failure: check that stick on the old commit, in a worktree so the update stays put:

```sh
old=$(mktemp -d)/before
if git worktree add -q "$old" "$before"; then
  if [ -x "$old/sticks3/stickpets" ]; then (cd "$old/sticks3" && ./stickpets check <stick>); echo "before: exit $?"
  else echo "before: no stickpets check yet, so no baseline"; fi
  git worktree remove --force "$old"
fi
```

What failed there too isn't the update's fault: leave it unless asked, and say so. No baseline means you can't
tell: treat the failure as the update's.

## 3. Read what changed

```sh
git diff "$before" HEAD -- sticks3/CHANGELOG.md
```

**Breaking changes** names each change a pet or extension may need and how to make it. Note the ones that touch
anything `family/` uses (grep `family/` for the names it mentions).

## 4. Check, then fix only family/

```sh
sticks3/stickpets check              # every stick: the family's and upstream's
```

Its summary names what broke: `stick <name>: …` or `extension <name> on <stick>: …`.

- **A family extension, pet or stick broke:** fix it in `sticks3/family/`, following the changelog entry. Keep a
  pet's saved records as they are: never change the fields of a saved record or the pet's save format, so the
  child's pet loads after the update. Rerun `sticks3/stickpets check <stick>` for that stick until it passes.
- **An upstream stick or extension broke** (one in `sticks/` or `extensions/` that the family didn't change): don't
  patch upstream's files. Report it (the stick, the step, the error) to the grown-up; it's upstream's bug.
- **Warnings** (safety lint, core-edit-check) don't fail the check. Mention new ones in your report.
- **`Studio extension <name>: …`** (from the Studio's Update): the family's own Ultimate extension in
  `~/.ultimate/extensions/<name>/` stopped loading, usually after a new Ultimate in the Studio's image. Fix it there
  following its error; it is not in the game's repo, so it lands nowhere: it reloads on save.

Then the whole check once more: `sticks3/stickpets check`.

## 5. Finish

Commit the family fixes on their own (`Update StickPets: <extension> follows <change>`), land them the usual way,
and report in plain words: what the update brought (from the changelog's Added), what you fixed and in which
extension, and anything you left for a grown-up.
