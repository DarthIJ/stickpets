// Her builders, as Friends and Bun-Bun see them: `node --test studio/extension/test/builders.test.ts`.
import assert from 'node:assert/strict'
import { mkdtempSync, rmSync } from 'node:fs'
import { tmpdir } from 'node:os'
import { join } from 'node:path'
import { after, test } from 'node:test'

const home = mkdtempSync(join(tmpdir(), 'builders-test-'))
process.env.HOME = home // ~/bunny/builders.json
after(() => rmSync(home, { recursive: true, force: true }))
const { builders } = await import('../builders.ts')
const { stepText, strings } = await import('../strings.ts')

const now = Date.UTC(2026, 11, 1, 18)
const min = 60_000
const bunbun = { id: 1, label: 'agent', title: '@ultimate', busy: false }
const fox = { id: 10, label: 'coordinator', title: 'Racing game', busy: true, inputAt: now - 12 * min }
const badger = { id: 20, label: 'coordinator', title: 'A gray coat', busy: false, inputAt: now - 5 * min }
const old = { id: 30, label: 'coordinator', title: 'Sound levels', busy: false, inputAt: now - 3 * 24 * 60 * min }
const stranger = { id: 40, label: 'agent', title: 'A grown-up testing', busy: true } // not one of Bun-Bun's jobs

test('Friends lists Bun-Bun and the jobs in sight, working first; each step comes from the job and Practice', () => {
  const first = builders([bunbun, fox, badger, old], { phase: 'off', shelf: [] }, now) // the first look: finished jobs stay Fox
  assert.equal(first.jobs[old.id].name, 'Builder Fox')
  const found = builders([bunbun, fox, badger, old, stranger], { helper: badger.id, phase: 'playing', shelf: [badger.id] }, now)
  assert.equal(found.bunbun, bunbun.id)
  assert.deepEqual(found.friends, [fox.id, badger.id])
  assert.equal(found.jobs[stranger.id], undefined)
  assert.deepEqual([found.jobs[fox.id].step, found.jobs[fox.id].since], ['working', fox.inputAt])
  assert.equal(found.jobs[badger.id].step, 'ready')
  assert.equal(found.jobs[old.id].step, undefined)
  // Its version building in Practice comes before its being busy: that is what she waits for.
  assert.equal(builders([bunbun, fox], { helper: fox.id, phase: 'building', shelf: [] }, now).jobs[fox.id].step, 'trying')
  const shelved = builders([bunbun, fox, badger], { phase: 'playing', shelf: [fox.id, badger.id] }, now)
  assert.equal(shelved.jobs[fox.id].step, 'working')
  assert.equal(shelved.jobs[badger.id].step, 'waiting')
  // Her shelf keeps a working builder's version too: she can still pick it while it works on the next round.
  assert.deepEqual(shelved.shelf, [fox.id, badger.id])
  // A version waiting for her keeps its builder in Friends however old, ahead of quiet ones.
  assert.deepEqual(builders([bunbun, fox, badger, old], { phase: 'playing', shelf: [old.id] }, now).friends, [fox.id, old.id, badger.id])
  // Every waiting version keeps its builder there, past the 8 friends quiet ones fill up to.
  const many = Array.from({ length: 10 }, (_, i) => ({ id: 100 + i, label: 'coordinator', title: 'A wish', busy: false, inputAt: now - i * min }))
  const crowded = builders([bunbun, ...many], { phase: 'playing', shelf: many.map((job) => job.id) }, now)
  assert.equal(crowded.friends.length, 10)
})

test('her words for a step, the same for Friends and builder_name', () => {
  assert.equal(stepText(strings.en, { step: 'working', since: now - 12 * min }, now), 'working on it… 12 min')
  assert.equal(stepText(strings.en, { step: 'working', since: now - 20_000 }, now), 'working on it… just started')
  assert.equal(stepText(strings.es, { step: 'ready' }, now), '¡listo para probar en 🎮 Practicar!')
  assert.equal(stepText(strings.en, { step: 'waiting' }, now), 'waiting for you to try 🎮')
  assert.equal(stepText(strings.it, {}, now), undefined)
})
