// A try-out sent to the stick: `node --test studio/extension/test/stick.test.ts`.
import assert from 'node:assert/strict'
import { execFileSync } from 'node:child_process'
import { mkdirSync, mkdtempSync, rmSync } from 'node:fs'
import { tmpdir } from 'node:os'
import { join } from 'node:path'
import { after, test } from 'node:test'

const home = mkdtempSync(join(tmpdir(), 'stick-test-'))
process.env.HOME = home // ~/bunny/stick.json
after(() => rmSync(home, { recursive: true, force: true }))
const { hello, newStick } = await import('../stick.ts')

test('a stick keeps the sent try-out through unrelated landings until the builder’s checkout is gone', async () => {
  const game = join(home, 'game')
  const from = join(home, 'builder')
  mkdirSync(game)
  mkdirSync(from)
  const git = (...args: string[]) => execFileSync('git', ['-c', 'user.name=Test', '-c', 'user.email=test@local', ...args],
    { cwd: game, encoding: 'utf8' }).trim()
  git('init', '-q', '-b', 'main')
  git('commit', '-qm', 'The game', '--allow-empty')
  const stick = newStick('mine', 'starter')
  stick.game = game
  const target = '123abcd'
  stick.chosen = { target, from }
  const checkIn = () => hello(stick, 'firmware 000000a trusted 1 wifi saved image - rejected -', stick.pet, undefined, stick.generation)

  await checkIn()
  assert.equal(stick.target, target)
  git('commit', '-qm', 'An unrelated change', '--allow-empty')
  await checkIn()
  assert.equal(stick.target, target)

  rmSync(from, { recursive: true })
  await checkIn()
  assert.equal(stick.target, git('rev-parse', '--short=7', 'HEAD'))
  assert.equal(stick.chosen, undefined)
})
