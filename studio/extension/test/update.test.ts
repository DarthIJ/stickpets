// Update on throwaway repos: `node --test studio/extension/test/update.test.ts` (no Docker, no Studio). A pretend
// `stickpets check` passes, so what is red is Update's own decision.
import assert from 'node:assert/strict'
import { execFileSync } from 'node:child_process'
import { mkdirSync, mkdtempSync, realpathSync, rmSync, writeFileSync } from 'node:fs'
import { tmpdir } from 'node:os'
import { join } from 'node:path'
import { after, test } from 'node:test'

const root = realpathSync(mkdtempSync(join(tmpdir(), 'update-test-'))) // as the Studio passes its game
Object.assign(process.env, {
  HOME: join(root, 'home'), // ~/bunny: the update checkout, its state and the staged bundle
  GIT_CONFIG_GLOBAL: '/dev/null',
  GIT_AUTHOR_NAME: 'test', GIT_AUTHOR_EMAIL: 'test@local', GIT_COMMITTER_NAME: 'test', GIT_COMMITTER_EMAIL: 'test@local',
})
after(() => rmSync(root, { recursive: true, force: true }))
const { startUpdate } = await import('../update.ts')
type Updater = import('../update.ts').Updater

const git = (cwd: string, ...args: string[]) => execFileSync('git', args, { cwd, encoding: 'utf8' }).trim()
const put = (repo: string, file: string, text: string) => {
  mkdirSync(join(repo, file, '..'), { recursive: true })
  writeFileSync(join(repo, file), text, { mode: file.endsWith('stickpets') ? 0o755 : 0o644 })
}
const commit = (repo: string, files: Record<string, string>) => {
  for (const [file, text] of Object.entries(files)) put(repo, file, text)
  git(repo, 'add', '-A')
  git(repo, 'commit', '-qm', Object.keys(files).join(' '))
}

// Upstream, and the family's game cloned from it with a pet of its own.
const upstream = join(root, 'upstream'), game = join(root, 'game'), dad = join(root, 'dad')
mkdirSync(upstream)
git(upstream, 'init', '-q', '-b', 'main')
commit(upstream, {
  'sticks3/stickpets': '#!/bin/sh\necho "stickpets check: all sticks passed"\n',
  'sticks3/CHANGELOG.md': '# Changelog\n',
  'sticks3/family/README.md': 'Your pets go here.\n',
  'sticks3/core/core.cpp': '// core\n',
})
git(root, 'clone', '-q', '-o', 'upstream', upstream, game)
commit(game, { 'sticks3/family/sticks/pip.json': '{"pet": "pip"}\n' })
git(game, 'clone', '-q', game, dad)

async function update(source: { dad?: boolean } = {}) {
  const u: Updater = { state: { phase: 'idle' } }
  startUpdate(u, game, source, () => [], () => {})
  await u.job
  return u.state
}

test('an upstream release that changes only upstream files and the family README is green', async () => {
  commit(upstream, { 'sticks3/core/core.cpp': '// core 2\n', 'sticks3/family/README.md': 'Your pets and sticks go here.\n' })
  const state = await update()
  assert.equal(state.phase, 'green', state.failures?.join('\n'))
  assert.equal(git(game, 'show', 'HEAD:sticks3/core/core.cpp'), '// core 2')
})

test('an upstream release that changes sticks3/family/ is red, naming each file, and her main stays', async () => {
  const before = git(game, 'rev-parse', 'HEAD')
  commit(upstream, { 'sticks3/family/sticks/pip.json': '{"pet": "upstream"}\n', 'sticks3/family/extensions/x/x.cpp': '//\n' })
  const state = await update()
  assert.equal(state.phase, 'red')
  assert.deepEqual(state.failures, [
    "The new version changes the family's own file sticks3/family/extensions/x/x.cpp",
    "The new version changes the family's own file sticks3/family/sticks/pip.json",
  ])
  assert.equal(git(game, 'rev-parse', 'HEAD'), before)
})

test('the staged bundle (studio/sync) may change sticks3/family/', async () => {
  git(dad, 'pull', '-q', '--no-rebase', game, 'main')
  commit(dad, { 'sticks3/family/sticks/pip.json': '{"pet": "pip", "language": "es"}\n' })
  mkdirSync(join(process.env.HOME!, 'bunny'), { recursive: true })
  git(dad, 'branch', '-q', '-f', 'dad')
  git(dad, 'bundle', 'create', '-q', join(process.env.HOME!, 'bunny', 'dad.bundle'), 'refs/heads/dad')
  const state = await update({ dad: true })
  assert.equal(state.phase, 'green', state.failures?.join('\n'))
  assert.match(git(game, 'show', 'HEAD:sticks3/family/sticks/pip.json'), /"es"/)
})
